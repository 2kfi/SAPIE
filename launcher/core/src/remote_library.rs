//! Remote game catalog, artifact download scheduler and safe installation support.
//!
//! The source directory used by SAPIE-package never reaches the launcher. The launcher
//! consumes only the catalog, versioned metadata, artwork, archives and file manifests.
use crate::auth;
use crate::error::{CommandError, ErrorKind, Result};
use flate2::read::GzDecoder;
use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::collections::{BTreeMap, HashMap, HashSet, VecDeque};
use std::fs::{self, File, OpenOptions};
use std::io::{self, Read, Write};
use std::path::{Component, Path, PathBuf};
use std::sync::mpsc;
use std::time::Duration;
use tar::Archive;

const SCHEMA_VERSION: u32 = 1;
const MAX_BASE_ARCHIVE_BYTES: u64 = 2_147_483_648;
const MAX_METADATA_BYTES: u64 = 4 * 1024 * 1024;
const MAX_CATALOG_BYTES: u64 = 2 * 1024 * 1024;
const MAX_EXPANDED_BYTES: u64 = 1 << 40;
const MAX_ARCHIVE_ENTRIES: usize = 1_000_000;
const MAX_DOWNLOAD_WORKERS: usize = 4;
const MAX_INSTALL_WORKERS: usize = 4;

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
pub struct LibraryCatalog {
    pub schema_version: u32,
    pub library_revision: u64,
    pub updated_at: String,
    #[serde(default)]
    pub games: Vec<CatalogGame>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
pub struct CatalogGame {
    pub id: String,
    pub name: String,
    pub metadata: String,
    #[serde(default)]
    pub poster: Option<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct GameMetadata {
    pub schema_version: u32,
    pub game_id: String,
    pub game: GameIdentity,
    #[serde(default)]
    pub metadata_sources: Vec<MetadataSource>,
    #[serde(default)]
    pub compatibility_profiles: Vec<CompatibilityProfile>,
    #[serde(default)]
    pub metadata_art: MetadataArt,
    pub installation: Installation,
    #[serde(default)]
    pub execution_policy: serde_json::Value,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize)]
pub struct GameIdentity {
    pub friendly_name: String,
    #[serde(default)]
    pub release_date: Option<String>,
    #[serde(default)]
    pub is_steam_game: bool,
    #[serde(default)]
    pub steam: Option<SteamIdentity>,
    #[serde(default)]
    pub developers: Vec<String>,
    #[serde(default)]
    pub publishers: Vec<String>,
    #[serde(default)]
    pub genres: Vec<String>,
    #[serde(default)]
    pub categories: Vec<String>,
    #[serde(default)]
    pub platforms: Vec<String>,
    #[serde(default)]
    pub game_modes: Vec<String>,
    #[serde(default)]
    pub short_description: Option<String>,
    #[serde(default)]
    pub description: Option<String>,
    #[serde(default)]
    pub description_path: Option<String>,
    #[serde(default)]
    pub age_rating: Option<String>,
    #[serde(default)]
    pub official_website: Option<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct SteamIdentity {
    pub appid: u32,
    #[serde(default)]
    pub store_url: Option<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct MetadataSource {
    pub provider: String,
    pub url: String,
    pub retrieved_at: String,
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "lowercase")]
pub enum CompatibilityStatus {
    Verified,
    Partial,
    Unsupported,
    Untested,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
pub struct CompatibilityExecutable {
    pub path: String,
    pub sha256: String,
    pub artifact_id: String,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
pub struct CompatibilityFeature {
    pub name: String,
    pub status: CompatibilityStatus,
    pub evidence: Vec<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
pub struct CompatibilityProfile {
    pub profile_id: String,
    pub status: CompatibilityStatus,
    pub game_build: String,
    pub tested_at: String,
    pub operating_system: String,
    pub client_architecture: String,
    pub server_architecture: String,
    pub interface_versions: Vec<String>,
    pub executable: CompatibilityExecutable,
    pub features: Vec<CompatibilityFeature>,
    pub authentication: CompatibilityStatus,
    pub statistics: CompatibilityStatus,
    pub discovery: CompatibilityStatus,
    pub networking: CompatibilityStatus,
    pub limitations: Vec<String>,
    pub reproduction_steps: Vec<String>,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize)]
pub struct MetadataArt {
    #[serde(default)]
    pub assets: BTreeMap<String, serde_json::Value>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct AssetDescriptor {
    pub path: String,
    pub mime_type: String,
    pub size_bytes: u64,
    pub sha256: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct Installation {
    #[serde(default)]
    pub game_root: String,
    #[serde(default)]
    pub required_artifacts: Vec<String>,
    pub artifacts: Vec<Artifact>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct Artifact {
    pub id: String,
    pub file: String,
    pub kind: String,
    pub required_for_game_install: bool,
    pub archive: ArchiveDescriptor,
    pub download: DownloadDefinition,
    pub install: InstallDefinition,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct ArchiveDescriptor {
    pub format: String,
    pub size_bytes: u64,
    pub sha256: String,
    #[serde(default)]
    pub max_size_bytes: Option<u64>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct DownloadDependency {
    pub artifact_id: String,
    pub status: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct DownloadDefinition {
    #[serde(default)]
    pub priority: i32,
    #[serde(default)]
    pub depends_on: Vec<DownloadDependency>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct InstallDefinition {
    pub method: String,
    #[serde(default)]
    pub destination: Option<Destination>,
    #[serde(default)]
    pub steps: Vec<InstallStep>,
    pub depends_on: DependencyExpression,
    pub write_manifest: String,
    #[serde(default)]
    pub overwrite: bool,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct Destination {
    pub root: String,
    pub path: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct InstallStep {
    pub method: String,
    pub source: String,
    pub destination: Destination,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize)]
pub struct DependencyExpression {
    #[serde(default)]
    pub all: Option<Vec<DependencyExpression>>,
    #[serde(default)]
    pub any: Option<Vec<DependencyExpression>>,
    #[serde(rename = "type", default)]
    pub predicate_type: Option<String>,
    #[serde(default)]
    pub game_id: Option<String>,
    #[serde(default)]
    pub artifact_id: Option<String>,
    #[serde(default)]
    pub status: Option<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct ArtifactFileManifest {
    pub schema_version: u32,
    pub artifact_id: String,
    pub files: Vec<ManifestFile>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct ManifestFile {
    pub path: String,
    #[serde(default)]
    pub archive_path: Option<String>,
    #[serde(rename = "type")]
    pub file_type: String,
    pub size_bytes: u64,
    pub sha256: String,
    #[serde(default)]
    pub mode: Option<u32>,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize)]
struct PersistedRemoteState {
    pub schema_version: u32,
    #[serde(default)]
    pub games: BTreeMap<String, GameInstallState>,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize)]
pub struct GameInstallState {
    #[serde(default)]
    pub artifacts: BTreeMap<String, ArtifactInstallState>,
    #[serde(default)]
    pub install_root: Option<String>,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize)]
pub struct ArtifactInstallState {
    #[serde(default)]
    pub download: DownloadState,
    #[serde(default)]
    pub install: InstallState,
    #[serde(default)]
    pub verified_sha256: Option<String>,
    #[serde(default)]
    pub verified_size_bytes: Option<u64>,
    #[serde(default)]
    pub downloaded_bytes: u64,
    #[serde(default)]
    pub total_size_bytes: u64,
}

#[derive(Clone, Copy, Debug, Default, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "snake_case")]
pub enum DownloadState {
    #[default]
    Pending,
    Queued,
    Downloading,
    Downloaded,
    Verifying,
    Verified,
    Failed,
}

#[derive(Clone, Copy, Debug, Default, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "snake_case")]
pub enum InstallState {
    #[default]
    Blocked,
    Ready,
    Installing,
    Installed,
    Failed,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
struct InstallJournal {
    game_id: String,
    artifact_id: String,
    install_root: String,
    staging_root: String,
    #[serde(default)]
    committed: bool,
    files: Vec<JournalFile>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
struct JournalFile {
    path: String,
    had_existing: bool,
    backup: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct InstallReceipt {
    pub schema_version: u32,
    pub game_id: String,
    pub artifact_id: String,
    pub installed_at: u64,
    pub files: Vec<ReceiptFile>,
    pub retained_backup_dir: Option<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct ReceiptFile {
    pub path: String,
    pub size_bytes: u64,
    pub sha256: String,
}

struct StagingCleanup {
    path: PathBuf,
    keep: bool,
}

impl Drop for StagingCleanup {
    fn drop(&mut self) {
        if !self.keep {
            let _ = fs::remove_dir_all(&self.path);
        }
    }
}

#[derive(Clone, Debug)]
struct InstallPlan {
    manifest: ArtifactFileManifest,
    manifest_known: bool,
    archive_path: PathBuf,
    size_bytes: u64,
    sha256: String,
}

#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
pub struct ArtifactProgress {
    pub artifact_id: String,
    pub download_state: DownloadState,
    pub install_state: InstallState,
    pub downloaded_bytes: u64,
    pub total_size_bytes: u64,
}

/// Persisted artifact progress grouped by remote game.
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
pub struct GameArtifactProgress {
    pub game_id: String,
    pub artifacts: Vec<ArtifactProgress>,
}

enum DownloadEvent {
    Progress {
        artifact_id: String,
        state: DownloadState,
        downloaded_bytes: u64,
    },
    Finished {
        artifact_id: String,
        result: std::result::Result<(u64, String), String>,
    },
}

#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
pub struct InstallResult {
    pub game_id: String,
    pub install_root: PathBuf,
    pub game_status: &'static str,
    pub installed_artifacts: Vec<String>,
}

/// Summary of a safe remote-game uninstall. Files modified outside SAPIE are preserved.
#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
pub struct UninstallResult {
    pub game_id: String,
    pub install_root: PathBuf,
    pub removed_files: usize,
    pub restored_files: usize,
    pub preserved_files: usize,
    pub recovery_backups_retained: bool,
    pub complete: bool,
}

fn invalid(message: impl Into<String>) -> CommandError {
    CommandError::new(ErrorKind::InvalidArgument, message)
}

fn io_error(context: &str, error: impl std::fmt::Display) -> CommandError {
    CommandError::new(ErrorKind::Io, format!("{context}: {error}"))
}

fn remote_root(data_dir: &Path) -> PathBuf {
    data_dir.join("remote-library")
}

fn state_path(data_dir: &Path) -> PathBuf {
    remote_root(data_dir).join("install-state.json")
}

fn catalog_cache_path(data_dir: &Path) -> PathBuf {
    remote_root(data_dir).join("catalog.json")
}

fn catalog_etag_path(data_dir: &Path) -> PathBuf {
    remote_root(data_dir).join("catalog.etag")
}

fn metadata_cache_path(data_dir: &Path, id: &str) -> PathBuf {
    remote_root(data_dir)
        .join("metadata")
        .join(format!("{id}.json"))
}

fn metadata_etag_path(data_dir: &Path, id: &str) -> PathBuf {
    remote_root(data_dir)
        .join("metadata")
        .join(format!("{id}.etag"))
}

fn downloads_dir(data_dir: &Path, id: &str) -> PathBuf {
    remote_root(data_dir).join("downloads").join(id)
}

fn transactions_dir(data_dir: &Path) -> PathBuf {
    remote_root(data_dir).join("transactions")
}

fn receipts_dir(data_dir: &Path, id: &str) -> PathBuf {
    remote_root(data_dir).join("receipts").join(id)
}

/// Retries a GET over the next candidate only when connection negotiation fails.
/// HTTP status codes (including 404 and 304) are returned untouched to the caller.
fn request_get_with_fallback<F>(
    server: &str,
    mut send: F,
) -> Result<std::result::Result<ureq::Response, Box<ureq::Error>>>
where
    F: FnMut(&str) -> std::result::Result<ureq::Response, Box<ureq::Error>>,
{
    let candidates = auth::server_candidates(server)?;
    for (index, base_url) in candidates.iter().enumerate() {
        let result = send(base_url);
        if let Err(error) = &result {
            if matches!(error.as_ref(), ureq::Error::Transport(_))
                && index + 1 < candidates.len()
                && !auth::is_certificate_validation_error(error.as_ref())
            {
                continue;
            }
        }
        return Ok(result);
    }
    Err(invalid("Could not construct a SAPIE server URL."))
}

fn safe_game_id(value: &str) -> bool {
    value.len() == 6 && value.bytes().all(|byte| byte.is_ascii_digit())
}

fn windows_reserved_segment(value: &str) -> bool {
    if value.is_empty()
        || value.ends_with(['.', ' '])
        || value.chars().any(|character| {
            character.is_control() || matches!(character, '<' | '>' | '"' | '|' | '?' | '*')
        })
    {
        return true;
    }
    let basename = value
        .split('.')
        .next()
        .unwrap_or(value)
        .trim_end_matches(['.', ' '])
        .to_ascii_uppercase();
    matches!(
        basename.as_str(),
        "CON"
            | "PRN"
            | "AUX"
            | "NUL"
            | "CONIN$"
            | "CONOUT$"
            | "CLOCK$"
            | "COM¹"
            | "COM²"
            | "COM³"
            | "LPT¹"
            | "LPT²"
            | "LPT³"
    ) || ["COM", "LPT"].iter().any(|prefix| {
        basename.strip_prefix(prefix).is_some_and(|suffix| {
            matches!(suffix, "1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9")
        })
    })
}

fn safe_relative(value: &str) -> Result<PathBuf> {
    if value.is_empty()
        || value
            .chars()
            .any(|character| matches!(character, '\\' | ':' | '\0'))
        || value.starts_with('/')
    {
        return Err(invalid(format!("Unsafe relative package path: {value}")));
    }
    let mut result = PathBuf::new();
    for component in Path::new(value).components() {
        match component {
            Component::Normal(part) => {
                let segment = part.to_string_lossy();
                if windows_reserved_segment(&segment) {
                    return Err(invalid(format!(
                        "Unsafe platform-specific package path segment: {segment}"
                    )));
                }
                result.push(part);
            }
            _ => return Err(invalid(format!("Unsafe relative package path: {value}"))),
        }
    }
    if result.as_os_str().is_empty() {
        return Err(invalid("Package path cannot be empty."));
    }
    Ok(result)
}

fn valid_sha256(value: &str) -> bool {
    value.len() == 64 && value.bytes().all(|byte| byte.is_ascii_hexdigit())
}

fn atomic_write(path: &Path, bytes: &[u8]) -> Result<()> {
    let parent = path
        .parent()
        .ok_or_else(|| invalid("Cache path has no parent directory."))?;
    fs::create_dir_all(parent)
        .map_err(|error| io_error("Could not create cache directory", error))?;
    let name = path
        .file_name()
        .and_then(|value| value.to_str())
        .unwrap_or("cache");
    let temp = parent.join(format!(".{name}.{}.tmp", std::process::id()));
    let mut file = OpenOptions::new()
        .create(true)
        .truncate(true)
        .write(true)
        .open(&temp)
        .map_err(|error| io_error("Could not create temporary cache file", error))?;
    file.write_all(bytes)
        .map_err(|error| io_error("Could not write cache file", error))?;
    file.sync_all()
        .map_err(|error| io_error("Could not sync cache file", error))?;
    drop(file);
    replace_file(&temp, path).map_err(|error| io_error("Could not activate cache file", error))?;
    Ok(())
}

fn replace_file(temp: &Path, destination: &Path) -> io::Result<()> {
    let backup = destination.with_extension(format!("replace-{}", std::process::id()));
    let mut had_old = false;
    if destination.exists() {
        if backup.exists() {
            fs::remove_file(&backup)?;
        }
        fs::rename(destination, &backup)?;
        had_old = true;
    }
    if let Err(error) = fs::rename(temp, destination) {
        if had_old {
            let _ = fs::rename(&backup, destination);
        }
        return Err(error);
    }
    if had_old {
        let _ = fs::remove_file(backup);
    }
    Ok(())
}

fn read_json<T: for<'de> Deserialize<'de>>(path: &Path, maximum: u64) -> Result<T> {
    let metadata =
        fs::metadata(path).map_err(|error| io_error("Could not inspect cached document", error))?;
    if metadata.len() > maximum {
        return Err(invalid("Cached SAPIE document exceeds its size limit."));
    }
    let bytes =
        fs::read(path).map_err(|error| io_error("Could not read cached document", error))?;
    serde_json::from_slice(&bytes)
        .map_err(|error| invalid(format!("Invalid cached SAPIE JSON: {error}")))
}

fn read_server_document_optional(
    server: &str,
    relative: &str,
    cache_path: &Path,
    etag_path: &Path,
    maximum: u64,
) -> Result<Option<Vec<u8>>> {
    let relative = safe_relative(relative)?;
    let path = relative.to_string_lossy().replace('\\', "/");
    let cached_etag = fs::read_to_string(etag_path).ok();
    let result = request_get_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1/library/{path}");
        let mut request = ureq::get(&url).timeout(Duration::from_secs(60));
        if let Some(etag) = cached_etag
            .as_deref()
            .filter(|value| !value.trim().is_empty())
        {
            request = request.set("If-None-Match", etag.trim());
        }
        request.call().map_err(Box::new)
    })?;
    let response = match result {
        Ok(response) => response,
        Err(error) => match *error {
            ureq::Error::Status(304, _) => {
                let bytes = fs::read(cache_path)
                    .map_err(|error| io_error("Could not read cached server document", error))?;
                return Ok(Some(bytes));
            }
            ureq::Error::Status(404, _) => {
                let _ = fs::remove_file(cache_path);
                let _ = fs::remove_file(etag_path);
                return Ok(None);
            }
            error => return Err(io_error("Could not fetch SAPIE library document", error)),
        },
    };
    let length = response
        .header("Content-Length")
        .and_then(|value| value.parse::<u64>().ok());
    if length.is_some_and(|value| value > maximum) {
        return Err(invalid("Remote SAPIE document exceeds its size limit."));
    }
    let etag = response.header("ETag").map(str::to_owned);
    let mut bytes = Vec::new();
    response
        .into_reader()
        .take(maximum + 1)
        .read_to_end(&mut bytes)
        .map_err(|error| io_error("Could not read SAPIE response", error))?;
    if bytes.len() as u64 > maximum {
        return Err(invalid("Remote SAPIE document exceeds its size limit."));
    }
    atomic_write(cache_path, &bytes)?;
    if let Some(etag) = etag {
        atomic_write(etag_path, etag.as_bytes())?;
    }
    Ok(Some(bytes))
}

fn read_server_document(
    server: &str,
    relative: &str,
    cache_path: &Path,
    etag_path: &Path,
    maximum: u64,
) -> Result<Vec<u8>> {
    read_server_document_optional(server, relative, cache_path, etag_path, maximum)?
        .ok_or_else(|| invalid("Remote SAPIE library document was not found."))
}

pub fn fetch_catalog(server: &str, data_dir: &Path) -> Result<LibraryCatalog> {
    fs::create_dir_all(remote_root(data_dir))
        .map_err(|error| io_error("Could not create remote library cache", error))?;
    let bytes = read_server_document(
        server,
        "library.json",
        &catalog_cache_path(data_dir),
        &catalog_etag_path(data_dir),
        MAX_CATALOG_BYTES,
    )?;
    let catalog: LibraryCatalog = serde_json::from_slice(&bytes).map_err(|error| {
        invalid(format!(
            "The SAPIE server returned an invalid catalog: {error}"
        ))
    })?;
    validate_catalog(&catalog)?;
    Ok(catalog)
}

fn validate_catalog(catalog: &LibraryCatalog) -> Result<()> {
    if catalog.schema_version != SCHEMA_VERSION || catalog.library_revision == 0 {
        return Err(invalid(
            "Unsupported SAPIE library catalog schema or revision.",
        ));
    }
    if catalog.updated_at.is_empty() {
        return Err(invalid("SAPIE library catalog is missing updated_at."));
    }
    let mut seen = HashSet::new();
    for game in &catalog.games {
        if !safe_game_id(&game.id)
            || game.name.trim().is_empty()
            || game.metadata != format!("{}/metadata.json", game.id)
        {
            return Err(invalid(format!(
                "The catalog has an invalid game entry: {}",
                game.id
            )));
        }
        if !seen.insert(game.id.clone()) {
            return Err(invalid(format!(
                "The catalog lists game {} more than once.",
                game.id
            )));
        }
        if let Some(poster) = game.poster.as_deref() {
            let path = safe_relative(poster)?;
            if !poster.starts_with(&format!("{}/metadata_art/", game.id))
                || path.as_os_str().is_empty()
            {
                return Err(invalid(format!(
                    "Game {} has an unsafe poster path.",
                    game.id
                )));
            }
        }
    }
    Ok(())
}

pub fn fetch_game_metadata(server: &str, game_id: &str, data_dir: &Path) -> Result<GameMetadata> {
    if !safe_game_id(game_id) {
        return Err(invalid("Game ID must be a six-digit string."));
    }
    let relative = format!("{game_id}/metadata.json");
    let bytes = read_server_document(
        server,
        &relative,
        &metadata_cache_path(data_dir, game_id),
        &metadata_etag_path(data_dir, game_id),
        MAX_METADATA_BYTES,
    )?;
    let metadata: GameMetadata = serde_json::from_slice(&bytes)
        .map_err(|error| invalid(format!("Game {game_id} has invalid metadata JSON: {error}")))?;
    validate_metadata(&metadata, game_id)?;
    Ok(metadata)
}

fn validate_execution_policy(policy: &serde_json::Value) -> Result<()> {
    let object = policy
        .as_object()
        .ok_or_else(|| invalid("Execution policy must be an object."))?;
    if object
        .get("max_base_artifact_size_bytes")
        .and_then(serde_json::Value::as_u64)
        != Some(MAX_BASE_ARCHIVE_BYTES)
    {
        return Err(invalid(
            "Execution policy must declare the 2 GiB base artifact limit.",
        ));
    }
    for flag in [
        "download_dependencies_gate_download_only",
        "download_artifacts_without_dependencies_concurrently",
        "verify_sha256_before_install",
        "parallel_install_requires_disjoint_write_manifests",
        "unknown_write_manifests_must_install_serially",
        "reject_absolute_archive_paths",
        "reject_parent_directory_traversal",
        "reject_paths_resolving_outside_install_root",
        "reject_dependency_cycles",
    ] {
        if object.get(flag).and_then(serde_json::Value::as_bool) != Some(true) {
            return Err(invalid(format!(
                "Execution policy flag {flag} must be true."
            )));
        }
    }
    Ok(())
}

fn validate_metadata(metadata: &GameMetadata, expected_id: &str) -> Result<()> {
    if metadata.schema_version != SCHEMA_VERSION || metadata.game_id != expected_id {
        return Err(invalid(format!(
            "Game {expected_id} has an unsupported metadata version or ID."
        )));
    }
    if metadata.game.friendly_name.trim().is_empty() {
        return Err(invalid(format!("Game {expected_id} has no friendly name.")));
    }
    if metadata.installation.game_root != "${GAME_ROOT}" {
        return Err(invalid(
            "Installation game_root must be the ${GAME_ROOT} placeholder.",
        ));
    }
    validate_execution_policy(&metadata.execution_policy)?;
    match metadata.game.description_path.as_deref() {
        Some(path) => {
            let normalized = safe_relative(path)?;
            if !path.starts_with("metadata_art/")
                || normalized.components().count() != 2
                || normalized.extension().and_then(|value| value.to_str()) != Some("md")
            {
                return Err(invalid(
                    "Game description_path must reference a Markdown file in metadata_art.",
                ));
            }
            let description = metadata
                .metadata_art
                .assets
                .get("description")
                .ok_or_else(|| {
                    invalid("Game description_path has no description asset descriptor.")
                })?;
            if description.get("path").and_then(serde_json::Value::as_str) != Some(path)
                || description
                    .get("mime_type")
                    .and_then(serde_json::Value::as_str)
                    != Some("text/markdown")
            {
                return Err(invalid(
                    "Game description_path does not match the Markdown description asset.",
                ));
            }
        }
        None if metadata.metadata_art.assets.contains_key("description") => {
            return Err(invalid(
                "A Markdown description asset requires game.description_path.",
            ));
        }
        None => {}
    }
    if metadata.game.is_steam_game {
        if metadata
            .game
            .steam
            .as_ref()
            .map_or(true, |steam| steam.appid == 0)
        {
            return Err(invalid(format!(
                "Steam game {expected_id} has no valid Steam App ID."
            )));
        }
    } else if metadata.game.steam.is_some() {
        return Err(invalid(format!(
            "Non-Steam game {expected_id} must not declare a Steam App ID."
        )));
    }
    if metadata.installation.required_artifacts.is_empty()
        || metadata.installation.artifacts.is_empty()
    {
        return Err(invalid(format!(
            "Game {expected_id} has no required installation artifacts."
        )));
    }
    let mut artifacts = HashMap::new();
    for artifact in &metadata.installation.artifacts {
        if artifact.id.trim().is_empty()
            || artifacts.insert(artifact.id.as_str(), artifact).is_some()
        {
            return Err(invalid(format!(
                "Game {expected_id} contains an empty or duplicate artifact ID."
            )));
        }
        if !matches!(artifact.kind.as_str(), "base_package" | "addon" | "patch") {
            return Err(invalid(format!(
                "Artifact {} has an unsupported type.",
                artifact.id
            )));
        }
        if artifact.archive.format != "tar.gz"
            || artifact.archive.size_bytes == 0
            || !valid_sha256(&artifact.archive.sha256)
        {
            return Err(invalid(format!(
                "Artifact {} has invalid archive integrity metadata.",
                artifact.id
            )));
        }
        if artifact.kind == "base_package" && artifact.archive.size_bytes > MAX_BASE_ARCHIVE_BYTES {
            return Err(invalid(format!(
                "Base package {} exceeds the 2 GiB compressed limit.",
                artifact.id
            )));
        }
        if artifact.archive.max_size_bytes.is_some_and(|maximum| {
            maximum < artifact.archive.size_bytes
                || (artifact.kind == "base_package" && maximum > MAX_BASE_ARCHIVE_BYTES)
        }) {
            return Err(invalid(format!(
                "Artifact {} exceeds its declared maximum size.",
                artifact.id
            )));
        }
        let filename = safe_relative(&artifact.file)?;
        if filename.components().count() != 1 {
            return Err(invalid(format!(
                "Artifact {} must use a filename, not a path.",
                artifact.id
            )));
        }
        let manifest = safe_relative(&artifact.install.write_manifest)?;
        if !artifact.install.write_manifest.starts_with("manifests/")
            || manifest.components().count() != 2
        {
            return Err(invalid(format!(
                "Artifact {} has an unsafe write manifest path.",
                artifact.id
            )));
        }
        if artifact.download.priority < 0 || artifact.download.priority > 1000 {
            return Err(invalid(format!(
                "Artifact {} has an invalid download priority.",
                artifact.id
            )));
        }
        if artifact.install.method == "extract" {
            if artifact
                .install
                .destination
                .as_ref()
                .map_or(true, |destination| {
                    destination.root != "game" || clean_destination(&destination.path).is_err()
                })
                || !artifact.install.steps.is_empty()
            {
                return Err(invalid(format!(
                    "Artifact {} has an invalid extraction destination.",
                    artifact.id
                )));
            }
        } else if artifact.install.method == "steps" {
            if artifact.install.destination.is_some() || artifact.install.steps.is_empty() {
                return Err(invalid(format!(
                    "Artifact {} has invalid multi-step installation metadata.",
                    artifact.id
                )));
            }
            for step in &artifact.install.steps {
                if step.method != "extract"
                    || step.destination.root != "game"
                    || clean_destination(&step.source).is_err()
                    || clean_destination(&step.destination.path).is_err()
                {
                    return Err(invalid(format!(
                        "Artifact {} has an invalid installation step.",
                        artifact.id
                    )));
                }
            }
        } else {
            return Err(invalid(format!(
                "Artifact {} uses an unsupported installation method.",
                artifact.id
            )));
        }
        for dependency in &artifact.download.depends_on {
            if dependency.status != "verified" {
                return Err(invalid(format!(
                    "Artifact {} download dependency {} has unsupported status {:?}; only verified is supported.",
                    artifact.id, dependency.artifact_id, dependency.status
                )));
            }
        }
    }
    let mut required = HashSet::new();
    for id in &metadata.installation.required_artifacts {
        let Some(artifact) = artifacts.get(id.as_str()) else {
            return Err(invalid(format!(
                "Required artifact {id} is missing from metadata."
            )));
        };
        if !artifact.required_for_game_install || !required.insert(id.as_str()) {
            return Err(invalid(format!(
                "Required artifact list and artifact flags disagree for {id}."
            )));
        }
    }
    for artifact in &metadata.installation.artifacts {
        for dependency in &artifact.download.depends_on {
            if !artifacts.contains_key(dependency.artifact_id.as_str()) {
                return Err(invalid(format!(
                    "Artifact {} depends on missing download artifact {}.",
                    artifact.id, dependency.artifact_id
                )));
            }
        }
        if artifact.required_for_game_install != required.contains(artifact.id.as_str()) {
            return Err(invalid(format!(
                "Artifact {} has an inconsistent required flag.",
                artifact.id
            )));
        }
        validate_dependency_expression(&artifact.install.depends_on, expected_id, &artifacts)?;
    }
    validate_dependency_graphs(metadata, &required)?;
    Ok(())
}

fn validate_dependency_expression(
    expression: &DependencyExpression,
    game_id: &str,
    artifacts: &HashMap<&str, &Artifact>,
) -> Result<()> {
    let group_count = usize::from(expression.all.is_some()) + usize::from(expression.any.is_some());
    let predicate_count = usize::from(expression.predicate_type.is_some());
    if group_count + predicate_count != 1 {
        return Err(invalid(
            "Dependency expressions must contain exactly one all, any or condition value.",
        ));
    }
    if let Some(children) = expression.all.as_ref().or(expression.any.as_ref()) {
        for child in children {
            validate_dependency_expression(child, game_id, artifacts)?;
        }
    } else {
        if expression.status.as_deref() != Some("installed") {
            return Err(invalid("Only installed dependency status is supported."));
        }
        match expression.predicate_type.as_deref() {
            Some("game")
                if expression.game_id.as_deref() == Some(game_id)
                    && expression.artifact_id.is_none() => {}
            Some("artifact")
                if expression
                    .artifact_id
                    .as_ref()
                    .is_some_and(|id| artifacts.contains_key(id.as_str()))
                    && expression.game_id.is_none() => {}
            _ => {
                return Err(invalid(
                    "Dependency references an invalid game or artifact.",
                ))
            }
        }
    }
    Ok(())
}

fn validate_dependency_graphs(metadata: &GameMetadata, required: &HashSet<&str>) -> Result<()> {
    let ids = metadata
        .installation
        .artifacts
        .iter()
        .map(|artifact| artifact.id.as_str())
        .collect::<HashSet<_>>();
    let mut download_edges = HashMap::<String, Vec<String>>::new();
    let mut install_edges = HashMap::<String, Vec<String>>::new();
    for artifact in &metadata.installation.artifacts {
        download_edges.insert(
            artifact.id.clone(),
            artifact
                .download
                .depends_on
                .iter()
                .map(|dependency| dependency.artifact_id.clone())
                .collect(),
        );
        let mut references = Vec::new();
        collect_install_references(&artifact.install.depends_on, &mut references);
        for reference in references {
            if let Some(required_id) = reference.strip_prefix("game:") {
                if required_id != metadata.game_id {
                    return Err(invalid(
                        "An installation dependency references a different game.",
                    ));
                }
                for base_id in required {
                    install_edges
                        .entry(artifact.id.clone())
                        .or_default()
                        .push((*base_id).to_owned());
                }
            } else if let Some(id) = reference.strip_prefix("artifact:") {
                install_edges
                    .entry(artifact.id.clone())
                    .or_default()
                    .push(id.to_owned());
            }
        }
    }
    if download_edges
        .values()
        .flatten()
        .any(|dependency| !ids.contains(dependency.as_str()))
    {
        return Err(invalid(
            "A download dependency references an unknown artifact.",
        ));
    }
    detect_cycles(&download_edges).map_err(invalid)?;
    detect_cycles(&install_edges).map_err(invalid)?;
    Ok(())
}

fn collect_install_references(expression: &DependencyExpression, references: &mut Vec<String>) {
    if let Some(children) = &expression.all {
        for child in children {
            collect_install_references(child, references);
        }
    } else if let Some(children) = &expression.any {
        for child in children {
            collect_install_references(child, references);
        }
    } else if expression.predicate_type.as_deref() == Some("game") {
        if let Some(id) = expression.game_id.as_ref() {
            references.push(format!("game:{id}"));
        }
    } else if expression.predicate_type.as_deref() == Some("artifact") {
        if let Some(id) = expression.artifact_id.as_ref() {
            references.push(format!("artifact:{id}"));
        }
    }
}

fn detect_cycles(edges: &HashMap<String, Vec<String>>) -> std::result::Result<(), String> {
    fn visit(
        node: &str,
        edges: &HashMap<String, Vec<String>>,
        states: &mut HashMap<String, u8>,
    ) -> std::result::Result<(), String> {
        match states.get(node).copied().unwrap_or(0) {
            1 => return Err(format!("Dependency cycle contains {node}.")),
            2 => return Ok(()),
            _ => {}
        }
        states.insert(node.to_owned(), 1);
        if let Some(next) = edges.get(node) {
            for dependency in next {
                visit(dependency, edges, states)?;
            }
        }
        states.insert(node.to_owned(), 2);
        Ok(())
    }
    let mut states = HashMap::new();
    for key in edges.keys() {
        visit(key, edges, &mut states)?;
    }
    Ok(())
}

fn load_state(data_dir: &Path) -> Result<PersistedRemoteState> {
    let path = state_path(data_dir);
    if !path.is_file() {
        return Ok(PersistedRemoteState {
            schema_version: SCHEMA_VERSION,
            games: BTreeMap::new(),
        });
    }
    let mut state: PersistedRemoteState = read_json(&path, MAX_METADATA_BYTES)?;
    if state.schema_version != SCHEMA_VERSION {
        return Err(invalid("Unsupported remote installation state version."));
    }
    for game in state.games.values_mut() {
        for artifact in game.artifacts.values_mut() {
            if artifact.install == InstallState::Installing {
                artifact.install = InstallState::Failed;
            }
            if matches!(
                artifact.download,
                DownloadState::Downloading
                    | DownloadState::Queued
                    | DownloadState::Downloaded
                    | DownloadState::Verifying
            ) {
                artifact.download = DownloadState::Pending;
            }
        }
    }
    recover_install_journals(data_dir, &mut state)?;
    save_state(data_dir, &state)?;
    Ok(state)
}

fn save_state(data_dir: &Path, state: &PersistedRemoteState) -> Result<()> {
    let bytes = serde_json::to_vec_pretty(state).map_err(|error| invalid(error.to_string()))?;
    atomic_write(&state_path(data_dir), &bytes)
}

fn artifact_state_mut<'a>(
    state: &'a mut PersistedRemoteState,
    game_id: &str,
    artifact_id: &str,
) -> &'a mut ArtifactInstallState {
    state
        .games
        .entry(game_id.to_owned())
        .or_default()
        .artifacts
        .entry(artifact_id.to_owned())
        .or_default()
}

fn game_status(metadata: &GameMetadata, state: &PersistedRemoteState) -> &'static str {
    let Some(game) = state.games.get(&metadata.game_id) else {
        return "not_installed";
    };
    if metadata.installation.required_artifacts.iter().all(|id| {
        game.artifacts
            .get(id)
            .is_some_and(|record| record.install == InstallState::Installed)
    }) {
        "installed"
    } else if metadata.installation.required_artifacts.iter().any(|id| {
        game.artifacts
            .get(id)
            .is_some_and(|record| record.install == InstallState::Installed)
    }) {
        "partially_installed"
    } else if metadata.installation.required_artifacts.iter().any(|id| {
        game.artifacts
            .get(id)
            .is_some_and(|record| record.install == InstallState::Installing)
    }) {
        "installing"
    } else if metadata.installation.required_artifacts.iter().any(|id| {
        game.artifacts
            .get(id)
            .is_some_and(|record| record.install == InstallState::Failed)
    }) {
        "failed"
    } else {
        "not_installed"
    }
}

/// Return persisted state for every artifact, including partial download byte counts.
pub fn artifact_progress(data_dir: &Path, game_id: &str) -> Result<Vec<ArtifactProgress>> {
    if !safe_game_id(game_id) {
        return Err(invalid("Game ID must be a six-digit string."));
    }
    let path = state_path(data_dir);
    if !path.is_file() {
        return Ok(Vec::new());
    }
    let state: PersistedRemoteState = read_json(&path, MAX_METADATA_BYTES)?;
    if state.schema_version != SCHEMA_VERSION {
        return Err(invalid("Unsupported remote installation state version."));
    }
    let Some(game) = state.games.get(game_id) else {
        return Ok(Vec::new());
    };
    Ok(game
        .artifacts
        .iter()
        .map(|(artifact_id, record)| ArtifactProgress {
            artifact_id: artifact_id.clone(),
            download_state: record.download,
            install_state: record.install,
            downloaded_bytes: record.downloaded_bytes,
            total_size_bytes: record.total_size_bytes,
        })
        .collect())
}

/// Return persisted download and install activity for every game.
pub fn all_artifact_progress(data_dir: &Path) -> Result<Vec<GameArtifactProgress>> {
    let path = state_path(data_dir);
    if !path.is_file() {
        return Ok(Vec::new());
    }
    let state: PersistedRemoteState = read_json(&path, MAX_METADATA_BYTES)?;
    if state.schema_version != SCHEMA_VERSION {
        return Err(invalid("Unsupported remote installation state version."));
    }
    Ok(state
        .games
        .iter()
        .filter(|(_, game)| !game.artifacts.is_empty())
        .map(|(game_id, game)| GameArtifactProgress {
            game_id: game_id.clone(),
            artifacts: game
                .artifacts
                .iter()
                .map(|(artifact_id, record)| ArtifactProgress {
                    artifact_id: artifact_id.clone(),
                    download_state: record.download,
                    install_state: record.install,
                    downloaded_bytes: record.downloaded_bytes,
                    total_size_bytes: record.total_size_bytes,
                })
                .collect(),
        })
        .collect())
}

pub fn installed_artifacts(data_dir: &Path, game_id: &str) -> Result<Vec<String>> {
    let state = load_state(data_dir)?;
    Ok(state
        .games
        .get(game_id)
        .map(|game| {
            game.artifacts
                .iter()
                .filter_map(|(id, record)| {
                    (record.install == InstallState::Installed).then_some(id.clone())
                })
                .collect()
        })
        .unwrap_or_default())
}

pub fn cache_artwork(
    server: &str,
    game_id: &str,
    asset: &AssetDescriptor,
    data_dir: &Path,
) -> Result<PathBuf> {
    let relative = safe_relative(&asset.path)?;
    if !asset.path.starts_with(&format!("{game_id}/metadata_art/"))
        && !asset.path.starts_with("metadata_art/")
    {
        return Err(invalid(
            "Artwork path is outside the game's metadata_art directory.",
        ));
    }
    if !valid_sha256(&asset.sha256) {
        return Err(invalid("Artwork SHA-256 is invalid."));
    }
    let extension = relative
        .extension()
        .and_then(|value| value.to_str())
        .unwrap_or("asset");
    let destination = remote_root(data_dir).join("artwork").join(format!(
        "{}.{}",
        asset.sha256.to_ascii_lowercase(),
        extension
    ));
    if destination.is_file() {
        let (size, hash) = hash_file(&destination)?;
        if size == asset.size_bytes && hash.eq_ignore_ascii_case(&asset.sha256) {
            return Ok(destination);
        }
        let _ = fs::remove_file(&destination);
    }
    let remote_path = if asset.path.starts_with(&format!("{game_id}/")) {
        asset.path.clone()
    } else {
        format!("{game_id}/{}", asset.path)
    };
    let bytes = fetch_bytes(server, &remote_path, asset.size_bytes)?;
    let hash = hex_sha256(&bytes);
    if bytes.len() as u64 != asset.size_bytes || !hash.eq_ignore_ascii_case(&asset.sha256) {
        return Err(invalid(
            "Artwork content does not match its published size and SHA-256.",
        ));
    }
    atomic_write(&destination, &bytes)?;
    Ok(destination)
}

pub fn cache_game_artwork(
    server: &str,
    metadata: &GameMetadata,
    data_dir: &Path,
) -> Result<BTreeMap<String, PathBuf>> {
    let mut cached = BTreeMap::new();
    for (key, value) in &metadata.metadata_art.assets {
        if key == "screenshots" {
            let screenshots = value
                .as_array()
                .ok_or_else(|| invalid("Screenshot artwork must be an array."))?;
            for (index, raw) in screenshots.iter().enumerate() {
                let asset: AssetDescriptor =
                    serde_json::from_value(raw.clone()).map_err(|error| {
                        invalid(format!("Invalid screenshot artwork descriptor: {error}"))
                    })?;
                let path = cache_artwork(server, &metadata.game_id, &asset, data_dir)?;
                cached.insert(format!("screenshot-{:03}", index + 1), path);
            }
        } else {
            let asset: AssetDescriptor = serde_json::from_value(value.clone())
                .map_err(|error| invalid(format!("Invalid artwork descriptor {key}: {error}")))?;
            let path = cache_artwork(server, &metadata.game_id, &asset, data_dir)?;
            cached.insert(key.clone(), path);
        }
    }
    Ok(cached)
}

fn fetch_bytes(server: &str, relative: &str, maximum: u64) -> Result<Vec<u8>> {
    let safe = safe_relative(relative)?;
    let path = safe.to_string_lossy().replace('\\', "/");
    let result = request_get_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1/library/{path}");
        ureq::get(&url)
            .timeout(Duration::from_secs(60))
            .call()
            .map_err(Box::new)
    })?;
    let response =
        result.map_err(|error| io_error("Could not download SAPIE library file", *error))?;
    let mut bytes = Vec::new();
    response
        .into_reader()
        .take(maximum + 1)
        .read_to_end(&mut bytes)
        .map_err(|error| io_error("Could not read SAPIE library file", error))?;
    if bytes.len() as u64 > maximum {
        return Err(invalid(
            "Downloaded SAPIE library file exceeds its size limit.",
        ));
    }
    Ok(bytes)
}

fn download_dependency_closure(
    metadata: &GameMetadata,
    requested_ids: &[String],
) -> Result<HashSet<String>> {
    let artifacts = metadata
        .installation
        .artifacts
        .iter()
        .map(|artifact| (artifact.id.as_str(), artifact))
        .collect::<HashMap<_, _>>();
    let mut selected = HashSet::new();
    let mut pending = VecDeque::new();
    for id in requested_ids {
        if !artifacts.contains_key(id.as_str()) {
            return Err(invalid(format!(
                "Requested artifact {id} is not present in game metadata."
            )));
        }
        pending.push_back(id.clone());
    }
    while let Some(id) = pending.pop_front() {
        if !selected.insert(id.clone()) {
            continue;
        }
        let artifact = artifacts.get(id.as_str()).ok_or_else(|| {
            invalid(format!(
                "Download dependency {id} is not present in game metadata."
            ))
        })?;
        for dependency in &artifact.download.depends_on {
            if !artifacts.contains_key(dependency.artifact_id.as_str()) {
                return Err(invalid(format!(
                    "Artifact {} depends on missing download artifact {}.",
                    artifact.id, dependency.artifact_id
                )));
            }
            pending.push_back(dependency.artifact_id.clone());
        }
    }
    Ok(selected)
}

fn download_dependencies_verified(
    artifact: &Artifact,
    game_id: &str,
    state: &PersistedRemoteState,
) -> bool {
    artifact.download.depends_on.iter().all(|dependency| {
        state
            .games
            .get(game_id)
            .and_then(|game| game.artifacts.get(&dependency.artifact_id))
            .is_some_and(|record| record.download == DownloadState::Verified)
    })
}

fn download_artifacts(
    server: &str,
    metadata: &GameMetadata,
    data_dir: &Path,
    state: &mut PersistedRemoteState,
    requested_ids: &[String],
) -> Result<()> {
    let selected = download_dependency_closure(metadata, requested_ids)?;
    let mut remaining = metadata
        .installation
        .artifacts
        .iter()
        .filter(|artifact| selected.contains(&artifact.id))
        // Existing files are rechecked every time; persisted "verified" state is
        // not trusted when the archive is missing or has changed on disk.
        .cloned()
        .collect::<VecDeque<_>>();

    while !remaining.is_empty() {
        let remaining_ids = remaining
            .iter()
            .map(|artifact| artifact.id.as_str())
            .collect::<HashSet<_>>();
        let mut candidates = remaining
            .iter()
            .filter(|artifact| {
                artifact
                    .download
                    .depends_on
                    .iter()
                    .all(|dependency| !remaining_ids.contains(dependency.artifact_id.as_str()))
                    && download_dependencies_verified(artifact, &metadata.game_id, state)
            })
            .cloned()
            .collect::<Vec<_>>();
        if candidates.is_empty() {
            return Err(invalid("Download dependencies cannot be satisfied; the package graph contains a cycle or missing state."));
        }
        candidates.sort_by(|a, b| {
            b.download
                .priority
                .cmp(&a.download.priority)
                .then_with(|| a.id.cmp(&b.id))
        });
        candidates.truncate(MAX_DOWNLOAD_WORKERS);
        for artifact in &candidates {
            let record = artifact_state_mut(state, &metadata.game_id, &artifact.id);
            record.download = DownloadState::Queued;
            record.downloaded_bytes = 0;
            record.total_size_bytes = artifact.archive.size_bytes;
        }
        save_state(data_dir, state)?;

        let (sender, receiver) = mpsc::channel::<DownloadEvent>();
        let mut first_error: Option<String> = None;
        std::thread::scope(|scope| {
            for artifact in candidates.iter().cloned() {
                let events = sender.clone();
                let data_dir = data_dir.to_path_buf();
                let server = server.to_owned();
                let game_id = metadata.game_id.clone();
                scope.spawn(move || {
                    let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                        download_one(&server, &game_id, &artifact, &data_dir, &events)
                    }))
                    .map_err(|_| "Artifact download worker panicked.".to_owned())
                    .and_then(|result| result.map_err(|error| error.to_string()));
                    let _ = events.send(DownloadEvent::Finished {
                        artifact_id: artifact.id,
                        result,
                    });
                });
            }
            drop(sender);

            for event in receiver {
                match event {
                    DownloadEvent::Progress {
                        artifact_id,
                        state: download_state,
                        downloaded_bytes,
                    } => {
                        let record = artifact_state_mut(state, &metadata.game_id, &artifact_id);
                        record.download = download_state;
                        record.downloaded_bytes = downloaded_bytes;
                        if let Err(error) = save_state(data_dir, state) {
                            if first_error.is_none() {
                                first_error = Some(error.to_string());
                            }
                        }
                    }
                    DownloadEvent::Finished {
                        artifact_id,
                        result,
                    } => {
                        let record = artifact_state_mut(state, &metadata.game_id, &artifact_id);
                        match result {
                            Ok((size, hash)) => {
                                record.download = DownloadState::Verified;
                                record.downloaded_bytes = size;
                                record.verified_size_bytes = Some(size);
                                record.verified_sha256 = Some(hash);
                            }
                            Err(error) => {
                                record.download = DownloadState::Failed;
                                if first_error.is_none() {
                                    first_error = Some(error);
                                }
                            }
                        }
                        remaining.retain(|artifact| artifact.id != artifact_id);
                        if let Err(error) = save_state(data_dir, state) {
                            if first_error.is_none() {
                                first_error = Some(error.to_string());
                            }
                        }
                    }
                }
            }
        });

        if let Some(error) = first_error {
            return Err(invalid(error));
        }
    }
    Ok(())
}

fn send_download_progress(
    events: &mpsc::Sender<DownloadEvent>,
    artifact_id: &str,
    state: DownloadState,
    downloaded_bytes: u64,
) {
    let _ = events.send(DownloadEvent::Progress {
        artifact_id: artifact_id.to_owned(),
        state,
        downloaded_bytes,
    });
}

fn download_one(
    server: &str,
    game_id: &str,
    artifact: &Artifact,
    data_dir: &Path,
    events: &mpsc::Sender<DownloadEvent>,
) -> Result<(u64, String)> {
    let directory = downloads_dir(data_dir, game_id);
    fs::create_dir_all(&directory)
        .map_err(|error| io_error("Could not create download directory", error))?;
    let final_path = directory.join(&artifact.file);
    if final_path.is_file() {
        let (size, hash) = hash_file(&final_path)?;
        if size == artifact.archive.size_bytes {
            send_download_progress(events, &artifact.id, DownloadState::Downloaded, size);
            send_download_progress(events, &artifact.id, DownloadState::Verifying, size);
            if hash.eq_ignore_ascii_case(&artifact.archive.sha256) {
                return Ok((size, hash));
            }
        }
        let _ = fs::remove_file(&final_path);
    }

    let partial = final_path.with_extension("part");
    let validator_path = final_path.with_extension("last-modified");
    let mut offset = fs::metadata(&partial).map(|value| value.len()).unwrap_or(0);
    if offset > artifact.archive.size_bytes {
        let _ = fs::remove_file(&partial);
        offset = 0;
    }
    send_download_progress(events, &artifact.id, DownloadState::Downloading, offset);

    let last_modified = fs::read_to_string(&validator_path).ok();
    let result = request_get_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1/library/{game_id}/{}", artifact.file);
        let mut request = ureq::get(&url).timeout(Duration::from_secs(300));
        if offset > 0 {
            request = request.set("Range", &format!("bytes={offset}-"));
            if let Some(value) = last_modified
                .as_deref()
                .filter(|value| !value.trim().is_empty())
            {
                request = request.set("If-Range", value.trim());
            }
        }
        request.call().map_err(Box::new)
    })?;
    let response = match result {
        Ok(response) => response,
        Err(error)
            if matches!(error.as_ref(), ureq::Error::Status(416, _))
                && offset == artifact.archive.size_bytes =>
        {
            send_download_progress(events, &artifact.id, DownloadState::Downloaded, offset);
            send_download_progress(events, &artifact.id, DownloadState::Verifying, offset);
            let (size, hash) = hash_file(&partial)?;
            if size == artifact.archive.size_bytes
                && hash.eq_ignore_ascii_case(&artifact.archive.sha256)
            {
                fs::rename(&partial, &final_path)
                    .map_err(|error| io_error("Could not finalize resumed download", error))?;
                return Ok((size, hash));
            }
            let _ = fs::remove_file(&partial);
            return download_one(server, game_id, artifact, data_dir, events);
        }
        Err(error) if matches!(error.as_ref(), ureq::Error::Status(416, _)) && offset > 0 => {
            let _ = fs::remove_file(&partial);
            return download_one(server, game_id, artifact, data_dir, events);
        }
        Err(error) if matches!(error.as_ref(), ureq::Error::Status(416, _)) => {
            return Err(invalid(format!(
                "Server rejected a full artifact request for {} with HTTP 416.",
                artifact.id
            )));
        }
        Err(error) => return Err(io_error("Could not download game artifact", *error)),
    };
    let status = response.status();
    let append = offset > 0 && status == 206;
    if offset > 0 && status == 206 {
        let range = response.header("Content-Range").unwrap_or_default();
        if !range.starts_with(&format!("bytes {offset}-")) {
            return Err(invalid(
                "Server returned an unexpected Content-Range for a resumed download.",
            ));
        }
    }
    if status != 200 && status != 206 {
        return Err(invalid(format!(
            "Artifact download returned HTTP {status}."
        )));
    }
    let etag = response.header("Last-Modified").map(str::to_owned);
    if let Some(value) = etag {
        atomic_write(&validator_path, value.as_bytes())?;
    }
    let mut output = OpenOptions::new()
        .create(true)
        .write(true)
        .append(append)
        .truncate(!append)
        .open(&partial)
        .map_err(|error| io_error("Could not open partial artifact file", error))?;
    let mut reader = response.into_reader().take(
        artifact
            .archive
            .size_bytes
            .saturating_sub(if append { offset } else { 0 })
            + 1,
    );
    let mut downloaded = if append { offset } else { 0 };
    let mut last_reported = downloaded;
    let mut buffer = [0u8; 64 * 1024];
    loop {
        let count = reader
            .read(&mut buffer)
            .map_err(|error| io_error("Artifact download failed", error))?;
        if count == 0 {
            break;
        }
        downloaded = downloaded.saturating_add(count as u64);
        if downloaded > artifact.archive.size_bytes {
            drop(output);
            let _ = fs::remove_file(&partial);
            return Err(invalid(format!(
                "Artifact {} exceeded its declared size.",
                artifact.id
            )));
        }
        output
            .write_all(&buffer[..count])
            .map_err(|error| io_error("Could not write downloaded artifact", error))?;
        if downloaded.saturating_sub(last_reported) >= 4 * 1024 * 1024
            || downloaded == artifact.archive.size_bytes
        {
            send_download_progress(events, &artifact.id, DownloadState::Downloading, downloaded);
            last_reported = downloaded;
        }
    }
    output
        .sync_all()
        .map_err(|error| io_error("Could not sync downloaded artifact", error))?;
    drop(output);

