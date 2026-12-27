use sapie_core::auth;
use sapie_core::error::{CommandError, ErrorKind};
use sapie_core::game;
use sapie_core::metadata::{self, GameMetadata};
use sapie_core::platform::{Platform, SystemPlatform};
use sapie_core::remote_library;
use sapie_core::state::{self, GameRecord, LauncherState};
use serde_json::{json, Value};
use std::collections::HashMap;
use std::fs::{self, OpenOptions};
use std::io::Write;
use std::path::Path;


pub fn fetch_remote_catalog() -> Result<Value, String> {
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| "Sign in to your SAPIE server before opening the remote store.".to_owned())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let catalog = remote_library::fetch_catalog(server, &data_dir).map_err(|error| error.to_string())?;
    serde_json::to_value(catalog).map_err(|error| error.to_string())
}

pub fn fetch_remote_game_metadata(game_id: &str) -> Result<Value, String> {
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| "Sign in to your SAPIE server before opening the remote store.".to_owned())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let metadata = remote_library::fetch_game_metadata(server, game_id, &data_dir).map_err(|error| error.to_string())?;
    let artwork = remote_library::cache_game_artwork(server, &metadata, &data_dir).map_err(|error| error.to_string())?;
    let mut value = serde_json::to_value(&metadata).map_err(|error| error.to_string())?;
    value["cached_artwork"] = serde_json::to_value(artwork.into_iter().map(|(name, path)| (name, path.display().to_string())).collect::<HashMap<_, _>>()).map_err(|error| error.to_string())?;
    let install_root = remote_library::saved_install_root(game_id, &data_dir)
        .map_err(|error| error.to_string())?;
    value["remote_install_root"] = json!(
        install_root.as_ref().map(|path| path.to_string_lossy().into_owned())
    );
    let is_installed = install_root.is_some()
        && remote_library::is_game_installed(&metadata, &data_dir)
            .map_err(|error| error.to_string())?;
    value["is_installed"] = json!(is_installed);
    Ok(value)
}

pub fn download_remote_game(game_id: &str) -> Result<Value, String> {
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| "Sign in to your SAPIE server before downloading a game.".to_owned())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let progress = remote_library::download_required_artifacts(server, game_id, &data_dir)
        .map_err(|error| error.to_string())?;
    serde_json::to_value(progress).map_err(|error| error.to_string())
}

pub fn download_remote_artifact(game_id: &str, artifact_id: &str) -> Result<Value, String> {
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| "Sign in to your SAPIE server before downloading a package.".to_owned())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let progress = remote_library::download_artifact(server, game_id, artifact_id, &data_dir)
        .map_err(|error| error.to_string())?;
    serde_json::to_value(progress).map_err(|error| error.to_string())
}

pub fn install_remote_game(game_id: &str, selected_root: &str) -> Result<Value, String> {
    if game_id.len() != 6 || !game_id.bytes().all(|byte| byte.is_ascii_digit()) {
        return Err("Remote game ID must be exactly six decimal digits.".to_owned());
    }
    let selected_root = Path::new(selected_root);
    if !selected_root.is_absolute() {
        return Err("Choose an absolute game installation directory.".to_owned());
    }
    let root_info = fs::symlink_metadata(selected_root)
        .map_err(|error| format!("Could not inspect the selected installation directory: {error}"))?;
    if root_info.file_type().is_symlink() || !root_info.is_dir() {
        return Err("Choose a regular directory for the game installation.".to_owned());
    }
    let install_root = selected_root
        .canonicalize()
        .map_err(|error| format!("Could not resolve the selected installation directory: {error}"))?;
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| "Sign in to your SAPIE server before installing a remote game.".to_owned())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let result = remote_library::install_game(server, game_id, &install_root, &data_dir).map_err(|error| error.to_string())?;
    serde_json::to_value(result).map_err(|error| error.to_string())
}

