//! Credential-free public game metadata providers and per-user disk cache.
//!
//! Network work is explicitly called by the native launcher's background service worker.
//! Cache reads are local-only and never require a provider to be reachable.

use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::BTreeSet;
use std::fs::{self, OpenOptions};
use std::io::{self, Read, Write};
use std::path::{Path, PathBuf};
use std::time::{Duration, SystemTime, UNIX_EPOCH};

const USER_AGENT: &str = "SAPIE-Launcher/0.5 (https://github.com/2kfi/SAPIE; public game metadata)";
const STEAM_ENDPOINT: &str = "https://store.steampowered.com/api/appdetails";
const WIKIDATA_ENDPOINT: &str = "https://query-next.wikidata.org/sparql";
const MAX_METADATA_RESPONSE_BYTES: u64 = 8 * 1024 * 1024;
const MAX_ARTWORK_BYTES: u64 = 20 * 1024 * 1024;
const MAX_ARTWORK_DOWNLOADS: usize = 12;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum ArtworkKind {
    #[default]
    Cover,
    Hero,
    Logo,
    Header,
    Screenshot,
}

impl ArtworkKind {
    fn folder(self) -> &'static str {
        match self {
            Self::Cover => "covers",
            Self::Hero => "heroes",
            Self::Logo => "logos",
            Self::Header => "headers",
            Self::Screenshot => "screenshots",
        }
    }
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
pub struct ArtworkAsset {
    pub kind: ArtworkKind,
    pub source_url: String,
    #[serde(default)]
    pub cached_path: Option<String>,
    #[serde(default)]
    pub attribution: Option<String>,
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
pub struct VideoMetadata {
    pub name: Option<String>,
    pub thumbnail_url: Option<String>,
    pub webm_url: Option<String>,
    pub mp4_url: Option<String>,
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
pub struct SystemRequirements {
    pub windows: Option<String>,
    pub macos: Option<String>,
    pub linux: Option<String>,
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct MetadataSource {
    pub provider_id: String,
    pub source_url: String,
    pub attribution: String,
    pub license: Option<String>,
    pub last_successful_fetch: Option<u64>,
    pub last_validation: Option<u64>,
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct GameRating {
    pub score: u8,
    pub out_of: u8,
    pub source_label: String,
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct GameMetadata {
    pub app_id: u32,
    pub title: Option<String>,
    pub short_description: Option<String>,
    pub description: Option<String>,
    pub developers: Vec<String>,
    pub publishers: Vec<String>,
    pub release_date: Option<String>,
    pub rating: Option<GameRating>,
    pub genres: Vec<String>,
    pub categories: Vec<String>,
    pub platforms: Vec<String>,
    pub game_modes: Vec<String>,
    pub age_rating: Option<String>,
    pub official_website: Option<String>,
    pub system_requirements: Option<SystemRequirements>,
    pub screenshots: Vec<String>,
    pub videos: Vec<VideoMetadata>,
    pub artwork: Vec<ArtworkAsset>,
    pub sources: Vec<MetadataSource>,
}

impl GameMetadata {
    fn has_display_content(&self) -> bool {
        self.title.is_some()
            || self.short_description.is_some()
            || self.description.is_some()
            || self.release_date.is_some()
            || self.rating.is_some()
            || self.age_rating.is_some()
            || self.official_website.is_some()
            || self.system_requirements.is_some()
            || !self.developers.is_empty()
            || !self.publishers.is_empty()
            || !self.artwork.is_empty()
            || !self.genres.is_empty()
            || !self.categories.is_empty()
            || !self.platforms.is_empty()
            || !self.game_modes.is_empty()
            || !self.screenshots.is_empty()
            || !self.videos.is_empty()
    }

    fn overlay(&mut self, other: GameMetadata) {
        fill(&mut self.title, other.title);
        fill(&mut self.short_description, other.short_description);
        fill(&mut self.description, other.description);
        fill(&mut self.release_date, other.release_date);
        if self.rating.is_none() {
            self.rating = other.rating;
        }
        fill(&mut self.age_rating, other.age_rating);
        fill(&mut self.official_website, other.official_website);
        if self.system_requirements.is_none() {
            self.system_requirements = other.system_requirements;
        }
        append_unique(&mut self.developers, other.developers);
        append_unique(&mut self.publishers, other.publishers);
        append_unique(&mut self.genres, other.genres);
        append_unique(&mut self.categories, other.categories);
        append_unique(&mut self.platforms, other.platforms);
        append_unique(&mut self.game_modes, other.game_modes);
        append_unique(&mut self.screenshots, other.screenshots);
        for asset in other.artwork {
            if !self
                .artwork
                .iter()
                .any(|current| current.kind == asset.kind && current.source_url == asset.source_url)
            {
                self.artwork.push(asset);
            }
        }
        for video in other.videos {
            if !self.videos.iter().any(|current| {
                current.name == video.name
                    && current.mp4_url == video.mp4_url
                    && current.webm_url == video.webm_url
            }) {
                self.videos.push(video);
            }
        }
        self.sources.extend(other.sources);
    }
}

fn fill(target: &mut Option<String>, source: Option<String>) {
    if target
        .as_ref()
        .map_or(true, |value| value.trim().is_empty())
    {
        *target = source;
    }
}

fn append_unique(target: &mut Vec<String>, values: Vec<String>) {
    for value in values {
        if !value.trim().is_empty() && !target.iter().any(|item| item == &value) {
            target.push(value);
        }
    }
}

#[derive(Clone, Debug, Default, Serialize, Deserialize)]
#[serde(default)]
struct CacheEntry {
    app_id: u32,
    metadata: GameMetadata,
    source: MetadataSource,
    etag: Option<String>,
    last_modified: Option<String>,
    last_successful_fetch: Option<u64>,
    last_validation: Option<u64>,
    retry_after: Option<u64>,
    failures: u32,
    last_error: Option<String>,
}

#[derive(Clone, Debug, Default)]
pub struct CacheValidators {
    pub etag: Option<String>,
    pub last_modified: Option<String>,
}

#[derive(Clone, Debug)]
pub struct ProviderError {
    pub provider_id: String,
    pub message: String,
    pub retry_after: Option<u64>,
}

#[derive(Clone, Debug)]
pub enum ProviderResponse {
    Modified {
        metadata: Box<GameMetadata>,
        etag: Option<String>,
        last_modified: Option<String>,
    },
    NotModified {
        etag: Option<String>,
        last_modified: Option<String>,
    },
}

pub trait MetadataProvider: Send + Sync {
    fn provider_id(&self) -> &'static str;
    fn source(&self, app_id: u32) -> MetadataSource;
    fn fetch(
        &self,
        app_id: u32,
        validators: &CacheValidators,
    ) -> Result<ProviderResponse, ProviderError>;
}

#[derive(Clone)]
struct CacheStore {
    root: PathBuf,
}

impl CacheStore {
    fn new(data_dir: &Path) -> Self {
        Self {
            root: data_dir.join("cache").join("metadata"),
        }
    }

    fn path(&self, provider: &str, app_id: u32) -> PathBuf {
        self.root.join(provider).join(format!(
            "{}.json",
            stable_hash(&format!("{provider}:{app_id}"))
        ))
    }

    fn load(&self, provider: &str, app_id: u32) -> Option<CacheEntry> {
        let bytes = fs::read(self.path(provider, app_id)).ok()?;
        let entry: CacheEntry = serde_json::from_slice(&bytes).ok()?;
        (entry.app_id == app_id).then_some(entry)
    }

    fn save(&self, provider: &str, app_id: u32, entry: &CacheEntry) -> io::Result<()> {
        let path = self.path(provider, app_id);
        let bytes = serde_json::to_vec_pretty(entry)
            .map_err(|error| io::Error::new(io::ErrorKind::InvalidData, error))?;
        atomic_write(&path, &bytes)
    }
}

fn stable_hash(value: &str) -> String {
    // FNV-1a is used only for deterministic cache naming, never for security decisions.
    let mut hash = 0xcbf29ce484222325_u64;
    for byte in value.as_bytes() {
        hash ^= u64::from(*byte);
        hash = hash.wrapping_mul(0x100000001b3);
    }
    format!("{hash:016x}")
}

fn now_secs() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs()
}

fn atomic_write(path: &Path, bytes: &[u8]) -> io::Result<()> {
    let parent = path
        .parent()
        .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidInput, "cache path has no parent"))?;
    fs::create_dir_all(parent)?;
    let nonce = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_nanos();
    let temp = path.with_file_name(format!(
        ".{}.{}.{}.tmp",
        path.file_name()
            .and_then(|name| name.to_str())
            .unwrap_or("cache"),
        std::process::id(),
        nonce
    ));
    let result = (|| {
        let mut file = OpenOptions::new()
            .write(true)
            .create_new(true)
            .open(&temp)?;
        file.write_all(bytes)?;
        file.sync_all()?;
        replace_file(&temp, path)?;
        Ok(())
    })();
    if result.is_err() {
        let _ = fs::remove_file(&temp);
    }
    result
}

#[cfg(not(windows))]
fn replace_file(from: &Path, to: &Path) -> io::Result<()> {
    fs::rename(from, to)
}

#[cfg(windows)]
fn replace_file(from: &Path, to: &Path) -> io::Result<()> {
    use std::os::windows::ffi::OsStrExt;
    let from: Vec<u16> = from.as_os_str().encode_wide().chain(Some(0)).collect();
    let to: Vec<u16> = to.as_os_str().encode_wide().chain(Some(0)).collect();
    const MOVEFILE_REPLACE_EXISTING: u32 = 0x1;
    const MOVEFILE_WRITE_THROUGH: u32 = 0x8;
    #[link(name = "Kernel32")]
    extern "system" {
        fn MoveFileExW(existing: *const u16, new: *const u16, flags: u32) -> i32;
    }
    let ok = unsafe {
        MoveFileExW(
            from.as_ptr(),
            to.as_ptr(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH,
        )
    };
    if ok == 0 {
        Err(io::Error::last_os_error())
    } else {
        Ok(())
    }
}

#[derive(Debug)]
enum JsonResponse {
    Modified {
        value: Value,
        etag: Option<String>,
        last_modified: Option<String>,
    },
    NotModified {
        etag: Option<String>,
        last_modified: Option<String>,
    },
}

fn execute_json_request(
    request: ureq::Request,
    provider_id: &'static str,
    validators: &CacheValidators,
) -> Result<JsonResponse, ProviderError> {
    let mut request = request.set("User-Agent", USER_AGENT);
    if let Some(etag) = validators.etag.as_deref() {
        request = request.set("If-None-Match", etag);
    }
    if let Some(last_modified) = validators.last_modified.as_deref() {
        request = request.set("If-Modified-Since", last_modified);
    }

    let response = match request.call() {
        Ok(response) => response,
        Err(ureq::Error::Status(304, response)) => {
            return Ok(JsonResponse::NotModified {
                etag: response.header("etag").map(str::to_owned),
                last_modified: response.header("last-modified").map(str::to_owned),
            });
        }
        Err(ureq::Error::Status(status, response)) => {
            return Err(ProviderError {
                provider_id: provider_id.to_owned(),
                message: format!("Provider returned HTTP {status}."),
                retry_after: response
                    .header("retry-after")
                    .and_then(|value| value.parse::<u64>().ok()),
            });
        }
        Err(ureq::Error::Transport(error)) => {
            return Err(ProviderError {
                provider_id: provider_id.to_owned(),
                message: format!("Provider request failed: {error}"),
                retry_after: None,
            });
        }
    };

    let etag = response.header("etag").map(str::to_owned);
    let last_modified = response.header("last-modified").map(str::to_owned);
    if response.status() == 304 {
        return Ok(JsonResponse::NotModified {
            etag,
            last_modified,
        });
    }
    let mut body = Vec::new();
    response
        .into_reader()
        .take(MAX_METADATA_RESPONSE_BYTES + 1)
        .read_to_end(&mut body)
        .map_err(|error| ProviderError {
            provider_id: provider_id.to_owned(),
            message: format!("Could not read provider response: {error}"),
            retry_after: None,
        })?;
    if body.len() as u64 > MAX_METADATA_RESPONSE_BYTES {
        return Err(ProviderError {
            provider_id: provider_id.to_owned(),
            message: "Provider response exceeded the 8 MiB limit.".to_owned(),
            retry_after: None,
        });
    }
    let value = serde_json::from_slice(&body).map_err(|error| ProviderError {
        provider_id: provider_id.to_owned(),
        message: format!("Provider returned invalid JSON: {error}"),
        retry_after: None,
    })?;
    Ok(JsonResponse::Modified {
        value,
        etag,
        last_modified,
    })
}

fn http_agent() -> &'static ureq::Agent {
    use std::sync::OnceLock;
    static AGENT: OnceLock<ureq::Agent> = OnceLock::new();
    AGENT.get_or_init(|| {
        ureq::AgentBuilder::new()
            .timeout_connect(Duration::from_secs(8))
            .timeout_read(Duration::from_secs(20))
            .timeout_write(Duration::from_secs(15))
            .build()
    })
}

fn artwork_agent() -> &'static ureq::Agent {
    use std::sync::OnceLock;
    static AGENT: OnceLock<ureq::Agent> = OnceLock::new();
    AGENT.get_or_init(|| {
        ureq::AgentBuilder::new()
            .timeout_connect(Duration::from_secs(8))
            .timeout_read(Duration::from_secs(20))
            .timeout_write(Duration::from_secs(15))
            .redirects(0)
            .build()
    })
}

#[derive(Default)]
pub struct SteamStorefrontProvider;

impl MetadataProvider for SteamStorefrontProvider {
    fn provider_id(&self) -> &'static str {
        "steam"
    }