    if downloaded != artifact.archive.size_bytes {
        return Err(io_error(
            "Artifact download is incomplete",
            format!(
                "received {downloaded} of {} bytes",
                artifact.archive.size_bytes
            ),
        ));
    }
    send_download_progress(events, &artifact.id, DownloadState::Downloaded, downloaded);
    send_download_progress(events, &artifact.id, DownloadState::Verifying, downloaded);
    let (size, hash) = hash_file(&partial)?;
    if size != artifact.archive.size_bytes {
        return Err(invalid(format!(
            "Artifact {} size does not match its published metadata.",
            artifact.id
        )));
    }
    if !hash.eq_ignore_ascii_case(&artifact.archive.sha256) {
        let _ = fs::remove_file(&partial);
        return Err(invalid(format!(
            "Artifact {} failed SHA-256 verification.",
            artifact.id
        )));
    }
    fs::rename(&partial, &final_path)
        .map_err(|error| io_error("Could not finalize downloaded artifact", error))?;
    Ok((size, hash))
}

/// Copy and sync a regular file into a same-directory temporary file, then
/// atomically rename it into place. Unlike rename(source, target), this works
/// when source and target are on different filesystems or Windows volumes.
fn copy_file_atomic(source: &Path, destination: &Path) -> Result<()> {
    let source_info = fs::symlink_metadata(source)
        .map_err(|error| io_error("Could not inspect file copy source", error))?;
    if source_info.file_type().is_symlink() || !source_info.is_file() {
        return Err(invalid("Installation copy source must be a regular file."));
    }
    let parent = destination
        .parent()
        .ok_or_else(|| invalid("Installation destination has no parent directory."))?;
    fs::create_dir_all(parent)
        .map_err(|error| io_error("Could not create installation destination directory", error))?;
    if fs::symlink_metadata(destination).is_ok() {
        return Err(invalid(
            "Atomic installation copy destination already exists.",
        ));
    }
    let name = destination
        .file_name()
        .and_then(|value| value.to_str())
        .unwrap_or("game-file");
    let temporary = parent.join(format!(".{name}.sapie-{}.tmp", unique_stamp()));
    let mut input = File::open(source)
        .map_err(|error| io_error("Could not open installation copy source", error))?;
    let mut output = OpenOptions::new()
        .create_new(true)
        .write(true)
        .open(&temporary)
        .map_err(|error| io_error("Could not create atomic installation temporary file", error))?;
    let copy_result = io::copy(&mut input, &mut output);
    if let Err(error) = copy_result {
        drop(output);
        let _ = fs::remove_file(&temporary);
        return Err(io_error("Could not copy verified game file", error));
    }
    if let Err(error) = output.set_permissions(source_info.permissions()) {
        drop(output);
        let _ = fs::remove_file(&temporary);
        return Err(io_error("Could not preserve game file permissions", error));
    }
    if let Err(error) = output.sync_all() {
        drop(output);
        let _ = fs::remove_file(&temporary);
        return Err(io_error("Could not sync installed game file", error));
    }
    drop(output);
    if let Err(error) = fs::rename(&temporary, destination) {
        let _ = fs::remove_file(&temporary);
        return Err(io_error(
            "Could not atomically activate installed game file",
            error,
        ));
    }
    #[cfg(unix)]
    {
        let directory = File::open(parent)
            .map_err(|error| io_error("Could not open installation directory for sync", error))?;
        directory
            .sync_all()
            .map_err(|error| io_error("Could not sync installation directory", error))?;
    }
    Ok(())
}

fn hash_file(path: &Path) -> Result<(u64, String)> {
    let mut file = File::open(path)
        .map_err(|error| io_error("Could not open file for SHA-256 verification", error))?;
    let mut hasher = Sha256::new();
    let mut size = 0u64;
    let mut buffer = [0u8; 64 * 1024];
    loop {
        let count = file
            .read(&mut buffer)
            .map_err(|error| io_error("Could not hash file", error))?;
        if count == 0 {
            break;
        }
        hasher.update(&buffer[..count]);
        size += count as u64;
    }
    Ok((size, format!("{:x}", hasher.finalize())))
}

fn hex_sha256(bytes: &[u8]) -> String {
    format!("{:x}", Sha256::digest(bytes))
}

fn clean_destination(value: &str) -> Result<PathBuf> {
    if value == "." {
        return Ok(PathBuf::new());
    }
    safe_relative(value)
}

fn evaluate_dependency(
    expression: &DependencyExpression,
    game_id: &str,
    metadata: &GameMetadata,
    state: &PersistedRemoteState,
) -> bool {
    if let Some(children) = &expression.all {
        return children
            .iter()
            .all(|condition| evaluate_dependency(condition, game_id, metadata, state));
    }
    if let Some(children) = &expression.any {
        return children
            .iter()
            .any(|condition| evaluate_dependency(condition, game_id, metadata, state));
    }
    match expression.predicate_type.as_deref() {
        Some("game") => {
            expression.game_id.as_deref() == Some(game_id)
                && expression.status.as_deref() == Some("installed")
                && game_status(metadata, state) == "installed"
        }
        Some("artifact") => {
            expression.status.as_deref() == Some("installed")
                && expression.artifact_id.as_ref().is_some_and(|id| {
                    state
                        .games
                        .get(game_id)
                        .and_then(|game| game.artifacts.get(id))
                        .is_some_and(|record| record.install == InstallState::Installed)
                })
        }
        _ => false,
    }
}

pub fn saved_install_root(game_id: &str, data_dir: &Path) -> Result<Option<PathBuf>> {
    if !safe_game_id(game_id) {
        return Err(invalid("Game ID must be a six-digit string."));
    }
    let state = load_state(data_dir)?;
    let Some(value) = state
        .games
        .get(game_id)
        .and_then(|game| game.install_root.as_deref())
    else {
        return Ok(None);
    };
    let path = PathBuf::from(value);
    if !path.is_absolute() {
        return Err(invalid(
            "Saved remote game installation root is not absolute.",
        ));
    }
    let info = match fs::symlink_metadata(&path) {
        Ok(info) => info,
        Err(error) if error.kind() == io::ErrorKind::NotFound => return Ok(None),
        Err(error) => {
            return Err(io_error(
                "Could not inspect saved game installation root",
                error,
            ));
        }
    };
    if info.file_type().is_symlink() || !info.is_dir() {
        return Err(invalid(
            "Saved remote game installation root is not a regular directory.",
        ));
    }
    let canonical = path
        .canonicalize()
        .map_err(|error| io_error("Could not resolve saved game installation root", error))?;
    Ok(Some(canonical))
}

pub fn is_game_installed(metadata: &GameMetadata, data_dir: &Path) -> Result<bool> {
    let state = load_state(data_dir)?;
    Ok(game_status(metadata, &state) == "installed")
}

/// Uninstall a remotely installed game using the local install receipts.
///
/// Installed files are removed only when their current size and SHA-256 still match
/// the recorded package output. If an artifact replaced an existing file, its retained
/// backup is restored. Files that no longer match any managed version are left alone.
pub fn uninstall_game(game_id: &str, data_dir: &Path) -> Result<UninstallResult> {
    if !safe_game_id(game_id) {
        return Err(invalid("Game ID must be a six-digit string."));
    }

    let mut state = load_state(data_dir)?;
    let game_state = state.games.get(game_id).cloned().ok_or_else(|| {
        invalid(format!(
            "No local installation state exists for game {game_id}."
        ))
    })?;
    let install_root_value = game_state
        .install_root
        .as_deref()
        .ok_or_else(|| invalid("This remote game has no saved installation directory."))?;
    let install_root_input = PathBuf::from(install_root_value);
    if !install_root_input.is_absolute() {
        return Err(invalid(
            "Saved remote game installation root is not absolute.",
        ));
    }
    let install_root =
        canonical_regular_directory(&install_root_input, "remote game installation root")?;

    let remote =
        canonical_regular_directory(&remote_root(data_dir), "remote library state directory")?;
    let receipt_dir = receipts_dir(data_dir, game_id);
    let receipt_dir_exists =
        require_regular_directory_if_present(&receipt_dir, "installation receipt directory")?;
    let canonical_receipt_dir = if receipt_dir_exists {
        let value = canonical_regular_directory(&receipt_dir, "installation receipt directory")?;
        if !value.starts_with(&remote) || value == remote {
            return Err(invalid(
                "Installation receipt directory is outside the remote library state directory.",
            ));
        }
        Some(value)
    } else {
        None
    };

    let mut receipts: Vec<(InstallReceipt, Option<PathBuf>, Option<PathBuf>)> = Vec::new();
    let mut staging_roots = HashSet::<PathBuf>::new();

    if let Some(receipt_directory) = canonical_receipt_dir.as_ref() {
        for entry in fs::read_dir(receipt_directory)
            .map_err(|error| io_error("Could not inspect installation receipts", error))?
        {
            let entry = entry
                .map_err(|error| io_error("Could not read installation receipt entry", error))?;
            let path = entry.path();
            let entry_type = entry
                .file_type()
                .map_err(|error| io_error("Could not inspect installation receipt type", error))?;
            if entry_type.is_symlink() || !entry_type.is_file() {
                return Err(invalid("Installation receipts must be regular JSON files."));
            }
            if path.extension().and_then(|value| value.to_str()) != Some("json") {
                return Err(invalid(
                    "Unexpected file in the installation receipt directory.",
                ));
            }

            let artifact_id = path
                .file_stem()
                .and_then(|value| value.to_str())
                .ok_or_else(|| invalid("Installation receipt has an invalid file name."))?;
            if !safe_artifact_id(artifact_id) {
                return Err(invalid("Installation receipt has an invalid artifact ID."));
            }
            let receipt: InstallReceipt = read_json(&path, MAX_METADATA_BYTES)?;
            if receipt.schema_version != SCHEMA_VERSION
                || receipt.game_id != game_id
                || receipt.artifact_id != artifact_id
            {
                return Err(invalid(format!(
                    "Installation receipt {artifact_id} does not match this game."
                )));
            }

            let mut paths = HashSet::new();
            for file in &receipt.files {
                let relative = safe_relative(&file.path)?;
                let normalized = relative.to_string_lossy().replace('\\', "/");
                if !paths.insert(normalized) || !valid_sha256(&file.sha256) {
                    return Err(invalid(format!("Installation receipt {artifact_id} contains invalid or duplicate file entries.")));
                }
            }

            let backup_root = if let Some(value) = receipt.retained_backup_dir.as_deref() {
                let input = PathBuf::from(value);
                if !input.is_absolute()
                    || input.file_name().and_then(|name| name.to_str()) != Some("backup")
                {
                    return Err(invalid(format!(
                        "Installation receipt {artifact_id} has an unsafe backup directory."
                    )));
                }
                let staging_base = canonical_regular_directory(
                    &remote.join("staging"),
                    "installation staging directory",
                )?;
                let backup =
                    canonical_regular_directory(&input, "retained installation backup directory")?;
                let stage_input = input
                    .parent()
                    .ok_or_else(|| invalid("Installation backup has no staging parent."))?;
                let stage = canonical_regular_directory(stage_input, "installation staging root")?;
                if !stage.starts_with(&staging_base)
                    || stage == staging_base
                    || backup.parent() != Some(stage.as_path())
                    || !backup.starts_with(&staging_base)
                {
                    return Err(invalid(format!("Installation receipt {artifact_id} backup is outside its staging directory.")));
                }
                for file in &receipt.files {
                    ensure_no_symlink_ancestors(&backup, &file.path)?;
                    let backup_file = backup.join(safe_relative(&file.path)?);
                    match fs::symlink_metadata(&backup_file) {
                        Ok(info) if info.file_type().is_symlink() || !info.is_file() => {
                            return Err(invalid(format!(
                                "Retained backup for {} is not a regular file.",
                                file.path
                            )));
                        }
                        Ok(_) => {}
                        Err(error) if error.kind() == io::ErrorKind::NotFound => {}
                        Err(error) => {
                            return Err(io_error(
                                "Could not inspect retained installation backup",
                                error,
                            ))
                        }
                    }
                }
                staging_roots.insert(stage.clone());
                Some((backup, stage))
            } else {
                None
            };
            receipts.push((
                receipt,
                backup_root.as_ref().map(|(backup, _)| backup.clone()),
                backup_root.map(|(_, stage)| stage),
            ));
        }
    }

    for (artifact_id, artifact_state) in &game_state.artifacts {
        if artifact_state.install == InstallState::Installed
            && !receipts
                .iter()
                .any(|(receipt, _, _)| receipt.artifact_id == *artifact_id)
        {
            return Err(invalid(format!(
                "Installed artifact {artifact_id} has no receipt; refusing an unsafe uninstall."
            )));
        }
    }

    // Newer artifacts are unwound first. Repeated passes also handle receipts whose
    // timestamps share a second and whose directory enumeration order is unspecified.
    receipts.sort_by(|a, b| {
        b.0.installed_at
            .cmp(&a.0.installed_at)
            .then_with(|| b.0.artifact_id.cmp(&a.0.artifact_id))
    });

    let mut removed_files = 0usize;
    let mut restored_files = 0usize;
    for _ in 0..=receipts.len() {
        let mut changed = false;
        for (receipt, backup_root, _) in &receipts {
            for file in &receipt.files {
                ensure_no_symlink_ancestors(&install_root, &file.path)?;
                let target = install_root.join(safe_relative(&file.path)?);
                match fs::symlink_metadata(&target) {
                    Ok(info) if info.file_type().is_symlink() || !info.is_file() => {
                        continue;
                    }
                    Ok(_) => {
                        let (size, hash) = hash_file(&target)?;
                        if size != file.size_bytes || !hash.eq_ignore_ascii_case(&file.sha256) {
                            continue;
                        }
                        fs::remove_file(&target).map_err(|error| {
                            io_error("Could not remove an unchanged installed game file", error)
                        })?;
                        removed_files += 1;
                        changed = true;
                    }
                    Err(error) if error.kind() == io::ErrorKind::NotFound => {}
                    Err(error) => {
                        return Err(io_error("Could not inspect installed game file", error))
                    }
                }
                if let Some(backup_root) = backup_root {
                    ensure_no_symlink_ancestors(backup_root, &file.path)?;
                    let backup = backup_root.join(safe_relative(&file.path)?);
                    match fs::symlink_metadata(&backup) {
                        Ok(info) if info.file_type().is_symlink() || !info.is_file() => {
                            return Err(invalid(format!(
                                "Retained backup for {} is not a regular file.",
                                file.path
                            )));
                        }
                        Ok(_) => {
                            copy_file_atomic(&backup, &target)?;
                            restored_files += 1;
                            changed = true;
                        }
                        Err(error) if error.kind() == io::ErrorKind::NotFound => {}
                        Err(error) => {
                            return Err(io_error(
                                "Could not inspect retained installation backup",
                                error,
                            ))
                        }
                    }
                }
            }
        }
        if !changed {
            break;
        }
    }

    // Count unique files that remain but are neither a recorded installed version nor
    // a retained original. These are treated as user-owned modifications and preserved.
    let mut seen_paths = HashSet::new();
    let mut preserved_files = 0usize;
    for (receipt, _, _) in &receipts {
        for file in &receipt.files {
            let relative = safe_relative(&file.path)?;
            let normalized = relative.to_string_lossy().replace('\\', "/");
            if !seen_paths.insert(normalized) {
                continue;
            }
            ensure_no_symlink_ancestors(&install_root, &file.path)?;
            let target = install_root.join(&relative);
            let target_info = match fs::symlink_metadata(&target) {
                Ok(info) => info,
                Err(error) if error.kind() == io::ErrorKind::NotFound => continue,
                Err(error) => return Err(io_error("Could not inspect remaining game file", error)),
            };
            if target_info.file_type().is_symlink() || !target_info.is_file() {
                preserved_files += 1;
                continue;
            }
            let (size, hash) = hash_file(&target)?;
            let matches_managed_version = receipts.iter().any(|(other, _, _)| {
                other.files.iter().any(|candidate| {
                    candidate.path == file.path
                        && candidate.size_bytes == size
                        && candidate.sha256.eq_ignore_ascii_case(&hash)
                })
            });
            let matches_retained_backup = receipts
                .iter()
                .filter_map(|(_, root, _)| root.as_ref())
                .any(|root| {
                    let backup = root.join(&relative);
                    fs::symlink_metadata(&backup)
                        .is_ok_and(|info| info.is_file() && !info.file_type().is_symlink())
                        && hash_file(&backup).is_ok_and(|(backup_size, backup_hash)| {
                            backup_size == size && backup_hash == hash
                        })
                });
            if !matches_managed_version && !matches_retained_backup {
                preserved_files += 1;
            }
        }
    }

    let complete = preserved_files == 0;
    if complete {
        if let Some(game) = state.games.get_mut(game_id) {
            game.install_root = None;
            for artifact in game.artifacts.values_mut() {
                artifact.install = InstallState::Blocked;
            }
        }
    }
    save_state(data_dir, &state)?;

    // Keep verified downloads for a future reinstall. An incomplete uninstall keeps
    // install state, receipts and backup directories so the user can resolve the
    // remaining files and safely retry. Completed uninstalls can discard those records.
    let recovery_backups_retained = !complete && !staging_roots.is_empty();
    if complete {
        if let Some(receipt_directory) = canonical_receipt_dir {
            let _ = fs::remove_dir_all(receipt_directory);
        }
        for staging_root in staging_roots {
            let _ = fs::remove_dir_all(staging_root);
        }
    }

    Ok(UninstallResult {
        game_id: game_id.to_owned(),
        install_root,
        removed_files,
        restored_files,
        preserved_files,
        recovery_backups_retained,
        complete,
    })
}

pub fn download_required_artifacts(
    server: &str,
    game_id: &str,
    data_dir: &Path,
) -> Result<Vec<ArtifactProgress>> {
    if !safe_game_id(game_id) {
        return Err(invalid("Game ID must be a six-digit string."));
    }
    let catalog = fetch_catalog(server, data_dir)?;
    if !catalog.games.iter().any(|game| game.id == game_id) {
        return Err(invalid(format!(
            "Game {game_id} is not published in this SAPIE library."
        )));
    }
    let metadata = fetch_game_metadata(server, game_id, data_dir)?;
    validate_metadata(&metadata, game_id)?;
    let mut state = load_state(data_dir)?;
    download_artifacts(
        server,
        &metadata,
        data_dir,
        &mut state,
        &metadata.installation.required_artifacts,
    )?;
    artifact_progress(data_dir, game_id)
}

pub fn download_artifact(
    server: &str,
    game_id: &str,
    artifact_id: &str,
    data_dir: &Path,
) -> Result<Vec<ArtifactProgress>> {
    if !safe_game_id(game_id) {
        return Err(invalid("Game ID must be a six-digit string."));
    }
    let metadata = fetch_game_metadata(server, game_id, data_dir)?;
    validate_metadata(&metadata, game_id)?;
    if !metadata
        .installation
        .artifacts
        .iter()
        .any(|artifact| artifact.id == artifact_id)
    {
        return Err(invalid(format!(
            "Artifact {artifact_id} is not present in game {game_id} metadata."
        )));
    }
    let mut state = load_state(data_dir)?;
    download_artifacts(
        server,
        &metadata,
        data_dir,
        &mut state,
        &[artifact_id.to_owned()],
    )?;
    artifact_progress(data_dir, game_id)
}

fn pending_required_artifact_ids(
    metadata: &GameMetadata,
    state: &PersistedRemoteState,
) -> Vec<String> {
    metadata
        .installation
        .required_artifacts
        .iter()
        .filter(|artifact_id| {
            !state
                .games
                .get(&metadata.game_id)
                .and_then(|game| game.artifacts.get(*artifact_id))
                .is_some_and(|record| record.install == InstallState::Installed)
        })
        .cloned()
        .collect()
}

fn eligible_required_artifact_ids(
    pending: &[String],
    metadata: &GameMetadata,
    state: &PersistedRemoteState,
) -> Vec<String> {
    pending
        .iter()
        .filter(|artifact_id| {
            let already_installed = state
                .games
                .get(&metadata.game_id)
                .and_then(|game| game.artifacts.get(*artifact_id))
                .is_some_and(|record| record.install == InstallState::Installed);
            !already_installed
                && metadata
                    .installation
                    .artifacts
                    .iter()
                    .find(|artifact| artifact.id.as_str() == artifact_id.as_str())
                    .is_some_and(|artifact| {
                        evaluate_dependency(
                            &artifact.install.depends_on,
                            &metadata.game_id,
                            metadata,
                            state,
                        )
                    })
        })
        .cloned()
        .collect()
}

fn verify_required_artifact_downloads(
    metadata: &GameMetadata,
    data_dir: &Path,
    state: &PersistedRemoteState,
) -> Result<()> {
    for artifact_id in &metadata.installation.required_artifacts {
        let record = state
            .games
            .get(&metadata.game_id)
            .and_then(|game| game.artifacts.get(artifact_id));
        if record.is_some_and(|record| record.install == InstallState::Installed) {
            continue;
        }
        let is_verified = record.is_some_and(|record| record.download == DownloadState::Verified);
        let archive = metadata
            .installation
            .artifacts
            .iter()
            .find(|artifact| artifact.id == *artifact_id)
            .ok_or_else(|| {
                invalid(format!(
                    "Required artifact {artifact_id} is missing from metadata."
                ))
            })?;
        let archive_path = downloads_dir(data_dir, &metadata.game_id).join(&archive.file);
        if !is_verified || !archive_path.is_file() {
            return Err(invalid(format!(
                "Required artifact {artifact_id} must be downloaded and verified before installation."
            )));
        }
        let (actual_size, actual_hash) = hash_file(&archive_path)?;
        if actual_size != archive.archive.size_bytes
            || !actual_hash.eq_ignore_ascii_case(&archive.archive.sha256)
        {
            return Err(invalid(format!(
                "Required artifact {artifact_id} no longer matches its verified size and SHA-256."
            )));
        }
    }
    Ok(())
}

pub fn install_game(
    server: &str,
    game_id: &str,
    install_root: &Path,
    data_dir: &Path,
) -> Result<InstallResult> {
    let catalog = fetch_catalog(server, data_dir)?;
    if !catalog.games.iter().any(|game| game.id == game_id) {
        return Err(invalid(format!(
            "Game {game_id} is not published in this SAPIE library."
        )));
    }
    let metadata = fetch_game_metadata(server, game_id, data_dir)?;
    validate_metadata(&metadata, game_id)?;
    let mut state = load_state(data_dir)?;
    fs::create_dir_all(install_root)
        .map_err(|error| io_error("Could not create game installation directory", error))?;
    let install_root = install_root
        .canonicalize()
        .map_err(|error| io_error("Could not resolve game installation directory", error))?;
    let install_root_text = install_root.to_string_lossy().into_owned();
    let game_state = state.games.entry(game_id.to_owned()).or_default();
    let previous_root = game_state.install_root.as_deref();
    let root_has_files = fs::read_dir(&install_root)
        .map(|mut entries| entries.next().is_some())
        .unwrap_or(false);
    let installation_root_changed = previous_root
        .is_some_and(|previous| previous != install_root_text)
        || (previous_root.is_some() && !root_has_files);
    if installation_root_changed {
        for artifact in game_state.artifacts.values_mut() {
            artifact.install = InstallState::Blocked;
        }
    }
    game_state.install_root = Some(install_root_text);
    save_state(data_dir, &state)?;
    verify_required_artifact_downloads(&metadata, data_dir, &state)?;
    let mut pending = pending_required_artifact_ids(&metadata, &state);
    while !pending.is_empty() {
        let state_now = load_state(data_dir)?;
        let eligible_ids = eligible_required_artifact_ids(&pending, &metadata, &state_now);
        let eligible = eligible_ids
            .iter()
            .filter_map(|artifact_id| {
                metadata
                    .installation
                    .artifacts
                    .iter()
                    .find(|artifact| artifact.id == *artifact_id)
                    .cloned()
            })
            .collect::<Vec<_>>();
        if eligible.is_empty() {
            return Err(invalid(format!(
                "Required artifacts are waiting for installation dependencies: {}.",
                pending.join(", ")
            )));
        }

        let mut candidate_plans = Vec::with_capacity(eligible.len());
        for artifact in eligible {
            artifact_state_mut(&mut state, game_id, &artifact.id).install = InstallState::Ready;
            save_state(data_dir, &state)?;
            match load_install_plan(server, &metadata, &artifact, data_dir) {
                Ok(plan) => candidate_plans.push((artifact, plan)),
                Err(error) => {
                    artifact_state_mut(&mut state, game_id, &artifact.id).install =
                        InstallState::Failed;
                    let _ = save_state(data_dir, &state);
                    return Err(error);
                }
            }
        }

        let selected_indices = select_parallel_install_batch(
            &candidate_plans
                .iter()
                .map(|(_, plan)| plan.clone())
                .collect::<Vec<_>>(),
            MAX_INSTALL_WORKERS,
        );
        if selected_indices.is_empty() {
            return Err(invalid(
                "No required artifact could be scheduled for installation.",
            ));
        }
        let selected = selected_indices
            .into_iter()
            .map(|index| candidate_plans[index].clone())
            .collect::<Vec<_>>();
        for (artifact, _) in &selected {
            let record = artifact_state_mut(&mut state, game_id, &artifact.id);
            record.install = InstallState::Installing;
            record.download = DownloadState::Verified;
        }
        save_state(data_dir, &state)?;

        let mut extracted = extract_install_batch(&selected, &install_root, data_dir);
        let order = selected
            .iter()
            .enumerate()
            .map(|(index, (artifact, _))| (artifact.id.clone(), index))
            .collect::<HashMap<_, _>>();
        extracted.sort_by_key(|(artifact_id, _, _)| {
            order.get(artifact_id).copied().unwrap_or(usize::MAX)
        });

        let mut installed_ids = Vec::new();
        let mut first_error: Option<String> = None;
        for (artifact_id, plan, result) in extracted {
            let artifact = selected
                .iter()
                .find(|(artifact, _)| artifact.id == artifact_id)
                .map(|(artifact, _)| artifact.clone())
                .ok_or_else(|| {
                    invalid(format!(
                        "Extracted artifact {artifact_id} disappeared from the selected batch."
                    ))
                })?;
            match result {
                Ok(stage_root) => {
                    if let Err(error) = finalize_install_artifact(
                        &plan,
                        &stage_root,
                        &metadata,
                        &artifact,
                        &install_root,
                        data_dir,
                        &mut state,
                    ) {
                        if first_error.is_none() {
                            first_error = Some(error.to_string());
                        }
                    } else {
                        installed_ids.push(artifact_id);
                    }
                }
                Err(error) => {
                    artifact_state_mut(&mut state, game_id, &artifact_id).install =
                        InstallState::Failed;
                    let _ = save_state(data_dir, &state);
                    if first_error.is_none() {
                        first_error = Some(error);
                    }
                }
            }
        }
        pending.retain(|artifact_id| !installed_ids.contains(artifact_id));
        if let Some(error) = first_error {
            return Err(invalid(error));
        }
    }
    save_state(data_dir, &state)?;
    let installed = state
        .games
        .get(game_id)
        .map(|game| {
            game.artifacts
                .iter()
                .filter_map(|(id, record)| {
                    (record.install == InstallState::Installed).then_some(id.clone())
                })
                .collect()
        })
        .unwrap_or_default();
    Ok(InstallResult {
        game_id: game_id.to_owned(),
        install_root,
        game_status: game_status(&metadata, &state),
        installed_artifacts: installed,
    })
}

pub fn install_optional_artifact(
    server: &str,
    game_id: &str,
    artifact_id: &str,
    install_root: &Path,
    data_dir: &Path,
) -> Result<InstallResult> {
    let metadata = fetch_game_metadata(server, game_id, data_dir)?;
    validate_metadata(&metadata, game_id)?;
    let artifact = metadata
        .installation
        .artifacts
        .iter()
        .find(|item| item.id == artifact_id)
        .ok_or_else(|| {
            invalid(format!(
                "Artifact {artifact_id} is not in game {game_id}'s manifest."
            ))
        })?;
    ensure_optional_artifact(artifact)?;
    let root_info = fs::symlink_metadata(install_root)
        .map_err(|error| io_error("Could not inspect saved game installation root", error))?;
    if root_info.file_type().is_symlink() || !root_info.is_dir() {
        return Err(invalid(
            "Optional packages require a regular game installation directory.",
        ));
    }
    let install_root = install_root
        .canonicalize()
        .map_err(|error| io_error("Could not resolve saved game installation root", error))?;
    let mut state = load_state(data_dir)?;
    let saved_root = state
        .games
        .get(game_id)
        .and_then(|game| game.install_root.as_deref());
    match saved_root {
        Some(saved_root) => {
            let saved_root = Path::new(saved_root).canonicalize().map_err(|error| {
                io_error("Could not resolve previously selected game root", error)
            })?;
            if saved_root != install_root {
                return Err(invalid(
                    "Optional artifact installation must use the game's previously selected installation directory.",
                ));
            }
        }
        None => {
            state
                .games
                .entry(game_id.to_owned())
                .or_default()
                .install_root = Some(install_root.to_string_lossy().into_owned());
            save_state(data_dir, &state)?;
        }
    }
    let is_verified = state
        .games
        .get(game_id)
        .and_then(|game| game.artifacts.get(artifact_id))
        .is_some_and(|record| record.download == DownloadState::Verified);
    if !is_verified {
        return Err(invalid(format!(
            "Artifact {artifact_id} must be downloaded and verified before installation."
        )));
    }
    if !evaluate_dependency(&artifact.install.depends_on, game_id, &metadata, &state) {
        return Err(invalid(format!(
            "Artifact {artifact_id} is waiting for installation dependencies."
        )));
    }
    install_artifact(
        server,
        &metadata,
        artifact,
        &install_root,
        data_dir,
        &mut state,
    )?;
    save_state(data_dir, &state)?;
    let installed = state
        .games
        .get(game_id)
        .map(|game| {
            game.artifacts
                .iter()
                .filter_map(|(id, record)| {
                    (record.install == InstallState::Installed).then_some(id.clone())
                })
                .collect()
        })
        .unwrap_or_default();
    Ok(InstallResult {
        game_id: game_id.to_owned(),
        install_root: install_root.to_path_buf(),
        game_status: game_status(&metadata, &state),
        installed_artifacts: installed,
    })
}

fn ensure_optional_artifact(artifact: &Artifact) -> Result<()> {
    if artifact.required_for_game_install {
        return Err(invalid(format!(
            "Artifact {} is required for the base game and must be installed through install_game.",
            artifact.id
        )));
    }
    Ok(())
}

fn manifest_from_verified_archive(
    archive_path: &Path,
    artifact: &Artifact,
) -> Result<ArtifactFileManifest> {
    let file = File::open(archive_path).map_err(|error| {
        io_error(
            "Could not open verified archive to inspect its contents",
            error,
        )
    })?;
    let decoder = GzDecoder::new(file);
    let mut archive = Archive::new(decoder);
    let entries = archive
        .entries()
        .map_err(|error| io_error("Could not inspect verified archive entries", error))?;
    let mut files = Vec::new();
    let mut archive_paths = HashSet::new();
    let mut expanded = 0u64;
    let mut entry_count = 0usize;

    for entry in entries {
        let mut entry =
            entry.map_err(|error| io_error("Could not inspect archive entry", error))?;
        entry_count += 1;
        if entry_count > MAX_ARCHIVE_ENTRIES {
            return Err(invalid("Archive exceeds the file-count safety limit."));
        }
        let entry_type = entry.header().entry_type();
        let raw_path = entry
            .path()
            .map_err(|error| invalid(format!("Archive contains an invalid path: {error}")))?
            .to_string_lossy()
            .into_owned();
        let archive_name = archive_entry_path(&raw_path)?;
        if entry_type.is_dir() {
            continue;
        }
        if !entry_type.is_file() {
            return Err(invalid(format!(
                "Archive entry {archive_name} uses an unsupported type (links and special files are rejected)."
            )));
        }
        if !archive_paths.insert(archive_name.to_ascii_lowercase()) {
            return Err(invalid(format!(
                "Archive contains duplicate file {archive_name}."
            )));
        }

        let expected_size = entry.size();
        expanded = expanded
            .checked_add(expected_size)
            .ok_or_else(|| invalid("Archive expanded size overflowed."))?;
        if expanded > MAX_EXPANDED_BYTES {
            return Err(invalid("Archive exceeds the expanded-size safety limit."));
        }

        let mapped = installation_output_paths(Path::new(&archive_name), &artifact.install)?;
        let mut hasher = Sha256::new();
        let mut total = 0u64;
        let mut buffer = [0u8; 64 * 1024];
        loop {
            let count = entry
                .read(&mut buffer)
                .map_err(|error| io_error("Could not inspect archive file contents", error))?;
            if count == 0 {
                break;
            }
            total = total
                .checked_add(count as u64)
                .ok_or_else(|| invalid("Archive file size overflowed."))?;
            if total > expected_size {
                return Err(invalid(format!(
                    "Archive file {archive_name} exceeds its declared size."
                )));
            }
            hasher.update(&buffer[..count]);
        }
        if total != expected_size {
            return Err(invalid(format!(
                "Archive file {archive_name} does not match its declared size."
            )));
        }
        if mapped.is_empty() {
            return Err(invalid(format!(
                "Archive file {archive_name} is not selected by its installation instructions."
            )));
        }
        let digest = format!("{:x}", hasher.finalize());
        let mode = entry.header().mode().ok().map(|value| value & 0o755);
        for output in mapped {
            files.push(ManifestFile {
                path: output.to_string_lossy().replace('\\', "/"),
                archive_path: Some(archive_name.clone()),
                file_type: "file".to_owned(),
                size_bytes: expected_size,
                sha256: digest.clone(),
                mode,
            });
        }
    }

    let manifest = ArtifactFileManifest {
        schema_version: SCHEMA_VERSION,
        artifact_id: artifact.id.clone(),
        files,
    };
    validate_file_manifest(&manifest, artifact)?;
    Ok(manifest)
}

fn load_install_plan(
    server: &str,
    metadata: &GameMetadata,
    artifact: &Artifact,
    data_dir: &Path,
) -> Result<InstallPlan> {
    let game_id = &metadata.game_id;
    if artifact.archive.format != "tar.gz" {
        return Err(invalid(format!(
            "Artifact {} uses an unsupported archive format.",
            artifact.id
        )));
    }
    let manifest_path = format!("{game_id}/{}", artifact.install.write_manifest);
    let manifest_cache = remote_root(data_dir)
        .join("manifests")
        .join(game_id)
        .join(format!("{}.json", artifact.id));
    let manifest_etag = manifest_cache.with_extension("etag");
    let archive_path = downloads_dir(data_dir, game_id).join(&artifact.file);
    let (size_bytes, sha256) = hash_file(&archive_path)?;
    if size_bytes != artifact.archive.size_bytes
        || !sha256.eq_ignore_ascii_case(&artifact.archive.sha256)
    {
        return Err(invalid(format!(
            "Artifact {} changed after download verification.",
            artifact.id
        )));
    }
    let manifest_bytes = read_server_document_optional(
        server,
        &manifest_path,
        &manifest_cache,
        &manifest_etag,
        MAX_METADATA_BYTES,
    )?;
    let (manifest, manifest_known) = match manifest_bytes {
        Some(bytes) => {
            let manifest: ArtifactFileManifest =
                serde_json::from_slice(&bytes).map_err(|error| {
                    invalid(format!(
                        "Artifact {} has an invalid file manifest: {error}",
                        artifact.id
                    ))
                })?;
            validate_file_manifest(&manifest, artifact)?;
            (manifest, true)
        }
        None => (
            manifest_from_verified_archive(&archive_path, artifact)?,
            false,
        ),
    };
    Ok(InstallPlan {
        manifest,
        manifest_known,
        archive_path,
        size_bytes,
        sha256,
    })
}

fn install_artifact(
    server: &str,
    metadata: &GameMetadata,
    artifact: &Artifact,
    install_root: &Path,
    data_dir: &Path,
    state: &mut PersistedRemoteState,
) -> Result<()> {
    let game_id = &metadata.game_id;
    if artifact_state_mut(state, game_id, &artifact.id).install == InstallState::Installed {
        return Ok(());
    }
    artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Ready;
    save_state(data_dir, state)?;

    let plan = match load_install_plan(server, metadata, artifact, data_dir) {
        Ok(plan) => plan,
        Err(error) => {
            artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Failed;
            let _ = save_state(data_dir, state);
            return Err(error);
        }
    };
    artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Installing;
    artifact_state_mut(state, game_id, &artifact.id).download = DownloadState::Verified;
    save_state(data_dir, state)?;

    let staged = match extract_archive(
        &plan.archive_path,
        &plan.manifest,
        artifact,
        install_root,
        data_dir,
    ) {
        Ok(staged) => staged,
        Err(error) => {
            artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Failed;
            let _ = save_state(data_dir, state);
            return Err(error);
        }
    };
    finalize_install_artifact(
        &plan,
        &staged,
        metadata,
        artifact,
        install_root,
        data_dir,
        state,
    )
}

fn finalize_install_artifact(
    plan: &InstallPlan,
    staged: &Path,
    metadata: &GameMetadata,
    artifact: &Artifact,
    install_root: &Path,
    data_dir: &Path,
    state: &mut PersistedRemoteState,
) -> Result<()> {
    let game_id = &metadata.game_id;
    match commit_staged_files(
        staged,
        &plan.manifest,
        artifact,
        game_id,
        data_dir,
        install_root,
    ) {
        Ok((receipt, journal_path)) => {
            let receipt_path =
                receipts_dir(data_dir, game_id).join(format!("{}.json", artifact.id));
            let receipt_bytes =
                serde_json::to_vec_pretty(&receipt).map_err(|error| invalid(error.to_string()))?;
            if let Err(error) = atomic_write(&receipt_path, &receipt_bytes) {
                if recover_install_journals(data_dir, state).is_ok() {
                    let _ = fs::remove_dir_all(staged);
                }
                artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Failed;
                let _ = save_state(data_dir, state);
                return Err(error);
            }

            let mut journal: InstallJournal = read_json(&journal_path, MAX_METADATA_BYTES)?;
            journal.committed = true;
            let journal_bytes =
                serde_json::to_vec_pretty(&journal).map_err(|error| invalid(error.to_string()))?;
            if let Err(error) = atomic_write(&journal_path, &journal_bytes) {
                if recover_install_journals(data_dir, state).is_ok() {
                    let _ = fs::remove_file(&receipt_path);
                    let _ = fs::remove_dir_all(staged);
                }
                artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Failed;
                let _ = save_state(data_dir, state);
                return Err(error);
            }

            let record = artifact_state_mut(state, game_id, &artifact.id);
            record.download = DownloadState::Verified;
            record.install = InstallState::Installed;
            record.verified_size_bytes = Some(plan.size_bytes);
            record.verified_sha256 = Some(plan.sha256.clone());
            // Startup recovery observes the committed journal and receipt, then
            // repairs the durable state without rolling back installed files.
            save_state(data_dir, state)?;
            fs::remove_file(&journal_path)
                .map_err(|error| io_error("Could not finalize installation journal", error))?;
            if receipt.retained_backup_dir.is_none() {
                let _ = fs::remove_dir_all(staged);
            }
            Ok(())
        }
        Err(error) => {
            let rollback_error = recover_install_journals(data_dir, state).err();
            if rollback_error.is_none() {
                let _ = fs::remove_dir_all(staged);
            }
            artifact_state_mut(state, game_id, &artifact.id).install = InstallState::Failed;
            let _ = save_state(data_dir, state);
            if let Some(rollback_error) = rollback_error {
                Err(io_error(
                    "Installation failed and rollback also failed",
                    format!("{error}; {rollback_error}"),
                ))
            } else {
                Err(error)
            }
        }
    }
}

fn select_parallel_install_batch(plans: &[InstallPlan], maximum: usize) -> Vec<usize> {
    let mut selected = Vec::new();
    let mut output_paths: Vec<String> = Vec::new();
    for (index, plan) in plans.iter().enumerate() {
        if selected.len() >= maximum {
            break;
        }
        if !plan.manifest_known {
            if selected.is_empty() {
                selected.push(index);
            }
            break;
        }
        let candidate_paths = plan
            .manifest
            .files
            .iter()
            .filter_map(|file| {
                safe_relative(&file.path).ok().map(|path| {
                    path.to_string_lossy()
                        .replace('\\', "/")
                        .to_ascii_lowercase()
                })
            })
            .collect::<Vec<_>>();
        if candidate_paths.len() != plan.manifest.files.len() {
            continue;
        }
        let conflicts = candidate_paths.iter().any(|candidate| {
            output_paths
                .iter()
                .any(|existing| paths_conflict(candidate, existing))
        });
        if conflicts {
            continue;
        }
        selected.push(index);
        output_paths.extend(candidate_paths);
    }
    selected
}

fn extract_install_batch(
    plans: &[(Artifact, InstallPlan)],
    install_root: &Path,
    data_dir: &Path,
) -> Vec<(String, InstallPlan, std::result::Result<PathBuf, String>)> {
    let (sender, receiver) = mpsc::channel();
    std::thread::scope(|scope| {
        for (artifact, plan) in plans.iter().cloned() {
            let sender = sender.clone();
            let install_root = install_root.to_path_buf();
            let data_dir = data_dir.to_path_buf();
            scope.spawn(move || {
                let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                    extract_archive(
                        &plan.archive_path,
                        &plan.manifest,
                        &artifact,
                        &install_root,
                        &data_dir,
                    )
                }))
                .map_err(|_| "Archive extraction worker panicked.".to_owned())
                .and_then(|result| result.map_err(|error| error.to_string()));
                let _ = sender.send((artifact.id, plan, result));
            });
        }
        drop(sender);
        receiver.into_iter().collect()
    })
}