pub fn register_remote_game(game_id: &str, executable: &str) -> Result<LauncherState, String> {
    if game_id.len() != 6 || !game_id.bytes().all(|byte| byte.is_ascii_digit()) {
        return Err("Remote game ID must be exactly six decimal digits.".to_owned());
    }
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| {
        "Sign in to your SAPIE server before registering a remote game.".to_owned()
    })?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let install_root = remote_library::saved_install_root(game_id, &data_dir)
        .map_err(|error| error.to_string())?
        .ok_or_else(|| "Remote game is not installed.".to_owned())?;
    let executable = Path::new(executable).canonicalize()
        .map_err(|error| format!("Could not resolve the selected game executable: {error}"))?;
    if !executable.is_file() || !executable.starts_with(&install_root) {
        return Err("Choose an executable file inside this game's selected installation directory.".to_owned());
    }

    let metadata = remote_library::fetch_game_metadata(server, game_id, &data_dir)
        .map_err(|error| error.to_string())?;
    let artwork = remote_library::cache_game_artwork(server, &metadata, &data_dir)
        .map_err(|error| error.to_string())?;
    let path = executable.to_string_lossy().into_owned();
    let mut record = GameRecord::new(&path);
    record.remote_game_id = Some(game_id.to_owned());
    record.remote_name = Some(metadata.game.friendly_name.clone());
    record.remote_install_root = Some(install_root.to_string_lossy().into_owned());
    record.cover_path = artwork.get("poster").map(|path| path.to_string_lossy().into_owned());
    record.appid = metadata.game.steam.as_ref().map(|steam| steam.appid);
    record.arch = "remote".to_owned();
    record.era = "package".to_owned();
    record.configured = true;
    current.games.insert(path, record);
    state::save(&platform, &current).map_err(|error| error.to_string())?;
    Ok(current)
}

pub fn install_remote_artifact(game_id: &str, artifact_id: &str) -> Result<Value, String> {
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| "Sign in to your SAPIE server before installing a package.".to_owned())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let install_root = remote_library::saved_install_root(game_id, &data_dir)
        .map_err(|error| error.to_string())?
        .ok_or_else(|| "Install the required game packages before installing an optional package.".to_owned())?;
    let result = remote_library::install_optional_artifact(server, game_id, artifact_id, &install_root, &data_dir).map_err(|error| error.to_string())?;
    serde_json::to_value(result).map_err(|error| error.to_string())
}

/// Uninstall managed remote files, restore retained pre-install versions, and unregister the game.
pub fn uninstall_remote_game(game_id: &str) -> Result<Value, String> {
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let result = remote_library::uninstall_game(game_id, &data_dir)
        .map_err(|error| error.to_string())?;

    if result.complete {
        current.games.retain(|_, record| record.remote_game_id.as_deref() != Some(game_id));
        state::save(&platform, &current).map_err(|error| error.to_string())?;
    }

    serde_json::to_value(result).map_err(|error| error.to_string())
}

pub fn remote_install_progress(game_id: &str) -> Result<Value, String> {
    let platform = SystemPlatform;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let progress = remote_library::artifact_progress(&data_dir, game_id).map_err(|error| error.to_string())?;
    serde_json::to_value(progress).map_err(|error| error.to_string())
}

/// Read the complete local download history without requiring a server request.
pub fn remote_download_overview() -> Result<Value, String> {
    let platform = SystemPlatform;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let progress = remote_library::all_artifact_progress(&data_dir)
        .map_err(|error| error.to_string())?;
    serde_json::to_value(progress).map_err(|error| error.to_string())
}

pub fn load_state() -> Result<LauncherState, String> {
    let platform = SystemPlatform;
    state::load(&platform).map_err(|error| error.to_string())
}

/// Load the metadata cache without contacting any provider. This is called while
/// constructing the launcher so cached content is available before background refresh.
pub fn cached_game_metadata(state: &LauncherState) -> HashMap<String, GameMetadata> {
    let platform = SystemPlatform;
    let Ok(data_dir) = platform.paths().data_dir() else {
        return HashMap::new();
    };
    cached_game_metadata_at(state, &data_dir)
}

/// Load cached game metadata from an explicitly selected data directory.
pub fn cached_game_metadata_at(
    state: &LauncherState,
    data_dir: &Path,
) -> HashMap<String, GameMetadata> {
    state
        .games
        .values()
        .filter_map(|record| {
            let app_id = record.appid.filter(|value| *value > 0)?;
            metadata::load_cached_metadata(data_dir, app_id)
                .map(|metadata| (record.exe_path.clone(), metadata))
        })
        .collect()
}