    fn source(&self, app_id: u32) -> MetadataSource {
        MetadataSource {
            provider_id: "steam".to_owned(),
            source_url: format!("{STEAM_ENDPOINT}?appids={app_id}&l=english"),
            attribution: "Steam Storefront data by Valve; artwork remains the property of its respective rights holders.".to_owned(),
            license: None,
            ..Default::default()
        }
    }

    fn fetch(
        &self,
        app_id: u32,
        validators: &CacheValidators,
    ) -> Result<ProviderResponse, ProviderError> {
        let url = format!("{STEAM_ENDPOINT}?appids={app_id}&l=english");
        let request = http_agent().get(&url).set("Accept", "application/json");
        match execute_json_request(request, self.provider_id(), validators)? {
            JsonResponse::NotModified {
                etag,
                last_modified,
            } => Ok(ProviderResponse::NotModified {
                etag,
                last_modified,
            }),
            JsonResponse::Modified {
                value,
                etag,
                last_modified,
            } => {
                let metadata =
                    parse_steam_response(app_id, &value).map_err(|message| ProviderError {
                        provider_id: self.provider_id().to_owned(),
                        message,
                        retry_after: None,
                    })?;
                Ok(ProviderResponse::Modified {
                    metadata: Box::new(metadata),
                    etag,
                    last_modified,
                })
            }
        }
    }
}