fn normalize_output_path(value: &str) -> String {
    value
        .split('/')
        .filter(|segment| !segment.is_empty() && *segment != ".")
        .collect::<Vec<_>>()
        .join("/")
        .to_lowercase()
}

fn paths_conflict(left: &str, right: &str) -> bool {
    let left = normalize_output_path(left);
    let right = normalize_output_path(right);
    left == right
        || left.starts_with(&format!("{right}/"))
        || right.starts_with(&format!("{left}/"))
}

fn validate_file_manifest(manifest: &ArtifactFileManifest, artifact: &Artifact) -> Result<()> {
    if manifest.schema_version != SCHEMA_VERSION
        || manifest.artifact_id != artifact.id
        || manifest.files.is_empty()
    {
        return Err(invalid(format!(
            "Artifact {} has an invalid file manifest identity.",
            artifact.id
        )));
    }
    let mut output_paths = HashSet::new();
    let mut archive_paths = Vec::new();
    let mut archive_members = HashMap::<String, (u64, String, Option<u32>)>::new();
    for file in &manifest.files {
        let output = safe_relative(&file.path)?;
        let output_key = output
            .to_string_lossy()
            .replace('\\', "/")
            .to_ascii_lowercase();
        if file.file_type != "file" || !valid_sha256(&file.sha256) {
            return Err(invalid(format!(
                "Artifact {} has an unsafe output file.",
                artifact.id
            )));
        }
        if output_paths
            .iter()
            .any(|existing: &String| paths_conflict(&output_key, existing))
        {
            return Err(invalid(format!(
                "Artifact {} has conflicting output paths near {}.",
                artifact.id, file.path
            )));
        }
        output_paths.insert(output_key);
        let archive_path = file.archive_path.as_deref().unwrap_or(&file.path);
        let archive_path_buf = safe_relative(archive_path)?;
        let archive_key = archive_path_buf
            .to_string_lossy()
            .replace('\\', "/")
            .to_ascii_lowercase();
        if let Some((size, sha256, mode)) = archive_members.get(&archive_key) {
            // A multi-step patch may intentionally copy one source member to several
            // destinations. All copies must describe the exact same source bytes.
            if *size != file.size_bytes
                || !sha256.eq_ignore_ascii_case(&file.sha256)
                || *mode != file.mode
            {
                return Err(invalid(format!(
                    "Artifact {} gives archive member {} inconsistent metadata.",
                    artifact.id, archive_path
                )));
            }
        } else {
            if archive_paths
                .iter()
                .any(|existing: &String| paths_conflict(&archive_key, existing))
            {
                return Err(invalid(format!(
                    "Artifact {} has conflicting archive member paths near {}.",
                    artifact.id, archive_path
                )));
            }
            archive_paths.push(archive_key.clone());
            archive_members.insert(
                archive_key,
                (file.size_bytes, file.sha256.clone(), file.mode),
            );
        }
        let mapped = installation_output_paths(&archive_path_buf, &artifact.install)?;
        if !mapped.iter().any(|candidate| candidate == &output) {
            return Err(invalid(format!(
                "Artifact {} maps archive member {} to an unexpected installation path {}.",
                artifact.id, archive_path, file.path
            )));
        }
    }
    Ok(())
}