/// Fill only metadata records that have never been successfully cached. This is safe
/// on startup and after library changes because established cache entries never expire.
pub fn refresh_game_metadata(
    state: &LauncherState,
) -> Result<HashMap<String, GameMetadata>, String> {
    refresh_metadata_records(state, None, false)
}

/// Force a provider revalidation for one game, or every game when no path is supplied.
/// Existing cache values are returned even when a provider is temporarily unavailable.
pub fn force_recache_game_metadata(
    state: &LauncherState,
    executable: Option<&str>,
) -> Result<HashMap<String, GameMetadata>, String> {
    if let Some(path) = executable {
        let record = state
            .games
            .get(path)
            .ok_or_else(|| "This game is no longer in the library.".to_owned())?;
        if !record.appid.is_some_and(|value| value > 0) {
            return Err("Set a valid Steam App ID for this game before refreshing its metadata.".to_owned());
        }
    }
    refresh_metadata_records(state, executable, true)
}

fn refresh_metadata_records(
    state: &LauncherState,
    executable: Option<&str>,
    force: bool,
) -> Result<HashMap<String, GameMetadata>, String> {
    let platform = SystemPlatform;
    let data_dir = platform
        .paths()
        .data_dir()
        .map_err(|error| error.to_string())?;
    // Start with the local cache so a game-specific refresh cannot clear other titles.
    let mut refreshed = cached_game_metadata(state);
    for record in state.games.values() {
        if executable.is_some_and(|path| path != record.exe_path.as_str()) {
            continue;
        }
        let Some(app_id) = record.appid.filter(|value| *value > 0) else {
            continue;
        };
        let (metadata, errors) = if force {
            metadata::force_refresh_metadata(&data_dir, app_id)
        } else {
            metadata::refresh_metadata(&data_dir, app_id)
        };
        for error in errors {
            append_log(&format!(
                "Metadata provider {} failed: {}",
                error.provider_id, error.message
            ));
        }
        if let Some(metadata) = metadata {
            refreshed.insert(record.exe_path.clone(), metadata);
        }
    }
    Ok(refreshed)
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct AuthFailure {
    pub title: String,
    pub message: String,
}

fn local_auth_failure(message: impl Into<String>) -> AuthFailure {
    AuthFailure {
        title: "Local profile problem".to_owned(),
        message: message.into(),
    }
}

fn present_auth_failure(error: CommandError, registration: bool) -> AuthFailure {
    let details = error.message;
    let (title, message) = match error.kind {
        ErrorKind::InvalidServer => ("Invalid server address", details),
        ErrorKind::Unreachable => (
            "Connection problem",
            format!(
                "Cannot reach your SAPIE server. Check the server address and your internet or local network connection.\n\nTechnical details: {details}"
            ),
        ),
        ErrorKind::BadCredentials => (
            "Incorrect credentials",
            "The username or password is incorrect.".to_owned(),
        ),
        ErrorKind::ServerTooOld => (
            "Incompatible server",
            "This server version does not support the required SAPIE login API. Ask the server administrator to update it.".to_owned(),
        ),
        ErrorKind::PermissionDenied if registration => (
            "Registration disabled",
            "Account creation is disabled on this server. Ask the server administrator to enable registration.".to_owned(),
        ),
        ErrorKind::ServerError if details.to_ascii_lowercase().contains("certificate") => (
            "Certificate problem",
            format!(
                "The HTTPS certificate could not be verified. Use a certificate trusted by your device, or explicitly enter http:// only on a trusted network.\n\nTechnical details: {details}"
            ),
        ),
        ErrorKind::InvalidArgument if registration => (
            "Account details rejected",
            details,
        ),
        _ => ("Server problem", details),
    };
    AuthFailure {
        title: title.to_owned(),
        message,
    }
}

pub fn sign_in(server: &str, username: &str, password: &str) -> Result<LauncherState, AuthFailure> {
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| local_auth_failure(error.to_string()))?;
    let session = auth::login(server, username, password, platform.keychain())
        .map_err(|error| present_auth_failure(error, false))?;
    current.server = Some(session.server);
    current.username = Some(username.trim().to_owned());
    current.steam_id = Some(session.steam_id);
    current.persona_name = Some(session.persona_name);
    current.token_expires_at = Some(session.expires_at);
    state::save(&platform, &current).map_err(|error| local_auth_failure(error.to_string()))?;
    Ok(current)
}