#[derive(Default)]
pub struct WikidataProvider;

impl MetadataProvider for WikidataProvider {
    fn provider_id(&self) -> &'static str {
        "wikidata"
    }

    fn source(&self, _app_id: u32) -> MetadataSource {
        MetadataSource {
            provider_id: "wikidata".to_owned(),
            source_url: WIKIDATA_ENDPOINT.to_owned(),
            attribution: "Wikidata contributors.".to_owned(),
            license: Some("CC0 1.0".to_owned()),
            ..Default::default()
        }
    }

    fn fetch(
        &self,
        app_id: u32,
        validators: &CacheValidators,
    ) -> Result<ProviderResponse, ProviderError> {
        // P1733 is the Steam application ID property. This exact identifier lookup is
        // deliberately bounded; no title search, regex scan, or broad catalogue query.
        let query = format!(
            r#"SELECT ?item ?itemLabel ?description ?releaseDate ?website ?developerLabel ?publisherLabel ?genreLabel ?platformLabel WHERE {{
  ?item wdt:P1733 "{app_id}".
  OPTIONAL {{ ?item schema:description ?description FILTER(LANG(?description) = "en") }}
  OPTIONAL {{ ?item wdt:P577 ?releaseDate. }}
  OPTIONAL {{ ?item wdt:P856 ?website. }}
  OPTIONAL {{ ?item wdt:P178 ?developer. }}
  OPTIONAL {{ ?item wdt:P123 ?publisher. }}
  OPTIONAL {{ ?item wdt:P136 ?genre. }}
  OPTIONAL {{ ?item wdt:P400 ?platform. }}
  SERVICE wikibase:label {{ bd:serviceParam wikibase:language "en". }}
}} LIMIT 32"#
        );
        let request = http_agent()
            .get(WIKIDATA_ENDPOINT)
            .query("query", &query)
            .query("timeout", "15s")
            .set("Accept", "application/sparql-results+json");
        match execute_json_request(request, self.provider_id(), validators)? {
            JsonResponse::NotModified {
                etag,
                last_modified,
            } => Ok(ProviderResponse::NotModified {
                etag,
                last_modified,
            }),
            JsonResponse::Modified {
                value,
                etag,
                last_modified,
            } => {
                let metadata = parse_wikidata_response(app_id, &value);
                Ok(ProviderResponse::Modified {
                    metadata: Box::new(metadata),
                    etag,
                    last_modified,
                })
            }
        }
    }
}

pub fn load_cached_metadata(data_dir: &Path, app_id: u32) -> Option<GameMetadata> {
    let store = CacheStore::new(data_dir);
    let steam = store.load("steam", app_id);
    let wikidata = store.load("wikidata", app_id);
    let metadata = merge_entries(app_id, [steam, wikidata].into_iter().flatten());
    metadata.has_display_content().then_some(metadata)
}

pub fn refresh_metadata(
    data_dir: &Path,
    app_id: u32,
) -> (Option<GameMetadata>, Vec<ProviderError>) {
    refresh_with_providers(data_dir, app_id, false)
}

/// Explicitly revalidate a cached AppID. Existing metadata remains available while providers
/// are checked; provider Retry-After/backoff is still honored.
pub fn force_refresh_metadata(
    data_dir: &Path,
    app_id: u32,
) -> (Option<GameMetadata>, Vec<ProviderError>) {
    refresh_with_providers(data_dir, app_id, true)
}

fn refresh_with_providers(
    data_dir: &Path,
    app_id: u32,
    force: bool,
) -> (Option<GameMetadata>, Vec<ProviderError>) {
    let steam = SteamStorefrontProvider;
    let wikidata = WikidataProvider;
    refresh_with_providers_from(data_dir, app_id, &[&steam, &wikidata], force)
}

fn refresh_with_providers_from(
    data_dir: &Path,
    app_id: u32,
    providers: &[&dyn MetadataProvider],
    force: bool,
) -> (Option<GameMetadata>, Vec<ProviderError>) {
    let store = CacheStore::new(data_dir);
    let now = now_secs();
    let mut errors = Vec::new();

    for provider in providers {
        let provider_id = provider.provider_id();
        let mut entry = store.load(provider_id, app_id);
        if entry.as_ref().is_some_and(|cached| {
            cached.retry_after.is_some_and(|until| now < until)
                || (!force
                    && (cached.last_successful_fetch.is_some() || cached.last_validation.is_some()))
        }) {
            continue;
        }

        let validators = entry
            .as_ref()
            .map(|cached| CacheValidators {
                etag: cached.etag.clone(),
                last_modified: cached.last_modified.clone(),
            })
            .unwrap_or_default();

        match provider.fetch(app_id, &validators) {
            Ok(ProviderResponse::NotModified {
                etag,
                last_modified,
            }) => {
                if let Some(mut cached) = entry.take() {
                    cached.last_validation = Some(now);
                    cached.retry_after = None;
                    cached.failures = 0;
                    cached.last_error = None;
                    if etag.is_some() {
                        cached.etag = etag;
                    }
                    if last_modified.is_some() {
                        cached.last_modified = last_modified;
                    }
                    cached.source.last_validation = Some(now);
                    let _ = store.save(provider_id, app_id, &cached);
                }
            }
            Ok(ProviderResponse::Modified {
                mut metadata,
                etag,
                last_modified,
            }) => {
                if metadata.app_id != app_id {
                    errors.push(ProviderError {
                        provider_id: provider_id.to_owned(),
                        message: "Provider returned metadata for a different AppID.".to_owned(),
                        retry_after: None,
                    });
                    continue;
                }
                if provider_id == "steam" {
                    if let Some(cached) = entry.as_ref() {
                        reuse_cached_artwork_paths(&mut metadata, &cached.metadata);
                    }
                    download_artwork(data_dir, app_id, &mut metadata);
                }
                let mut source = provider.source(app_id);
                source.last_successful_fetch = Some(now);
                source.last_validation = Some(now);
                let updated = CacheEntry {
                    app_id,
                    metadata: *metadata,
                    source,
                    etag,
                    last_modified,
                    last_successful_fetch: Some(now),
                    last_validation: Some(now),
                    retry_after: None,
                    failures: 0,
                    last_error: None,
                };
                if let Err(error) = store.save(provider_id, app_id, &updated) {
                    errors.push(ProviderError {
                        provider_id: provider_id.to_owned(),
                        message: format!("Could not persist provider cache: {error}"),
                        retry_after: None,
                    });
                }
            }
            Err(error) => {
                let failures = entry
                    .as_ref()
                    .map_or(1, |cached| cached.failures.saturating_add(1));
                let backoff = (15 * 60_u64)
                    .saturating_mul(1_u64.checked_shl(failures.min(6)).unwrap_or(64))
                    .min(24 * 60 * 60);
                let retry_after = error.retry_after.unwrap_or(backoff).max(60);
                let mut cached = entry.unwrap_or_else(|| CacheEntry {
                    app_id,
                    metadata: GameMetadata {
                        app_id,
                        ..Default::default()
                    },
                    source: provider.source(app_id),
                    ..Default::default()
                });
                cached.failures = failures;
                cached.retry_after = Some(now.saturating_add(retry_after));
                cached.last_error = Some(error.message.clone());
                let _ = store.save(provider_id, app_id, &cached);
                errors.push(error);
            }
        }
    }

    let steam = store.load("steam", app_id);
    let wikidata = store.load("wikidata", app_id);
    let metadata = merge_entries(app_id, [steam, wikidata].into_iter().flatten());
    metadata
        .has_display_content()
        .then_some(metadata)
        .map_or((None, errors.clone()), |value| (Some(value), errors))
}