fn installation_output_paths(
    archive_path: &Path,
    install: &InstallDefinition,
) -> Result<Vec<PathBuf>> {
    let archive_path = safe_relative(&archive_path.to_string_lossy())?;
    match install.method.as_str() {
        "extract" => {
            let destination = install
                .destination
                .as_ref()
                .ok_or_else(|| invalid("Extract installation is missing its destination."))?;
            if destination.root != "game" {
                return Err(invalid("Only the game installation root is supported."));
            }
            let base = clean_destination(&destination.path)?;
            let output = if base.as_os_str().is_empty() {
                archive_path.to_path_buf()
            } else {
                base.join(archive_path)
            };
            safe_relative(&output.to_string_lossy())?;
            Ok(vec![output])
        }
        "steps" => {
            let mut outputs = Vec::new();
            for step in &install.steps {
                if step.method != "extract" || step.destination.root != "game" {
                    return Err(invalid(
                        "Installation steps must extract into the game root.",
                    ));
                }
                let source = clean_destination(&step.source)?;
                let relative = if source.as_os_str().is_empty() {
                    archive_path.to_path_buf()
                } else {
                    match archive_path.strip_prefix(&source) {
                        Ok(path) => path.to_path_buf(),
                        Err(_) => continue,
                    }
                };
                if relative.as_os_str().is_empty() {
                    return Err(invalid(
                        "An installation step cannot map a directory as a file.",
                    ));
                }
                let destination = clean_destination(&step.destination.path)?;
                let output = if destination.as_os_str().is_empty() {
                    relative
                } else {
                    destination.join(relative)
                };
                safe_relative(&output.to_string_lossy())?;
                outputs.push(output);
            }
            Ok(outputs)
        }
        method => Err(invalid(format!(
            "Unsupported installation method {method}."
        ))),
    }
}