/// Registers a new account and signs in through the normal secure session flow.
pub fn register(server: &str, username: &str, password: &str) -> Result<LauncherState, AuthFailure> {
    auth::register(server, username, password)
        .map_err(|error| present_auth_failure(error, true))?;
    sign_in(server, username, password).map_err(|failure| AuthFailure {
        title: "Account created; sign-in required".to_owned(),
        message: format!(
            "Your account was created, but automatic sign-in did not complete. {} Return to Sign In and use the new account.",
            failure.message
        ),
    })
}

pub fn sign_out() -> Result<(LauncherState, String), String> {
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    let revoke_error = auth::revoke_token(current.server.as_deref(), platform.keychain()).err();
    if revoke_error.is_some() {
        // Revoke may fail before clearing the keychain; always clear the local copy.
        platform.keychain().clear().map_err(|error| error.to_string())?;
    }
    current.username = None;
    current.steam_id = None;
    current.persona_name = None;
    current.token_expires_at = None;
    state::save(&platform, &current).map_err(|error| error.to_string())?;
    let message = match revoke_error {
        Some(error) => format!("Local session cleared. Server revocation could not be confirmed: {error}"),
        None => "Session revoked and local token cleared.".to_owned(),
    };
    Ok((current, message))
}

fn cover_extension_supported(path: &Path) -> bool {
    path.extension()
        .and_then(std::ffi::OsStr::to_str)
        .map(str::to_ascii_lowercase)
        .is_some_and(|extension| {
            matches!(extension.as_str(), "png" | "jpg" | "jpeg" | "webp" | "bmp" | "gif")
        })
}

/// Persist a local image path for a game. Images are loaded by Rune's bounded ImageCache;
/// this function never downloads or copies artwork into the game directory.
pub fn set_game_cover(executable: &str, cover_path: Option<&str>) -> Result<LauncherState, String> {
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    let mut record = current
        .games
        .get(executable)
        .cloned()
        .ok_or_else(|| "This game is no longer in the library.".to_owned())?;

    let normalized = cover_path
        .map(|value| {
            let path = Path::new(value);
            if !path.is_file() {
                return Err("The selected cover image no longer exists.".to_owned());
            }
            if !cover_extension_supported(path) {
                return Err("Choose a PNG, JPEG, WebP, BMP or GIF image.".to_owned());
            }
            let size = fs::metadata(path)
                .map_err(|error| format!("Could not read the cover image: {error}"))?
                .len();
            if size > 32 * 1024 * 1024 {
                return Err("Cover images must be 32 MiB or smaller.".to_owned());
            }
            path.canonicalize()
                .map(|resolved| resolved.to_string_lossy().into_owned())
                .map_err(|error| format!("Could not resolve the cover image path: {error}"))
        })
        .transpose()?;

    record.cover_path = normalized;
    current.games.insert(executable.to_owned(), record);
    state::save(&platform, &current).map_err(|error| error.to_string())?;
    Ok(current)
}

pub fn inspect_game(executable: &str) -> Result<Value, String> {
    let result = game::detect(executable, None).map_err(|error| error.to_string())?;
    serde_json::to_value(result).map_err(|error| error.to_string())
}

/// Register a local executable in the launcher without modifying the game directory.
/// SAPIE installation is a separate, explicit action so users can import games before
/// configuring a server or installing a compatible Steam API wrapper.
pub fn add_game(executable: &str, appid: Option<u32>) -> Result<LauncherState, String> {
    if appid == Some(0) {
        return Err("Steam App ID must be a positive number.".to_owned());
    }

    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    let detected = game::detect(executable, None).map_err(|error| error.to_string())?;
    let path = detected.exe_path.clone();

    let mut record = current
        .games
        .get(&path)
        .cloned()
        .unwrap_or_else(|| GameRecord::new(&path));
    if record.is_remote() {
        return Err("This executable is already registered as a remotely installed game.".to_owned());
    }

    record.arch = detected.arch;
    record.era = detected.era;
    record.interfaces = detected.interfaces;
    if detected.original_library.is_some() || record.original_library.is_none() {
        record.original_library = detected.original_library;
    }
    record.appid = appid.or(record.appid);

    current.games.insert(path, record);
    state::save(&platform, &current).map_err(|error| error.to_string())?;
    Ok(current)
}