fn merge_entries(app_id: u32, entries: impl IntoIterator<Item = CacheEntry>) -> GameMetadata {
    let mut result = GameMetadata {
        app_id,
        ..Default::default()
    };
    for entry in entries {
        let mut metadata = entry.metadata;
        metadata.sources.push(entry.source);
        result.overlay(metadata);
    }
    result
}

fn parse_steam_response(app_id: u32, response: &Value) -> Result<GameMetadata, String> {
    let key = app_id.to_string();
    let result = response
        .get(&key)
        .ok_or_else(|| "Steam Store returned no entry for this AppID.".to_owned())?;
    if result.get("success").and_then(Value::as_bool) != Some(true) {
        return Err("Steam Store has no available store entry for this AppID.".to_owned());
    }
    let data = result
        .get("data")
        .ok_or_else(|| "Steam Store response omitted the application data.".to_owned())?;
    if data
        .get("type")
        .and_then(Value::as_str)
        .is_some_and(|kind| kind != "game")
    {
        return Err("Steam Store entry is not classified as a game.".to_owned());
    }

    let mut metadata = GameMetadata {
        app_id,
        title: text_field(data, "name"),
        short_description: text_field(data, "short_description"),
        description: text_field(data, "detailed_description")
            .or_else(|| text_field(data, "about_the_game")),
        release_date: data
            .get("release_date")
            .and_then(|value| text_field(value, "date")),
        rating: data
            .get("metacritic")
            .and_then(|value| value.get("score"))
            .and_then(Value::as_u64)
            .filter(|score| *score <= 100)
            .map(|score| GameRating {
                score: score as u8,
                out_of: 100,
                source_label: "Metacritic".to_owned(),
            }),
        developers: string_list(data.get("developers")),
        publishers: string_list(data.get("publishers")),
        genres: object_description_list(data.get("genres")),
        categories: object_description_list(data.get("categories")),
        official_website: text_field(data, "website"),
        system_requirements: parse_system_requirements(data),
        ..Default::default()
    };

    if let Some(platforms) = data.get("platforms").and_then(Value::as_object) {
        metadata.platforms = platforms
            .iter()
            .filter_map(|(name, supported)| {
                (supported.as_bool() == Some(true)).then_some(name.to_owned())
            })
            .collect();
    }
    metadata.game_modes = metadata
        .categories
        .iter()
        .filter(|category| {
            matches!(
                category.to_ascii_lowercase().as_str(),
                "single-player"
                    | "multi-player"
                    | "online co-op"
                    | "co-op"
                    | "lan co-op"
                    | "cross-platform multiplayer"
                    | "mmo"
            )
        })
        .cloned()
        .collect();

    if let Some(age) = data
        .get("required_age")
        .and_then(Value::as_u64)
        .filter(|age| *age > 0)
    {
        metadata.age_rating = Some(format!("Steam required age: {age}+"));
    }

    // The legacy CDN candidates are not assumed to exist. They are downloaded only
    // when the CDN responds with a valid image payload.
    metadata.artwork.push(ArtworkAsset {
        kind: ArtworkKind::Cover,
        source_url: format!(
            "https://cdn.akamai.steamstatic.com/steam/apps/{app_id}/library_600x900.jpg"
        ),
        cached_path: None,
        attribution: Some("Steam CDN / Valve".to_owned()),
    });
    metadata.artwork.push(ArtworkAsset {
        kind: ArtworkKind::Hero,
        source_url: format!(
            "https://cdn.akamai.steamstatic.com/steam/apps/{app_id}/library_hero.jpg"
        ),
        cached_path: None,
        attribution: Some("Steam CDN / Valve".to_owned()),
    });
    metadata.artwork.push(ArtworkAsset {
        kind: ArtworkKind::Logo,
        source_url: format!(
            "https://cdn.akamai.steamstatic.com/steam/apps/{app_id}/library_logo.png"
        ),
        cached_path: None,
        attribution: Some("Steam CDN / Valve".to_owned()),
    });
    append_artwork_url(&mut metadata, data, ArtworkKind::Header, "header_image");
    append_artwork_url(&mut metadata, data, ArtworkKind::Hero, "background");
    append_artwork_url(&mut metadata, data, ArtworkKind::Hero, "background_raw");

    if let Some(screenshots) = data.get("screenshots").and_then(Value::as_array) {
        for screenshot in screenshots.iter().take(8) {
            if let Some(url) = text_field(screenshot, "path_full") {
                metadata.screenshots.push(url.clone());
                metadata.artwork.push(ArtworkAsset {
                    kind: ArtworkKind::Screenshot,
                    source_url: url,
                    cached_path: None,
                    attribution: Some("Steam Store / Valve".to_owned()),
                });
            }
        }
    }
    if let Some(movies) = data.get("movies").and_then(Value::as_array) {
        for movie in movies.iter().take(6) {
            let mp4 = movie.get("mp4");
            let webm = movie.get("webm");
            metadata.videos.push(VideoMetadata {
                name: text_field(movie, "name"),
                thumbnail_url: text_field(movie, "thumbnail"),
                mp4_url: mp4
                    .and_then(|value| text_field(value, "max"))
                    .or_else(|| mp4.and_then(|value| text_field(value, "480"))),
                webm_url: webm
                    .and_then(|value| text_field(value, "max"))
                    .or_else(|| webm.and_then(|value| text_field(value, "480"))),
            });
        }
    }
    Ok(metadata)
}

fn append_artwork_url(metadata: &mut GameMetadata, data: &Value, kind: ArtworkKind, field: &str) {
    if let Some(url) = text_field(data, field).filter(|url| url.starts_with("https://")) {
        metadata.artwork.push(ArtworkAsset {
            kind,
            source_url: url,
            cached_path: None,
            attribution: Some("Steam Store / Valve".to_owned()),
        });
    }
}