fn extract_archive(
    archive_path: &Path,
    manifest: &ArtifactFileManifest,
    _artifact: &Artifact,
    install_root: &Path,
    data_dir: &Path,
) -> Result<PathBuf> {
    let stage_root = remote_root(data_dir).join("staging").join(format!(
        "{}-{}-{}",
        manifest.artifact_id,
        std::process::id(),
        unique_stamp()
    ));
    fs::create_dir_all(&stage_root)
        .map_err(|error| io_error("Could not create installation staging directory", error))?;
    let mut cleanup = StagingCleanup {
        path: stage_root.clone(),
        keep: false,
    };
    let stage_files = stage_root.join("files");
    fs::create_dir_all(&stage_files)
        .map_err(|error| io_error("Could not create staged file directory", error))?;
    let mut expected = HashMap::<String, Vec<&ManifestFile>>::new();
    for file in &manifest.files {
        expected
            .entry(
                file.archive_path
                    .as_deref()
                    .unwrap_or(&file.path)
                    .to_owned(),
            )
            .or_default()
            .push(file);
    }
    let file = File::open(archive_path)
        .map_err(|error| io_error("Could not open verified game archive", error))?;
    let decoder = GzDecoder::new(file);
    let mut archive = Archive::new(decoder);
    let entries = archive
        .entries()
        .map_err(|error| io_error("Could not read game archive", error))?;
    let mut seen = HashSet::new();
    let mut expanded = 0u64;
    let mut entry_count = 0usize;
    for entry in entries {
        let mut entry = entry.map_err(|error| io_error("Could not read archive entry", error))?;
        entry_count += 1;
        if entry_count > MAX_ARCHIVE_ENTRIES {
            return Err(invalid("Archive exceeds the file-count safety limit."));
        }
        let entry_type = entry.header().entry_type();
        let raw_path = entry
            .path()
            .map_err(|error| invalid(format!("Archive contains an invalid path: {error}")))?;
        let raw_path = raw_path
            .to_str()
            .ok_or_else(|| invalid("Archive contains a non-UTF-8 path."))?;
        let path = archive_entry_path(raw_path)?;
        if entry_type.is_dir() {
            continue;
        }
        if !entry_type.is_file() {
            return Err(invalid(format!(
                "Archive entry {path} uses an unsupported type (links and special files are rejected)."
            )));
        }
        let file_infos = expected
            .get(&path)
            .ok_or_else(|| invalid(format!("Archive contains unmanifested file {path}.")))?;
        if !seen.insert(path.clone()) {
            return Err(invalid(format!("Archive contains duplicate file {path}.")));
        }
        let expected_size = file_infos[0].size_bytes;
        if file_infos
            .iter()
            .any(|info| info.size_bytes != expected_size)
        {
            return Err(invalid(format!(
                "Manifest copies of archive member {path} disagree about its size."
            )));
        }
        if entry.size() != expected_size {
            return Err(invalid(format!(
                "Archive file {path} does not match its declared size."
            )));
        }
        let output_count = u64::try_from(file_infos.len())
            .map_err(|_| invalid("Archive file has too many installation destinations."))?;
        let staged_size = entry
            .size()
            .checked_mul(output_count)
            .ok_or_else(|| invalid("Staged output size overflowed."))?;
        expanded = expanded
            .checked_add(staged_size)
            .ok_or_else(|| invalid("Archive expanded size overflowed."))?;
        if expanded > MAX_EXPANDED_BYTES {
            return Err(invalid(
                "Archive exceeds the expanded-size or file-count safety limit after destination mapping.",
            ));
        }

        // One archive entry can fan out to multiple explicitly declared install
        // destinations. Stream once, hash once, and write identical staged copies.
        let mut outputs = Vec::with_capacity(file_infos.len());
        for file_info in file_infos {
            let output_path = stage_files.join(safe_relative(&file_info.path)?);
            if let Some(parent) = output_path.parent() {
                fs::create_dir_all(parent)
                    .map_err(|error| io_error("Could not create staged game directory", error))?;
            }
            let output = OpenOptions::new()
                .create_new(true)
                .write(true)
                .open(&output_path)
                .map_err(|error| io_error("Could not create staged game file", error))?;
            outputs.push((output_path, output, file_info));
        }

        let mut hasher = Sha256::new();
        let mut total = 0u64;
        let mut buffer = [0u8; 64 * 1024];
        loop {
            let count = entry
                .read(&mut buffer)
                .map_err(|error| io_error("Could not extract archive file", error))?;
            if count == 0 {
                break;
            }
            total = total
                .checked_add(count as u64)
                .ok_or_else(|| invalid("Extracted archive file size overflowed."))?;
            hasher.update(&buffer[..count]);
            for (_, output, _) in &mut outputs {
                output
                    .write_all(&buffer[..count])
                    .map_err(|error| io_error("Could not write staged game file", error))?;
            }
        }
        for (_, output, _) in &mut outputs {
            output
                .sync_all()
                .map_err(|error| io_error("Could not sync staged game file", error))?;
        }
        drop(outputs);

        let digest = format!("{:x}", hasher.finalize());
        if total != expected_size
            || file_infos
                .iter()
                .any(|info| !digest.eq_ignore_ascii_case(&info.sha256))
        {
            return Err(invalid(format!(
                "Extracted file {path} failed size or SHA-256 verification."
            )));
        }
        for file_info in file_infos {
            if let Some(mode) = file_info.mode {
                #[cfg(unix)]
                {
                    use std::os::unix::fs::PermissionsExt;
                    let output_path = stage_files.join(safe_relative(&file_info.path)?);
                    fs::set_permissions(&output_path, fs::Permissions::from_mode(mode & 0o755))
                        .map_err(|error| io_error("Could not set game file permissions", error))?;
                }
                #[cfg(not(unix))]
                let _ = mode;
            }
        }
    }
    if seen.len() != expected.len() {
        return Err(invalid(
            "Archive does not contain every file declared by its write manifest.",
        ));
    }
    let _ = install_root;
    cleanup.keep = true;
    Ok(stage_root)
}