#[derive(Clone, Debug)]
pub enum GameCommand {
    Play,
    Install,
    SaveAppId(u32),
    Repair,
    Restore,
    Remove,
    Favorite(bool),
    SaveOptions {
        arguments: Vec<String>,
        preload: Option<String>,
    },
}

pub fn game_command(executable: &str, command: GameCommand) -> Result<(LauncherState, String), String> {
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    let mut record = current
        .games
        .get(executable)
        .cloned()
        .ok_or_else(|| "This game is no longer in the library.".to_owned())?;

    let message = match command {
        GameCommand::Play => {
            let token = platform
                .keychain()
                .get()
                .ok()
                .flatten()
                .filter(|value| !value.is_empty());
            let pid = if record.is_remote() {
                game::launch_remote(executable, &record, &platform)
                    .map_err(|error| error.to_string())?
            } else if record.configured {
                if let Some(token) = token.as_deref() {
                    game::launch(executable, &record, token, &platform)
                        .map_err(|error| error.to_string())?
                } else {
                    game::launch_local(executable, &record, &platform)
                        .map_err(|error| error.to_string())?
                }
            } else {
                game::launch_local(executable, &record, &platform)
                    .map_err(|error| error.to_string())?
            };
            record.last_played = Some(auth::now_secs());
            format!("Game process started (PID {pid}).")
        }
        GameCommand::Install => {
            if record.is_remote() {
                return Err("Remote games are installed from Remote Store.".to_owned());
            }
            if record.configured {
                return Err("SAPIE is already installed for this game. Use Repair to reinstall it.".to_owned());
            }
            let appid = record.appid.filter(|value| *value > 0).ok_or_else(|| {
                "Set this game's Steam App ID before installing SAPIE.".to_owned()
            })?;
            let server = current.server.clone().ok_or_else(|| {
                "Connect to your SAPIE server before installing SAPIE for a game.".to_owned()
            })?;
            let session = platform.keychain().get().map_err(|error| error.to_string())?;
            if session.as_deref().unwrap_or_default().is_empty() {
                return Err("Sign in again before installing SAPIE for a game.".to_owned());
            }

            let installed = game::install(executable, None, Some(&record), None)
                .map_err(|error| error.to_string())?;
            record.arch = installed.arch;
            record.era = installed.era;
            record.interfaces = installed.interfaces;
            record.original_library = installed.original_library;
            record.library = Some(installed.library);

            if let Err(error) = game::configure(executable, appid, &server, None) {
                let rollback = game::restore(executable, Some(&record), None);
                return Err(match rollback {
                    Ok(_) => format!("SAPIE configuration failed and the original library was restored: {error}"),
                    Err(rollback_error) => format!("SAPIE configuration failed: {error}. Automatic restoration also failed: {rollback_error}"),
                });
            }
            record.configured = true;
            "SAPIE library installed and the game configured.".to_owned()
        }
        GameCommand::SaveAppId(appid) => {
            if record.is_remote() {
                return Err("Steam App IDs for Remote Store games come from their published metadata.".to_owned());
            }
            if appid == 0 {
                return Err("Steam App ID must be a positive number.".to_owned());
            }
            if record.configured {
                game::set_appid(executable, appid).map_err(|error| error.to_string())?;
            }
            record.appid = Some(appid);
            "Steam App ID saved.".to_owned()
        }
        GameCommand::Repair => {
            if record.is_remote() {
                return Err("Remote packages are repaired from Remote Store by reinstalling the affected artifact.".to_owned());
            }
            if !record.configured {
                return Err("Add and configure this game before repairing it.".to_owned());
            }
            let server = current.server.clone().ok_or_else(|| {
                "No SAPIE server is saved. Sign in and try again.".to_owned()
            })?;
            let appid = record.appid.filter(|value| *value != 0).ok_or_else(|| {
                "This game has no saved App ID. Edit the game record before repairing it.".to_owned()
            })?;
            let installed_library_missing = record
                .library
                .as_deref()
                .is_none_or(|path| !Path::new(path).is_file());
            let original_backup_available = record
                .original_library
                .as_deref()
                .is_some_and(|path| Path::new(path).is_file());
            if installed_library_missing && original_backup_available {
                game::restore(executable, Some(&record), None)
                    .map_err(|error| format!("Could not restore the saved original library before repair: {error}"))?;
            }
            let installed = game::install(executable, None, Some(&record), None)
                .map_err(|error| error.to_string())?;
            record.arch = installed.arch;
            record.era = installed.era;
            record.interfaces = installed.interfaces;
            record.original_library = installed.original_library.or_else(|| {
                record.original_library.clone().filter(|path| Path::new(path).is_file())
            });
            record.library = Some(installed.library);
            if let Err(error) = game::configure(executable, appid, &server, None) {
                let rollback = game::restore(executable, Some(&record), None);
                return Err(match rollback {
                    Ok(_) => format!("Repair configuration failed and the original library was restored: {error}"),
                    Err(rollback_error) => format!("Repair configuration failed: {error}. Automatic restoration also failed: {rollback_error}"),
                });
            }
            "SAPIE library repaired and game configuration refreshed.".to_owned()
        }
        GameCommand::Restore => {
            if record.is_remote() {
                return Err("Remote games do not replace an existing Steam library. Remove the launcher entry instead.".to_owned());
            }
            game::restore(executable, Some(&record), None)
                .map_err(|error| error.to_string())?;
            record.library = None;
            record.configured = false;
            "Original Steam library restored.".to_owned()
        }
        GameCommand::Remove => {
            if record.is_remote() {
                current.games.remove(executable);
                state::save(&platform, &current).map_err(|error| error.to_string())?;
                return Ok((current, "Removed the game from the launcher library. Its installed files were kept on disk.".to_owned()));
            }
            if !record.configured && record.library.is_none() {
                current.games.remove(executable);
                state::save(&platform, &current).map_err(|error| error.to_string())?;
                return Ok((current, "Removed the executable from the launcher library. The game files were left untouched.".to_owned()));
            }
            match game::restore(executable, Some(&record), None) {
                Ok(_) => {}
                Err(error) if error.kind == ErrorKind::NotFound => {
                    game::remove_library(executable, &record)
                        .map_err(|remove_error| remove_error.to_string())?;
                }
                Err(error) => return Err(error.to_string()),
            }
            current.games.remove(executable);
            state::save(&platform, &current).map_err(|error| error.to_string())?;
            return Ok((current, "Game removed from the library.".to_owned()));
        }
        GameCommand::Favorite(value) => {
            record.favorite = value;
            if value {
                "Added to favorites.".to_owned()
            } else {
                "Removed from favorites.".to_owned()
            }
        }
        GameCommand::SaveOptions { arguments, preload } => {
            record.launch_args = arguments;
            record.ld_preload = preload.filter(|value| !value.trim().is_empty());
            "Launch options saved.".to_owned()
        }
    };

    current.games.insert(executable.to_owned(), record);
    state::save(&platform, &current).map_err(|error| error.to_string())?;
    Ok((current, message))
}