fn parse_wikidata_response(app_id: u32, response: &Value) -> GameMetadata {
    let mut metadata = GameMetadata {
        app_id,
        ..Default::default()
    };
    let Some(rows) = response
        .get("results")
        .and_then(|value| value.get("bindings"))
        .and_then(Value::as_array)
    else {
        return metadata;
    };
    let items: BTreeSet<String> = rows
        .iter()
        .filter_map(|row| binding_text(row, "item"))
        .collect();
    // Multiple entities with the same identifier are ambiguous. Do not merge them.
    if items.len() != 1 {
        return metadata;
    }
    for row in rows {
        fill(&mut metadata.title, binding_text(row, "itemLabel"));
        fill(
            &mut metadata.short_description,
            binding_text(row, "description"),
        );
        fill(
            &mut metadata.release_date,
            binding_text(row, "releaseDate")
                .map(|value| value.get(..10).unwrap_or(&value).to_owned()),
        );
        fill(&mut metadata.official_website, binding_text(row, "website"));
        for (field, target) in [
            ("developerLabel", &mut metadata.developers),
            ("publisherLabel", &mut metadata.publishers),
            ("genreLabel", &mut metadata.genres),
            ("platformLabel", &mut metadata.platforms),
        ] {
            if let Some(value) = binding_text(row, field) {
                append_unique(target, vec![value]);
            }
        }
    }
    metadata
}

fn binding_text(row: &Value, field: &str) -> Option<String> {
    row.get(field)
        .and_then(|value| value.get("value"))
        .and_then(Value::as_str)
        .map(str::trim)
        .filter(|value| !value.is_empty())
        .map(str::to_owned)
}

fn text_field(value: &Value, field: &str) -> Option<String> {
    value
        .get(field)
        .and_then(Value::as_str)
        .map(strip_html)
        .map(|text| text.trim().to_owned())
        .filter(|text| !text.is_empty())
}

fn strip_html(input: &str) -> String {
    let mut output = String::with_capacity(input.len());
    let mut in_tag = false;
    for character in input.chars() {
        match character {
            '<' => in_tag = true,
            '>' => in_tag = false,
            _ if !in_tag => output.push(character),
            _ => {}
        }
    }
    output
        .replace("&nbsp;", " ")
        .replace("&amp;", "&")
        .replace("&lt;", "<")
        .replace("&gt;", ">")
        .replace("&quot;", "\"")
        .replace("&#39;", "'")
}

fn string_list(value: Option<&Value>) -> Vec<String> {
    value
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
        .filter_map(Value::as_str)
        .map(str::trim)
        .filter(|text| !text.is_empty())
        .map(str::to_owned)
        .collect()
}

fn object_description_list(value: Option<&Value>) -> Vec<String> {
    value
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
        .filter_map(|item| item.get("description").and_then(Value::as_str))
        .map(str::trim)
        .filter(|text| !text.is_empty())
        .map(str::to_owned)
        .collect()
}

fn requirement_text(value: Option<&Value>) -> Option<String> {
    let value = value?;
    if let Some(text) = value.as_str() {
        let text = strip_html(text).trim().to_owned();
        return (!text.is_empty()).then_some(text);
    }
    let mut parts = Vec::new();
    for label in ["minimum", "recommended"] {
        if let Some(text) = value.get(label).and_then(Value::as_str) {
            let text = strip_html(text).trim().to_owned();
            if !text.is_empty() {
                parts.push(format!("{label}: {text}"));
            }
        }
    }
    (!parts.is_empty()).then(|| parts.join("\n\n"))
}

fn parse_system_requirements(data: &Value) -> Option<SystemRequirements> {
    let requirements = SystemRequirements {
        windows: requirement_text(data.get("pc_requirements")),
        macos: requirement_text(data.get("mac_requirements")),
        linux: requirement_text(data.get("linux_requirements")),
    };
    (requirements.windows.is_some() || requirements.macos.is_some() || requirements.linux.is_some())
        .then_some(requirements)
}

fn url_is_steam_host(url: &str) -> bool {
    if !url.starts_with("https://") {
        return false;
    }
    let host = url[8..]
        .split(['/', '?', '#'])
        .next()
        .unwrap_or("")
        .to_ascii_lowercase();
    host == "steampowered.com"
        || host.ends_with(".steampowered.com")
        || host == "steamstatic.com"
        || host.ends_with(".steamstatic.com")
}

fn image_extension(bytes: &[u8]) -> Option<&'static str> {
    if bytes.starts_with(b"\x89PNG\r\n\x1a\n") {
        Some("png")
    } else if bytes.starts_with(&[0xff, 0xd8, 0xff]) {
        Some("jpg")
    } else if bytes.len() >= 12 && &bytes[..4] == b"RIFF" && &bytes[8..12] == b"WEBP" {
        Some("webp")
    } else if bytes.starts_with(b"GIF87a") || bytes.starts_with(b"GIF89a") {
        Some("gif")
    } else if bytes.starts_with(b"BM") {
        Some("bmp")
    } else {
        None
    }
}

fn reuse_cached_artwork_paths(metadata: &mut GameMetadata, cached: &GameMetadata) {
    for asset in &mut metadata.artwork {
        if asset
            .cached_path
            .as_deref()
            .is_some_and(|path| Path::new(path).is_file())
        {
            continue;
        }
        if let Some(previous) = cached.artwork.iter().find(|previous| {
            previous.kind == asset.kind
                && previous.source_url == asset.source_url
                && previous
                    .cached_path
                    .as_deref()
                    .is_some_and(|path| Path::new(path).is_file())
        }) {
            asset.cached_path = previous.cached_path.clone();
        }
    }
}

fn download_artwork(data_dir: &Path, app_id: u32, metadata: &mut GameMetadata) {
    let root = data_dir.join("cache").join("artwork");
    let mut downloaded = 0usize;
    for asset in &mut metadata.artwork {
        // Screenshot URLs stay in metadata; download only assets used by launcher surfaces.
        if asset.kind == ArtworkKind::Screenshot {
            continue;
        }
        if downloaded >= MAX_ARTWORK_DOWNLOADS {
            break;
        }
        if asset
            .cached_path
            .as_deref()
            .is_some_and(|path| Path::new(path).is_file())
        {
            continue;
        }
        if !url_is_steam_host(&asset.source_url) {
            continue;
        }
        let request = artwork_agent()
            .get(&asset.source_url)
            .set("User-Agent", USER_AGENT)
            .set(
                "Accept",
                "image/avif,image/webp,image/png,image/jpeg,image/gif,image/bmp",
            );
        let response = match request.call() {
            Ok(response) => response,
            Err(_) => continue,
        };
        if !(200..300).contains(&response.status()) || !url_is_steam_host(response.get_url()) {
            continue;
        }
        if response.header("content-type").is_some_and(|content_type| {
            !content_type.starts_with("image/") && content_type != "application/octet-stream"
        }) {
            continue;
        }
        let mut bytes = Vec::new();
        if response
            .into_reader()
            .take(MAX_ARTWORK_BYTES + 1)
            .read_to_end(&mut bytes)
            .is_err()
            || bytes.len() as u64 > MAX_ARTWORK_BYTES
        {
            continue;
        }
        let Some(extension) = image_extension(&bytes) else {
            continue;
        };
        let filename = format!(
            "{}.{}",
            stable_hash(&format!(
                "{}|{}|{}",
                app_id,
                asset.kind.folder(),
                asset.source_url
            )),
            extension
        );
        let path = root.join(asset.kind.folder()).join(filename);
        if atomic_write(&path, &bytes).is_ok() {
            asset.cached_path = Some(path.to_string_lossy().into_owned());
            downloaded += 1;
        }
    }
}