fn archive_entry_path(value: &str) -> Result<String> {
    let value = value.trim_start_matches("./");
    let path = safe_relative(value)?;
    Ok(path.to_string_lossy().replace('\\', "/"))
}

fn commit_staged_files(
    stage_root: &Path,
    manifest: &ArtifactFileManifest,
    artifact: &Artifact,
    game_id: &str,
    data_dir: &Path,
    install_root: &Path,
) -> Result<(InstallReceipt, PathBuf)> {
    let install_root = install_root
        .canonicalize()
        .map_err(|error| io_error("Could not resolve game installation root", error))?;
    for file in &manifest.files {
        safe_relative(&file.path)?;
        ensure_no_symlink_ancestors(&install_root, &file.path)?;
        let target = install_root.join(safe_relative(&file.path)?);
        if let Ok(metadata) = fs::symlink_metadata(&target) {
            if metadata.file_type().is_symlink() || !metadata.is_file() {
                return Err(invalid(format!(
                    "Installation target {} is not a regular file.",
                    file.path
                )));
            }
            if !artifact.install.overwrite {
                return Err(invalid(format!(
                    "Installation would overwrite {}, but overwrite is disabled.",
                    file.path
                )));
            }
        }
    }
    let backup_root = stage_root.join("backup");
    let journal = InstallJournal {
        game_id: game_id.to_owned(),
        artifact_id: artifact.id.clone(),
        install_root: install_root.to_string_lossy().into_owned(),
        staging_root: stage_root.to_string_lossy().into_owned(),
        committed: false,
        files: manifest
            .files
            .iter()
            .map(|file| {
                let target = install_root.join(safe_relative(&file.path).unwrap_or_default());
                let backup = backup_root.join(safe_relative(&file.path).unwrap_or_default());
                JournalFile {
                    path: file.path.clone(),
                    had_existing: fs::symlink_metadata(&target).is_ok(),
                    backup: backup.to_string_lossy().into_owned(),
                }
            })
            .collect(),
    };
    let journal_path = transactions_dir(data_dir).join(format!("{game_id}-{}.json", artifact.id));
    atomic_write(
        &journal_path,
        &serde_json::to_vec_pretty(&journal).map_err(|error| invalid(error.to_string()))?,
    )?;
    let staged_files = stage_root.join("files");
    let mut receipt_files = Vec::new();
    for file in &manifest.files {
        let relative = safe_relative(&file.path)?;
        let target = install_root.join(&relative);
        let staged = staged_files.join(&relative);
        if let Some(parent) = target.parent() {
            fs::create_dir_all(parent)
                .map_err(|error| io_error("Could not create game installation directory", error))?;
        }
        if fs::symlink_metadata(&target).is_ok() {
            let backup = backup_root.join(&relative);
            if let Some(parent) = backup.parent() {
                fs::create_dir_all(parent)
                    .map_err(|error| io_error("Could not create rollback directory", error))?;
            }
            copy_file_atomic(&target, &backup)?;
            fs::remove_file(&target).map_err(|error| {
                io_error(
                    "Could not move existing game file into rollback storage",
                    error,
                )
            })?;
        }
        copy_file_atomic(&staged, &target)?;
        receipt_files.push(ReceiptFile {
            path: file.path.clone(),
            size_bytes: file.size_bytes,
            sha256: file.sha256.clone(),
        });
    }
    let backups_exist = backup_root.exists()
        && fs::read_dir(&backup_root)
            .map(|mut entries| entries.next().is_some())
            .unwrap_or(false);
    let retained_backup_dir = if backups_exist {
        Some(backup_root.to_string_lossy().into_owned())
    } else {
        None
    };
    Ok((
        InstallReceipt {
            schema_version: SCHEMA_VERSION,
            game_id: game_id.to_owned(),
            artifact_id: artifact.id.clone(),
            installed_at: std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .unwrap_or_default()
                .as_secs(),
            files: receipt_files,
            retained_backup_dir,
        },
        journal_path,
    ))
}