pub fn api_fetch(path: &str) -> Result<Value, String> {
    api_request("GET", path, None)
}

pub fn api_action(method: &str, path: &str, body: Option<Value>) -> Result<Value, String> {
    api_request(method, path, body)
}

fn api_request(method: &str, path: &str, body: Option<Value>) -> Result<Value, String> {
    let platform = SystemPlatform;
    let current = state::load(&platform).map_err(|error| error.to_string())?;
    let server = current.server.as_deref().ok_or_else(|| {
        "Sign in to your SAPIE server to use this feature.".to_owned()
    })?;
    let body = body
        .map(|value| serde_json::to_string(&value).map_err(|error| error.to_string()))
        .transpose()?;
    let response = auth::server_request(
        server,
        method,
        path,
        body.as_deref(),
        platform.keychain(),
    )
    .map_err(|error| error.to_string())?;
    serde_json::from_str(&response).map_err(|error| {
        format!("The server returned data the launcher could not read: {error}")
    })
}

pub fn save_preferences(channel: &str, reduced_motion: bool) -> Result<LauncherState, String> {
    let platform = SystemPlatform;
    let mut current = state::load(&platform).map_err(|error| error.to_string())?;
    current.preferences.insert("update_channel".into(), channel.into());
    current.preferences.insert("reduced_motion".into(), reduced_motion.to_string());
    state::save(&platform, &current).map_err(|error| error.to_string())?;
    Ok(current)
}