pub fn preferred_cover_path(
    user_cover: Option<&Path>,
    metadata: Option<&GameMetadata>,
) -> Option<PathBuf> {
    if let Some(path) = user_cover.filter(|path| path.is_file()) {
        return Some(path.to_path_buf());
    }
    metadata
        .into_iter()
        .flat_map(|value| &value.artwork)
        .find(|asset| asset.kind == ArtworkKind::Cover)
        .and_then(|asset| asset.cached_path.as_deref())
        .map(PathBuf::from)
        .filter(|path| path.is_file())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::sync::Mutex;

    const STEAM_FIXTURE: &str = r#"{
      "220": {
        "success": true,
        "data": {
          "type": "game",
          "name": "Half-Life 2",
          "short_description": "An action game.",
          "detailed_description": "<b>Earth</b> is under occupation.",
          "developers": ["Valve"],
          "publishers": ["Valve"],
          "release_date": {"date": "16 Nov, 2004"},
          "metacritic": {"score": 92},
          "genres": [{"id": "1", "description": "Action"}],
          "categories": [{"id": 2, "description": "Single-player"}],
          "platforms": {"windows": true, "mac": false, "linux": true},
          "required_age": 0,
          "website": "https://www.half-life.com/",
          "pc_requirements": {"minimum": "Windows 7"},
          "header_image": "https://cdn.akamai.steamstatic.com/steam/apps/220/header.jpg",
          "screenshots": [{"id": 1, "path_full": "https://cdn.akamai.steamstatic.com/steam/apps/220/ss_1.jpg"}],
          "movies": [{"name": "Trailer", "thumbnail": "https://cdn.akamai.steamstatic.com/steam/apps/220/movie.jpg", "mp4": {"max": "https://cdn.akamai.steamstatic.com/steam/apps/220/movie.mp4"}}]
        }
      }
    }"#;

    fn temp_dir(label: &str) -> PathBuf {
        std::env::temp_dir().join(format!(
            "sapie-metadata-{}-{}-{}",
            std::process::id(),
            now_secs(),
            label
        ))
    }

    #[test]
    fn parses_steam_app_details_and_normalizes_fields() {
        let value: Value = serde_json::from_str(STEAM_FIXTURE).unwrap();
        let metadata = parse_steam_response(220, &value).unwrap();
        assert_eq!(metadata.title.as_deref(), Some("Half-Life 2"));
        assert_eq!(
            metadata.description.as_deref(),
            Some("Earth is under occupation.")
        );
        assert_eq!(metadata.developers, ["Valve"]);
        assert_eq!(
            metadata
                .rating
                .as_ref()
                .map(|rating| (rating.score, rating.out_of)),
            Some((92, 100))
        );
        assert_eq!(
            metadata
                .rating
                .as_ref()
                .map(|rating| rating.source_label.as_str()),
            Some("Metacritic")
        );
        assert_eq!(metadata.genres, ["Action"]);
        assert_eq!(metadata.platforms, ["linux", "windows"]);
        assert_eq!(metadata.game_modes, ["Single-player"]);
        assert_eq!(
            metadata.official_website.as_deref(),
            Some("https://www.half-life.com/")
        );
        assert_eq!(
            metadata
                .system_requirements
                .as_ref()
                .unwrap()
                .windows
                .as_deref(),
            Some("minimum: Windows 7")
        );
        assert_eq!(metadata.screenshots.len(), 1);
        assert_eq!(metadata.videos.len(), 1);
        assert!(metadata
            .artwork
            .iter()
            .any(|asset| asset.kind == ArtworkKind::Cover));
        assert!(metadata.age_rating.is_none());
    }

    #[test]
    fn missing_steam_fields_remain_missing() {
        let value = serde_json::json!({
            "123": {"success": true, "data": {"type": "game", "name": "Example"}}
        });
        let metadata = parse_steam_response(123, &value).unwrap();
        assert_eq!(metadata.title.as_deref(), Some("Example"));
        assert!(metadata.description.is_none());
        assert!(metadata.rating.is_none());
        assert!(metadata.developers.is_empty());
        assert!(metadata.official_website.is_none());
        assert!(metadata.system_requirements.is_none());
        assert!(metadata
            .artwork
            .iter()
            .any(|asset| asset.kind == ArtworkKind::Cover));
    }

    #[test]
    fn metacritic_rating_is_optional_and_rejects_out_of_range_scores() {
        let valid = serde_json::json!({
            "123": {"success": true, "data": {"type": "game", "metacritic": {"score": 84}}}
        });
        let rating = parse_steam_response(123, &valid).unwrap().rating.unwrap();
        assert_eq!((rating.score, rating.out_of), (84, 100));
        assert_eq!(rating.source_label, "Metacritic");

        let invalid = serde_json::json!({
            "123": {"success": true, "data": {"type": "game", "metacritic": {"score": 101}}}
        });
        assert!(parse_steam_response(123, &invalid)
            .unwrap()
            .rating
            .is_none());
    }

    #[test]
    fn invalid_and_unavailable_steam_responses_are_errors() {
        assert!(parse_steam_response(5, &Value::Null).is_err());
        assert!(parse_steam_response(5, &serde_json::json!({"5":{"success":false}})).is_err());
        assert!(parse_steam_response(
            5,
            &serde_json::json!({"5":{"success":true,"data":{"type":"software"}}})
        )
        .is_err());
    }

    #[test]
    fn wikidata_requires_a_single_exact_appid_entity_and_supplements_only_present_values() {
        let value = serde_json::json!({
            "results": {"bindings": [
                {
                    "item": {"value": "http://www.wikidata.org/entity/Q100"},
                    "itemLabel": {"value": "Example Game"},
                    "description": {"value": "A verified description"},
                    "developerLabel": {"value": "Example Studio"}
                },
                {
                    "item": {"value": "http://www.wikidata.org/entity/Q100"},
                    "genreLabel": {"value": "Adventure"}
                }
            ]}
        });
        let metadata = parse_wikidata_response(123, &value);
        assert_eq!(metadata.title.as_deref(), Some("Example Game"));
        assert_eq!(metadata.developers, ["Example Studio"]);
        assert_eq!(metadata.genres, ["Adventure"]);

        let ambiguous = serde_json::json!({
            "results": {"bindings": [
                {"item":{"value":"http://www.wikidata.org/entity/Q1"}},
                {"item":{"value":"http://www.wikidata.org/entity/Q2"}}
            ]}
        });
        assert!(parse_wikidata_response(123, &ambiguous).title.is_none());
    }

    #[test]
    fn metadata_cache_writes_and_reloads_a_provider_record() {
        let root = temp_dir("roundtrip");
        let store = CacheStore::new(&root);
        let entry = CacheEntry {
            app_id: 220,
            metadata: GameMetadata {
                app_id: 220,
                title: Some("Half-Life 2".to_owned()),
                ..Default::default()
            },
            source: SteamStorefrontProvider.source(220),
            last_successful_fetch: Some(now_secs()),
            ..Default::default()
        };
        store.save("steam", 220, &entry).unwrap();
        let loaded = store.load("steam", 220).unwrap();
        assert_eq!(loaded.metadata.title.as_deref(), Some("Half-Life 2"));
        let serialized = serde_json::to_value(&loaded).unwrap();
        assert!(serialized.get("expires_at").is_none());
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn legacy_expiry_field_is_ignored_when_loading_existing_cache_files() {
        let legacy = serde_json::json!({
            "app_id": 220,
            "metadata": {"app_id": 220, "title": "Cached forever"},
            "source": {"provider_id": "steam"},
            "expires_at": 1,
            "last_successful_fetch": 1
        });
        let entry: CacheEntry = serde_json::from_value(legacy).unwrap();
        assert_eq!(entry.metadata.title.as_deref(), Some("Cached forever"));
        assert_eq!(entry.last_successful_fetch, Some(1));
    }

    struct FixtureProvider {
        id: &'static str,
        response: Result<ProviderResponse, ProviderError>,
        seen: Mutex<Option<CacheValidators>>,
    }

    impl MetadataProvider for FixtureProvider {
        fn provider_id(&self) -> &'static str {
            self.id
        }
        fn source(&self, _app_id: u32) -> MetadataSource {
            MetadataSource {
                provider_id: self.id.to_owned(),
                source_url: "https://fixture.invalid/".to_owned(),
                attribution: "Fixture".to_owned(),
                ..Default::default()
            }
        }
        fn fetch(
            &self,
            _app_id: u32,
            validators: &CacheValidators,
        ) -> Result<ProviderResponse, ProviderError> {
            *self.seen.lock().unwrap() = Some(validators.clone());
            self.response.clone()
        }
    }

    #[test]
    fn offline_refresh_preserves_stale_cache_and_provider_failures_are_isolated() {
        let root = temp_dir("offline");
        let store = CacheStore::new(&root);
        let stale = CacheEntry {
            app_id: 42,
            metadata: GameMetadata {
                app_id: 42,
                title: Some("Cached game".to_owned()),
                ..Default::default()
            },
            source: MetadataSource {
                provider_id: "steam".to_owned(),
                source_url: "https://store.steampowered.com/api/appdetails".to_owned(),
                attribution: "Steam".to_owned(),
                ..Default::default()
            },
            etag: Some("stale-tag".to_owned()),
            ..Default::default()
        };
        store.save("steam", 42, &stale).unwrap();
        let failure = FixtureProvider {
            id: "steam",
            response: Err(ProviderError {
                provider_id: "steam".to_owned(),
                message: "offline".to_owned(),
                retry_after: None,
            }),
            seen: Mutex::new(None),
        };
        let (metadata, errors) = refresh_with_providers_from(&root, 42, &[&failure], true);
        assert_eq!(metadata.unwrap().title.as_deref(), Some("Cached game"));
        assert_eq!(errors.len(), 1);
        assert_eq!(
            failure
                .seen
                .lock()
                .unwrap()
                .as_ref()
                .unwrap()
                .etag
                .as_deref(),
            Some("stale-tag")
        );
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn conditional_http_headers_are_sent_and_304_is_accepted() {
        use std::net::TcpListener;
        use std::thread;

        let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
        let address = listener.local_addr().unwrap();
        let server = thread::spawn(move || {
            let (mut stream, _) = listener.accept().unwrap();
            let mut request = Vec::new();
            let mut chunk = [0u8; 512];
            loop {
                let read = stream.read(&mut chunk).unwrap();
                if read == 0 {
                    break;
                }
                request.extend_from_slice(&chunk[..read]);
                if request.windows(4).any(|window| window == b"\r\n\r\n") {
                    break;
                }
            }
            let request = String::from_utf8_lossy(&request).to_ascii_lowercase();
            assert!(request.contains("if-none-match: \"fixture-tag\""));
            assert!(request.contains("if-modified-since: sun, 20 dec 2026"));
            stream
                .write_all(
                    b"HTTP/1.1 304 Not Modified\r\nETag: \"new-tag\"\r\nContent-Length: 0\r\nConnection: close\r\n\r\n",
                )
                .unwrap();
        });

        let validators = CacheValidators {
            etag: Some("\"fixture-tag\"".to_owned()),
            last_modified: Some("Sun, 20 Dec 2026 10:00:00 GMT".to_owned()),
        };
        let request = http_agent()
            .get(&format!("http://{address}/metadata"))
            .set("Accept", "application/json");
        let response = execute_json_request(request, "fixture", &validators).unwrap();
        match response {
            JsonResponse::NotModified {
                etag,
                last_modified,
            } => {
                assert_eq!(etag.as_deref(), Some("\"new-tag\""));
                assert!(last_modified.is_none());
            }
            JsonResponse::Modified { .. } => panic!("expected an HTTP 304 response"),
        }
        server.join().unwrap();
    }

    #[test]
    fn conditional_not_modified_keeps_cached_metadata_and_updates_validators() {
        let root = temp_dir("not-modified");
        let store = CacheStore::new(&root);
        let old = CacheEntry {
            app_id: 77,
            metadata: GameMetadata {
                app_id: 77,
                title: Some("Persisted".to_owned()),
                ..Default::default()
            },
            source: MetadataSource {
                provider_id: "steam".to_owned(),
                ..Default::default()
            },
            etag: Some("old-tag".to_owned()),
            ..Default::default()
        };
        store.save("steam", 77, &old).unwrap();
        let provider = FixtureProvider {
            id: "steam",
            response: Ok(ProviderResponse::NotModified {
                etag: Some("new-tag".to_owned()),
                last_modified: None,
            }),
            seen: Mutex::new(None),
        };
        let (metadata, errors) = refresh_with_providers_from(&root, 77, &[&provider], true);
        assert!(errors.is_empty());
        assert_eq!(metadata.unwrap().title.as_deref(), Some("Persisted"));
        let refreshed = store.load("steam", 77).unwrap();
        assert_eq!(refreshed.etag.as_deref(), Some("new-tag"));
        assert!(refreshed.last_validation.is_some());
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn artwork_signature_validation_and_user_cover_precedence_are_enforced() {
        let root = temp_dir("artwork");
        fs::create_dir_all(&root).unwrap();
        let user = root.join("user.webp");
        let remote = root.join("remote.jpg");
        fs::write(&user, b"RIFF0000WEBPdata").unwrap();
        fs::write(&remote, [0xff, 0xd8, 0xff, 0xd9]).unwrap();
        assert_eq!(image_extension(&fs::read(&user).unwrap()), Some("webp"));
        assert_eq!(image_extension(&fs::read(&remote).unwrap()), Some("jpg"));
        assert_eq!(image_extension(b"<html>not artwork</html>"), None);
        let metadata = GameMetadata {
            app_id: 77,
            artwork: vec![ArtworkAsset {
                kind: ArtworkKind::Cover,
                source_url: "https://cdn.akamai.steamstatic.com/test.jpg".to_owned(),
                cached_path: Some(remote.to_string_lossy().into_owned()),
                attribution: None,
            }],
            ..Default::default()
        };
        assert_eq!(
            preferred_cover_path(Some(&user), Some(&metadata)).as_deref(),
            Some(user.as_path())
        );
        fs::remove_file(&user).unwrap();
        assert_eq!(
            preferred_cover_path(Some(&user), Some(&metadata)).as_deref(),
            Some(remote.as_path())
        );
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn explicit_refresh_revalidates_cached_records_and_normal_refresh_skips_them() {
        let root = temp_dir("refresh-expired");
        let store = CacheStore::new(&root);
        let expired = CacheEntry {
            app_id: 88,
            metadata: GameMetadata {
                app_id: 88,
                title: Some("Old cached title".to_owned()),
                ..Default::default()
            },
            source: MetadataSource {
                provider_id: "steam".to_owned(),
                ..Default::default()
            },
            etag: Some("\"old-etag\"".to_owned()),
            last_modified: Some("Sat, 19 Dec 2026 10:00:00 GMT".to_owned()),
            last_successful_fetch: Some(1),
            ..Default::default()
        };
        store.save("steam", 88, &expired).unwrap();
        let provider = FixtureProvider {
            id: "steam",
            response: Ok(ProviderResponse::Modified {
                metadata: Box::new(GameMetadata {
                    app_id: 88,
                    title: Some("Refreshed title".to_owned()),
                    ..Default::default()
                }),
                etag: Some("\"new-etag\"".to_owned()),
                last_modified: None,
            }),
            seen: Mutex::new(None),
        };

        let (metadata, errors) = refresh_with_providers_from(&root, 88, &[&provider], true);
        assert!(errors.is_empty());
        assert_eq!(metadata.unwrap().title.as_deref(), Some("Refreshed title"));
        let validators = provider.seen.lock().unwrap().clone().unwrap();
        assert_eq!(validators.etag.as_deref(), Some("\"old-etag\""));
        assert_eq!(
            validators.last_modified.as_deref(),
            Some("Sat, 19 Dec 2026 10:00:00 GMT")
        );

        *provider.seen.lock().unwrap() = None;
        let (_, errors) = refresh_with_providers_from(&root, 88, &[&provider], false);
        assert!(errors.is_empty());
        assert!(
            provider.seen.lock().unwrap().is_none(),
            "a successful cache record must not trigger another automatic provider request"
        );
        let updated = store.load("steam", 88).unwrap();
        assert_eq!(updated.etag.as_deref(), Some("\"new-etag\""));
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn existing_artwork_is_reused_and_screenshots_are_not_downloaded() {
        let root = temp_dir("reuse-artwork");
        let cached_path = root.join("cache/artwork/heroes/existing.png");
        atomic_write(&cached_path, b"\x89PNG\r\n\x1a\nfixture").unwrap();
        let source_url = "https://cdn.akamai.steamstatic.com/steam/apps/220/background.jpg";
        let mut metadata = GameMetadata {
            app_id: 220,
            artwork: vec![
                ArtworkAsset {
                    kind: ArtworkKind::Hero,
                    source_url: source_url.to_owned(),
                    cached_path: None,
                    attribution: None,
                },
                ArtworkAsset {
                    kind: ArtworkKind::Screenshot,
                    source_url: "https://cdn.akamai.steamstatic.com/steam/apps/220/ss_1.jpg"
                        .to_owned(),
                    cached_path: None,
                    attribution: None,
                },
            ],
            ..Default::default()
        };
        let cached = GameMetadata {
            app_id: 220,
            artwork: vec![ArtworkAsset {
                kind: ArtworkKind::Hero,
                source_url: source_url.to_owned(),
                cached_path: Some(cached_path.to_string_lossy().into_owned()),
                attribution: None,
            }],
            ..Default::default()
        };

        reuse_cached_artwork_paths(&mut metadata, &cached);
        download_artwork(&root, 220, &mut metadata);

        assert_eq!(
            metadata.artwork[0].cached_path.as_deref(),
            Some(cached_path.to_string_lossy().as_ref())
        );
        assert!(metadata.artwork[1].cached_path.is_none());
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn provider_failure_does_not_block_other_provider_supplementation() {
        let root = temp_dir("provider-isolation");
        let failure = FixtureProvider {
            id: "steam",
            response: Err(ProviderError {
                provider_id: "steam".to_owned(),
                message: "temporarily unavailable".to_owned(),
                retry_after: None,
            }),
            seen: Mutex::new(None),
        };
        let supplemental = FixtureProvider {
            id: "wikidata",
            response: Ok(ProviderResponse::Modified {
                metadata: Box::new(GameMetadata {
                    app_id: 91,
                    short_description: Some("Verified supplemental description".to_owned()),
                    ..Default::default()
                }),
                etag: None,
                last_modified: None,
            }),
            seen: Mutex::new(None),
        };
        let (metadata, errors) =
            refresh_with_providers_from(&root, 91, &[&failure, &supplemental], false);
        let metadata = metadata.unwrap();
        assert_eq!(errors.len(), 1);
        assert_eq!(
            metadata.short_description.as_deref(),
            Some("Verified supplemental description")
        );
        assert_eq!(metadata.sources.len(), 2);
        assert!(metadata
            .sources
            .iter()
            .any(|source| source.provider_id == "steam"));
        assert!(metadata
            .sources
            .iter()
            .any(|source| source.provider_id == "wikidata"));
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn artwork_files_are_persisted_and_atomically_replaced_on_disk() {
        let root = temp_dir("artwork-files");
        let image = root.join("cache/artwork/covers/cover.png");
        let first = b"\x89PNG\r\n\x1a\nfixture-one";
        let second = b"\x89PNG\r\n\x1a\nfixture-two";
        atomic_write(&image, first).unwrap();
        assert_eq!(image_extension(&fs::read(&image).unwrap()), Some("png"));
        assert_eq!(fs::read(&image).unwrap(), first);
        atomic_write(&image, second).unwrap();
        assert_eq!(fs::read(&image).unwrap(), second);
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn artwork_redirects_are_limited_to_steam_cdn_hosts() {
        assert!(url_is_steam_host(
            "https://cdn.akamai.steamstatic.com/steam/apps/220/header.jpg"
        ));
        assert!(url_is_steam_host("https://store.steampowered.com/app/220/"));
        assert!(!url_is_steam_host(
            "https://steamstatic.com.attacker.example/image.png"
        ));
        assert!(!url_is_steam_host(
            "http://cdn.akamai.steamstatic.com/image.png"
        ));
        assert!(!url_is_steam_host("https://example.com/image.png"));
    }

    #[test]
    fn cache_file_names_are_stable_and_provider_specific() {
        assert_eq!(stable_hash("steam:220"), stable_hash("steam:220"));
        assert_ne!(stable_hash("steam:220"), stable_hash("wikidata:220"));
    }

    #[test]
    fn image_cache_size_limit_is_explicit() {
        assert_eq!(MAX_ARTWORK_BYTES, 20 * 1024 * 1024);
    }
}