fn ensure_no_symlink_ancestors(root: &Path, relative: &str) -> Result<()> {
    let safe = safe_relative(relative)?;
    let mut current = root.to_path_buf();
    let components = safe.components().collect::<Vec<_>>();
    for component in components.iter().take(components.len().saturating_sub(1)) {
        current.push(component);
        if let Ok(metadata) = fs::symlink_metadata(&current) {
            if metadata.file_type().is_symlink() || !metadata.is_dir() {
                return Err(invalid(format!(
                    "Installation path {} traverses a symlink or non-directory.",
                    relative
                )));
            }
        }
    }
    Ok(())
}

fn canonical_regular_directory(path: &Path, label: &str) -> Result<PathBuf> {
    let metadata = fs::symlink_metadata(path)
        .map_err(|error| io_error(&format!("Could not inspect {label}"), error))?;
    if metadata.file_type().is_symlink() || !metadata.is_dir() {
        return Err(invalid(format!("{label} must be a regular directory.")));
    }
    path.canonicalize()
        .map_err(|error| io_error(&format!("Could not resolve {label}"), error))
}

fn require_regular_file(path: &Path, label: &str) -> Result<bool> {
    match fs::symlink_metadata(path) {
        Ok(metadata) => {
            if metadata.file_type().is_symlink() || !metadata.is_file() {
                return Err(invalid(format!("{label} must be a regular file.")));
            }
            Ok(true)
        }
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => Ok(false),
        Err(error) => Err(io_error(&format!("Could not inspect {label}"), error)),
    }
}