pub fn check_updates(channel: &str) -> Result<Option<String>, String> {
    let platform = SystemPlatform;
    platform
        .updater()
        .latest_version(channel)
        .map_err(|error| error.to_string())
}

pub fn data_folder() -> Result<String, String> {
    let platform = SystemPlatform;
    platform
        .paths()
        .data_dir()
        .map(|path| path.display().to_string())
        .map_err(|error| error.to_string())
}

pub fn append_log(message: &str) {
    let Ok(folder) = data_folder() else {
        return;
    };
    let logs = Path::new(&folder).join("logs");
    if fs::create_dir_all(&logs).is_err() {
        return;
    }
    let path = logs.join("sapie-launcher.log");
    if let Ok(mut file) = OpenOptions::new().create(true).append(true).open(path) {
        let timestamp = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .unwrap_or_default()
            .as_secs();
        let safe_message = message.replace(['\r', '\n'], " ");
        let _ = writeln!(file, "{timestamp} {safe_message}");
    }
}

pub fn read_log() -> String {
    let Ok(folder) = data_folder() else {
        return String::new();
    };
    fs::read_to_string(Path::new(&folder).join("logs/sapie-launcher.log"))
        .unwrap_or_default()
}

pub fn own_stats_path(steam_id: u64) -> String {
    format!("/users/{steam_id}/stats")
}

pub fn request_body_username(username: &str) -> Value {
    json!({ "username": username })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn authentication_failures_have_distinct_user_facing_categories() {
        let unreachable = present_auth_failure(
            CommandError::new(ErrorKind::Unreachable, "Could not reach the SAPIE server: refused"),
            false,
        );
        assert_eq!(unreachable.title, "Connection problem");
        assert!(unreachable.message.starts_with("Cannot reach your SAPIE server."));

        let credentials = present_auth_failure(
            CommandError::new(ErrorKind::BadCredentials, "Wrong username or password."),
            false,
        );
        assert_eq!(credentials.title, "Incorrect credentials");
        assert_eq!(credentials.message, "The username or password is incorrect.");

        let old_server = present_auth_failure(
            CommandError::new(ErrorKind::ServerTooOld, "Missing login route"),
            false,
        );
        assert_eq!(old_server.title, "Incompatible server");
        assert!(old_server.message.contains("required SAPIE login API"));

        let certificate = present_auth_failure(
            CommandError::new(ErrorKind::ServerError, "The HTTPS certificate could not be verified."),
            false,
        );
        assert_eq!(certificate.title, "Certificate problem");
        assert!(certificate.message.contains("could not be verified"));

        let disabled = present_auth_failure(
            CommandError::new(ErrorKind::PermissionDenied, "Registration denied"),
            true,
        );
        assert_eq!(disabled.title, "Registration disabled");
        assert!(disabled.message.contains("Account creation is disabled"));

        let forbidden_login = present_auth_failure(
            CommandError::new(ErrorKind::PermissionDenied, "Forbidden"),
            false,
        );
        assert_eq!(forbidden_login.title, "Server problem");
    }

    #[test]
    fn stats_route_uses_the_authenticated_account_id() {
        assert_eq!(own_stats_path(76561197960265729), "/users/76561197960265729/stats");
    }

    #[test]
    fn friend_request_body_contains_only_the_username() {
        assert_eq!(request_body_username("alice"), json!({"username":"alice"}));
    }

    #[test]
    fn cover_file_extensions_are_limited_to_common_local_image_formats() {
        assert!(cover_extension_supported(Path::new("/covers/game.png")));
        assert!(cover_extension_supported(Path::new("/covers/game.JPEG")));
        assert!(cover_extension_supported(Path::new("/covers/game.webp")));
        assert!(cover_extension_supported(Path::new("/covers/game.gif")));
        assert!(cover_extension_supported(Path::new("/covers/game.bmp")));
        assert!(!cover_extension_supported(Path::new("/covers/game.exe")));
        assert!(!cover_extension_supported(Path::new("/covers/game.svg")));
    }

    #[test]
    fn appid_zero_is_rejected_before_any_game_files_are_changed() {
        let result = add_game("/this/path/does/not/exist.exe", Some(0));
        assert_eq!(result.unwrap_err(), "Steam App ID must be a positive number.");
    }
}