fn require_regular_directory_if_present(path: &Path, label: &str) -> Result<bool> {
    match fs::symlink_metadata(path) {
        Ok(metadata) => {
            if metadata.file_type().is_symlink() || !metadata.is_dir() {
                return Err(invalid(format!("{label} must be a regular directory.")));
            }
            Ok(true)
        }
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => Ok(false),
        Err(error) => Err(io_error(&format!("Could not inspect {label}"), error)),
    }
}

fn safe_artifact_id(value: &str) -> bool {
    !value.is_empty()
        && value.len() <= 64
        && value
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || matches!(byte, b'.' | b'_' | b'-'))
        && value.as_bytes()[0].is_ascii_alphanumeric()
}

fn recover_install_journals(data_dir: &Path, state: &mut PersistedRemoteState) -> Result<()> {
    let directory = transactions_dir(data_dir);
    if !require_regular_directory_if_present(&directory, "installation transaction directory")? {
        return Ok(());
    }
    let remote =
        canonical_regular_directory(&remote_root(data_dir), "remote library state directory")?;
    let directory = canonical_regular_directory(&directory, "installation transaction directory")?;
    if !directory.starts_with(&remote) || directory == remote {
        return Err(invalid(
            "Installation transaction directory is outside the remote state directory.",
        ));
    }
    let staging_base =
        canonical_regular_directory(&remote.join("staging"), "installation staging directory")?;

    for entry in fs::read_dir(&directory)
        .map_err(|error| io_error("Could not inspect interrupted installation journals", error))?
    {
        let entry =
            entry.map_err(|error| io_error("Could not read installation journal entry", error))?;
        let path = entry.path();
        if path.extension().and_then(|value| value.to_str()) != Some("json") {
            continue;
        }
        let entry_type = entry
            .file_type()
            .map_err(|error| io_error("Could not inspect installation journal file type", error))?;
        if entry_type.is_symlink() || !entry_type.is_file() {
            return Err(invalid("Installation journals must be regular files."));
        }
        let journal: InstallJournal = read_json(&path, MAX_METADATA_BYTES)?;
        if !safe_game_id(&journal.game_id) || !safe_artifact_id(&journal.artifact_id) {
            return Err(invalid(
                "Installation journal contains an invalid game or artifact ID.",
            ));
        }

        let saved_root = state
            .games
            .get(&journal.game_id)
            .and_then(|game| game.install_root.as_deref())
            .ok_or_else(|| invalid("Installation journal has no previously selected game root."))?;
        let install_root_input = PathBuf::from(&journal.install_root);
        let install_root = canonical_regular_directory(&install_root_input, "journal game root")?;
        let saved_root = canonical_regular_directory(Path::new(saved_root), "saved game root")?;
        if install_root != saved_root || install_root_input != install_root {
            return Err(invalid(
                "Installation journal game root does not match the previously selected game directory.",
            ));
        }

        let staging_root_input = PathBuf::from(&journal.staging_root);
        let staging_root =
            canonical_regular_directory(&staging_root_input, "journal staging root")?;
        if !staging_root.starts_with(&staging_base) || staging_root == staging_base {
            return Err(invalid(
                "Installation journal staging root is outside its transaction staging area.",
            ));
        }
        let backup_root_input = staging_root_input.join("backup");
        let backup_root = staging_root.join("backup");
        let _ =
            require_regular_directory_if_present(&backup_root, "installation rollback directory")?;

        let receipt_relative = format!("receipts/{}/{}.json", journal.game_id, journal.artifact_id);
        ensure_no_symlink_ancestors(&remote, &receipt_relative)?;
        let receipt_path = remote.join(&receipt_relative);
        let receipt_exists = require_regular_file(&receipt_path, "installation receipt")?;

        let mut file_paths = Vec::<String>::new();
        for file in &journal.files {
            let relative = safe_relative(&file.path)?;
            let normalized = relative.to_string_lossy().replace('\\', "/");
            if file_paths
                .iter()
                .any(|existing| paths_conflict(&normalized, existing))
            {
                return Err(invalid(format!(
                    "Installation journal contains conflicting output paths near {}.",
                    file.path
                )));
            }
            file_paths.push(normalized);
            let expected_backup = backup_root_input.join(&relative);
            if Path::new(&file.backup) != expected_backup.as_path() {
                return Err(invalid(format!(
                    "Installation journal backup for {} is outside its transaction directory.",
                    file.path
                )));
            }
            let backup_relative = PathBuf::from("backup").join(&relative);
            let backup_relative = backup_relative.to_string_lossy().replace('\\', "/");
            ensure_no_symlink_ancestors(&staging_root, &backup_relative)?;
            let backup = backup_root.join(&relative);
            let backup_exists = require_regular_file(&backup, "installation rollback backup")?;
            if backup_exists && !file.had_existing {
                return Err(invalid(format!(
                    "Installation journal has an unexpected backup for new file {}.",
                    file.path
                )));
            }
            ensure_no_symlink_ancestors(&install_root, &file.path)?;
            let target = install_root.join(&relative);
            let _ = require_regular_file(&target, "installation rollback target")?;
            if file.had_existing && !backup_exists && !target.exists() {
                return Err(invalid(format!(
                    "Installation journal cannot recover original file {} because both target and backup are missing.",
                    file.path
                )));
            }
        }

        let record = state
            .games
            .get_mut(&journal.game_id)
            .and_then(|game| game.artifacts.get_mut(&journal.artifact_id))
            .ok_or_else(|| {
                invalid("Installation journal has no matching persisted artifact state.")
            })?;

        if journal.committed && receipt_exists {
            let receipt: InstallReceipt = read_json(&receipt_path, MAX_METADATA_BYTES)?;
            if receipt.schema_version != SCHEMA_VERSION
                || receipt.game_id != journal.game_id
                || receipt.artifact_id != journal.artifact_id
                || receipt.files.len() != journal.files.len()
            {
                return Err(invalid(
                    "Committed installation receipt does not match its journal.",
                ));
            }
            for (receipt_file, journal_file) in receipt.files.iter().zip(&journal.files) {
                if receipt_file.path != journal_file.path {
                    return Err(invalid(
                        "Committed installation receipt file list does not match its journal.",
                    ));
                }
                let target = install_root.join(safe_relative(&journal_file.path)?);
                let (size, hash) = hash_file(&target)?;
                if size != receipt_file.size_bytes
                    || !hash.eq_ignore_ascii_case(&receipt_file.sha256)
                {
                    return Err(invalid(format!(
                        "Committed installation file {} no longer matches its receipt.",
                        journal_file.path
                    )));
                }
            }
            if let Some(retained_backup) = receipt.retained_backup_dir.as_deref() {
                if retained_backup != backup_root_input.to_string_lossy() {
                    return Err(invalid("Installation receipt retained backup path is outside its staging directory."));
                }
                let _ = canonical_regular_directory(
                    &backup_root,
                    "retained installation backup directory",
                )?;
            }
            record.download = DownloadState::Verified;
            record.install = InstallState::Installed;
            if receipt.retained_backup_dir.is_none() {
                fs::remove_dir_all(&staging_root).map_err(|error| {
                    io_error(
                        "Could not remove completed installation staging directory",
                        error,
                    )
                })?;
            }
            fs::remove_file(&path).map_err(|error| {
                io_error("Could not remove completed installation journal", error)
            })?;
            continue;
        }

        // Prepared but uncommitted journals are rolled back in reverse file order.
        for file in journal.files.iter().rev() {
            let relative = safe_relative(&file.path)?;
            let target = install_root.join(&relative);
            let backup = backup_root.join(&relative);
            let backup_exists = require_regular_file(&backup, "installation rollback backup")?;
            let target_exists = require_regular_file(&target, "installation rollback target")?;
            if backup_exists {
                if target_exists {
                    fs::remove_file(&target).map_err(|error| {
                        io_error("Could not roll back incomplete installation", error)
                    })?;
                }
                if let Some(parent) = target.parent() {
                    fs::create_dir_all(parent).map_err(|error| {
                        io_error("Could not restore previous game directory", error)
                    })?;
                }
                copy_file_atomic(&backup, &target)?;
                fs::remove_file(&backup)
                    .map_err(|error| io_error("Could not remove restored backup file", error))?;
            } else if !file.had_existing && target_exists {
                fs::remove_file(&target).map_err(|error| {
                    io_error("Could not remove incomplete installed file", error)
                })?;
            }
        }
        record.install = InstallState::Failed;
        if receipt_exists {
            fs::remove_file(&receipt_path).map_err(|error| {
                io_error("Could not remove incomplete installation receipt", error)
            })?;
        }
        fs::remove_dir_all(&staging_root).map_err(|error| {
            io_error(
                "Could not remove rolled-back installation staging directory",
                error,
            )
        })?;
        fs::remove_file(&path).map_err(|error| {
            io_error("Could not remove rolled-back installation journal", error)
        })?;
    }
    Ok(())
}

fn unique_stamp() -> u128 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap_or_default()
        .as_nanos()
}

#[cfg(test)]
#[path = "remote_library_tests.rs"]
mod tests;
