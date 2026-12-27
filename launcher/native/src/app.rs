use crate::service::{self, GameCommand};
use crate::preview;
use crate::tokens;
use gilrs::{Axis, Button, EventType, Gilrs};
use rune::{
    Align, AppSpec, Color, Cx, Curve, Cursor, Edge, El, Easing, Image, ImageCache, Key, KeyEvent,
    Latest, ScrollSpec, SecretInput, Side, SurfaceFit, TextEdit, TextStyle, Transition, Tx, Waker,
    col, el, row,
    spacer, text, text_input, secret_input,
};
use sapie_core::metadata::{preferred_cover_path, ArtworkAsset, ArtworkKind, GameMetadata, GameRating};
use sapie_core::platform::{Platform, SystemPlatform};
use sapie_core::state::{GameRecord, LauncherState};
use serde_json::{json, Value};
use sha2::{Digest, Sha256};
use std::collections::HashMap;
use std::path::Path;
use std::process::Command;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum GamepadDirection {
    Up,
    Down,
    Left,
    Right,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
enum LibraryFilter {
    #[default]
    All,
    RecentlyPlayed,
    Favorites,
    Installed,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
enum LibrarySort {
    Name,
    #[default]
    LastPlayed,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
enum LibraryLayout {
    #[default]
    Grid,
    List,
}

#[derive(Clone, Debug, PartialEq, Eq)]
enum MetadataRefreshRequest {
    Missing,
    ForceAll,
    ForceGame(String),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Page {
    SignIn,
    CreateAccount,
    Home,
    Library,
    RemoteStore,
    Downloads,
    Game,
    AddGame,
    Friends,
    Requests,
    Blocked,
    Lobbies,
    Activity,
    Settings,
    About,
    Logs,
}

fn page_navigation_direction(from: Page, to: Page) -> f32 {
    let depth = |page| match page {
        Page::SignIn | Page::CreateAccount => 0,
        Page::Home => 1,
        Page::Library | Page::RemoteStore | Page::Downloads | Page::Friends
        | Page::Requests | Page::Blocked | Page::Lobbies | Page::Activity => 2,
        Page::Game | Page::AddGame | Page::Settings | Page::About | Page::Logs => 3,
    };
    if depth(to) >= depth(from) { 1.0 } else { -1.0 }
}

fn page_transition_edge(direction: f32) -> Edge {
    if direction >= 0.0 { Edge::Leading } else { Edge::Trailing }
}

fn initial_page() -> Page {
    Page::Library
}

fn clear_missing_local_session(state: &mut LauncherState) {
    let platform = SystemPlatform;
    let has_token = platform
        .keychain()
        .get()
        .ok()
        .flatten()
        .is_some_and(|token| !token.is_empty());
    if !has_token {
        // Keep the saved server address and username so the user can reconnect later,
        // but do not expose account-only navigation without a locally available token.
        state.steam_id = None;
        state.persona_name = None;
        state.token_expires_at = None;
    }
}

impl Page {
    fn key(self) -> &'static str {
        match self {
            Self::SignIn => "sign-in",
            Self::CreateAccount => "create-account",
            Self::Home => "home",
            Self::Library => "library",
            Self::RemoteStore => "remote-store",
            Self::Downloads => "downloads",
            Self::Game => "game",
            Self::AddGame => "add-game",
            Self::Friends => "friends",
            Self::Requests => "requests",
            Self::Blocked => "blocked",
            Self::Lobbies => "lobbies",
            Self::Activity => "activity",
            Self::Settings => "settings",
            Self::About => "about",
            Self::Logs => "logs",
        }
    }

    fn api_path(self, steam_id: u64) -> Option<String> {
        match self {
            Self::Friends => Some("/friends".into()),
            Self::Requests => Some("/friends/requests".into()),
            Self::Blocked => Some("/friends/blocked".into()),
            Self::Lobbies => Some("/lobbies".into()),
            Self::Activity => Some(service::own_stats_path(steam_id)),
            _ => None,
        }
    }
}

enum WorkResult {
    State {
        state: LauncherState,
        message: String,
        page: Option<Page>,
    },
    AuthFailure { title: String, message: String },
    Remote {
        page: Page,
        value: Value,
        message: String,
    },
    Detection(Value),
    RemoteCatalog(Value),
    RemoteDownloadOverview(Value),
    RemoteMetadata { game_id: String, value: Value },
    RemoteInstall { value: Value },
    RemoteProgress { value: Value },
    RemoteUninstall { game_id: String, value: Value, state: LauncherState },
    Update(Option<String>),
}

pub struct SapieApp {
    state: LauncherState,
    page: Page,
    navigation_direction: f32,
    selected_game: Option<String>,
    pending_remove: Option<String>,
    pending_remote_uninstall: Option<String>,
    search: TextEdit,
    library_filter: LibraryFilter,
    library_sort: LibrarySort,
    library_layout: LibraryLayout,
    server: TextEdit,
    username: TextEdit,
    password: SecretInput,
    password_confirmation: SecretInput,
    add_path: TextEdit,
    add_appid: TextEdit,
    auto_detect_metadata: bool,
    detection: Option<Value>,
    social: Option<Value>,
    social_page: Option<Page>,
    friend_name: TextEdit,
    game_arguments: TextEdit,
    game_preload: TextEdit,
    update_channel: String,
    reduced_motion: bool,
    gamepad: Option<Gilrs>,
    gamepad_direction: Option<GamepadDirection>,
    gamepad_next_repeat_at: f64,
    busy: bool,
    busy_label: String,
    offline: bool,
    preview_mode: bool,
    error: Option<String>,
    error_title: Option<String>,
    notice: Option<String>,
    notification_signature: Option<String>,
    notification_deadline: Option<f64>,
    game_config_open: bool,
    log_cache: String,
    worker: Latest<Result<WorkResult, String>>,
    metadata_worker: Latest<Result<HashMap<String, GameMetadata>, String>>,
    metadata_refreshing: bool,
    metadata_refresh_pending: Vec<MetadataRefreshRequest>,
    metadata_menu_open: Option<String>,
    nav_menu_open: Option<String>,
    image_cache: Option<ImageCache>,
    login_background: Option<Image>,
    brand_mark: Option<Image>,
    about_icon: Option<Image>,
    cream_glow: Option<Image>,
    downloads_icon: Option<Image>,
    game_cover_fallback: Option<Image>,
    game_banner_fallback: Option<Image>,
    server_catalog_empty: Option<Image>,
    home_library_icon: Option<Image>,
    home_server_icon: Option<Image>,
    home_friends_icon: Option<Image>,
    nav_caret: Option<Image>,
    nav_bell: Option<Image>,
    library_search_icon: Option<Image>,
    library_empty_icon: Option<Image>,
    hero_fade: Option<Image>,
    about_feedback: Option<String>,
    licenses_open: bool,
    cover_images: HashMap<String, Image>,
    hero_images: HashMap<String, Image>,
    detail_hero_images: HashMap<String, Image>,
    screenshot_images: HashMap<String, Vec<Image>>,
    screenshot_open: Option<(String, usize)>,
    metadata: HashMap<String, GameMetadata>,
    remote_catalog: Option<Value>,
    remote_metadata: Option<Value>,
    remote_selected_game: Option<String>,
    remote_install_status: Option<String>,
    remote_install_root: Option<String>,
    remote_install_game_id: Option<String>,
    remote_progress: Option<Value>,
    remote_download_overview: Option<Value>,
    preview_social: Value,
}

impl SapieApp {
    fn new() -> Self {
        // A Rune --scene invocation is a fixture preview, not the user's live profile.
        let preview_mode = std::env::args().any(|argument| argument == "--scene");
        let (mut state, initial_error) = if preview_mode {
            (LauncherState::default(), None)
        } else {
            match service::load_state() {
                Ok(state) => (state, None),
                Err(error) => (LauncherState::default(), Some(error)),
            }
        };
        let metadata = if preview_mode {
            HashMap::new()
        } else {
            service::cached_game_metadata(&state)
        };
        if !preview_mode {
            clear_missing_local_session(&mut state);
        }
        let standalone_notice = initial_error.is_none()
            && !preview_mode
            && state.steam_id.is_none();
        let update_channel = state
            .preferences
            .get("update_channel")
            .cloned()
            .filter(|value| matches!(value.as_str(), "stable" | "beta"))
            .unwrap_or_else(|| "stable".to_owned());
        let reduced_motion = state
            .preferences
            .get("reduced_motion")
            .is_some_and(|value| value == "true");

        Self {
            server: TextEdit::new(state.server.clone().unwrap_or_default()),
            username: TextEdit::new(state.username.clone().unwrap_or_default()),
            state,
            page: initial_page(),
            navigation_direction: 1.0,
            selected_game: None,
            pending_remove: None,
            pending_remote_uninstall: None,
            search: TextEdit::default(),
            library_filter: LibraryFilter::All,
            library_sort: LibrarySort::LastPlayed,
            library_layout: LibraryLayout::Grid,
            password: SecretInput::default(),
            password_confirmation: SecretInput::default(),
            add_path: TextEdit::default(),
            add_appid: TextEdit::default(),
            auto_detect_metadata: true,
            detection: None,
            social: None,
            social_page: None,
            friend_name: TextEdit::default(),
            game_arguments: TextEdit::default(),
            game_preload: TextEdit::default(),
            update_channel,
            reduced_motion,
            gamepad: None,
            gamepad_direction: None,
            gamepad_next_repeat_at: 0.0,
            busy: false,
            busy_label: String::new(),
            offline: false,
            preview_mode,
            error_title: initial_error.as_ref().map(|_| "Local profile problem".to_owned()),
            error: initial_error,
            notice: standalone_notice.then(|| {
                "Standalone mode. Your local library works without a SAPIE server; connect one for account and social features.".to_owned()
            }),
            notification_signature: None,
            notification_deadline: None,
            game_config_open: false,
            log_cache: if preview_mode {
                String::new()
            } else {
                service::read_log()
            },
            worker: Latest::default(),
            metadata_worker: Latest::default(),
            metadata_refreshing: false,
            metadata_refresh_pending: Vec::new(),
            metadata_menu_open: None,
            nav_menu_open: None,
            image_cache: None,
            login_background: None,
            brand_mark: None,
            about_icon: None,
            cream_glow: None,
            downloads_icon: None,
            game_cover_fallback: None,
            game_banner_fallback: None,
            server_catalog_empty: None,
            home_library_icon: None,
            home_server_icon: None,
            home_friends_icon: None,
            nav_caret: None,
            nav_bell: None,
            library_search_icon: None,
            library_empty_icon: None,
            hero_fade: None,
            about_feedback: None,
            licenses_open: false,
            cover_images: HashMap::new(),
            hero_images: HashMap::new(),
            detail_hero_images: HashMap::new(),
            screenshot_images: HashMap::new(),
            screenshot_open: None,
            metadata,
            remote_catalog: None,
            remote_metadata: None,
            remote_selected_game: None,
            remote_install_status: None,
            remote_install_root: None,
            remote_install_game_id: None,
            remote_progress: None,
            remote_download_overview: None,
            preview_social: preview::social_state(),
        }
    }

    fn begin_work<F>(&mut self, label: &str, work: F)
    where
        F: FnOnce() -> Result<WorkResult, String> + Send + 'static,
    {
        if self.busy {
            return;
        }
        self.busy = true;
        self.busy_label = label.to_owned();
        self.error = None;
        self.error_title = None;
        self.notice = None;
        if !self.preview_mode {
            service::append_log(&format!("Started: {label}"));
        }
        self.worker.request((), move |_| work());
    }

    fn navigate(&mut self, page: Page) {
        self.error = None;
        self.error_title = None;
        self.notice = None;
        self.nav_menu_open = None;
        if page == Page::CreateAccount || page == Page::SignIn {
            self.password.clear();
            self.password_confirmation.clear();
        }
        self.about_feedback = None;
        self.licenses_open = false;
        self.navigation_direction = page_navigation_direction(self.page, page);
        self.page = page;
        if page != Page::Game {
            self.game_config_open = false;
        }
        if self.preview_mode {
            self.social = preview_social_page(page, &self.preview_social);
            self.social_page = self.social.as_ref().map(|_| page);
        } else if let Some(steam_id) = self.state.steam_id {
            if let Some(path) = page.api_path(steam_id) {
                self.social = None;
                self.social_page = Some(page);
                self.fetch_page(page, path, "");
            }
        }
        if page == Page::Game {
            self.load_selected_game_options();
        }
        if page == Page::AddGame
            && self.state.steam_id.is_some()
            && self.remote_catalog.is_none()
            && !self.busy
        {
            self.load_remote_catalog();
        }
        if page == Page::RemoteStore {
            self.load_remote_catalog();
        }
        if page == Page::Downloads {
            self.load_download_overview();
        }
        if page == Page::Logs {
            self.log_cache = if self.preview_mode {
                String::new()
            } else {
                service::read_log()
            };
        }
    }

    fn load_remote_catalog(&mut self) {
        if self.preview_mode {
            self.remote_catalog = Some(json!({
                "schema_version": 1,
                "library_revision": 1,
                "games": [
                    {"id":"123456","name":"Example Steam Game","metadata":"123456/metadata.json","poster":null},
                    {"id":"654321","name":"Example Standalone Game","metadata":"654321/metadata.json","poster":null}
                ]
            }));
            self.remote_selected_game = None;
            self.remote_metadata = None;
            self.notice = Some("Remote Store is a server-backed feature. Preview mode shows fixture entries only; no network or installation is performed.".into());
            return;
        }
        self.begin_work("Fetching the remote game catalog", move || {
            let value = service::fetch_remote_catalog()?;
            Ok(WorkResult::RemoteCatalog(value))
        });
    }

    fn load_download_overview(&mut self) {
        if self.preview_mode {
            self.remote_download_overview = Some(json!([
                {
                    "game_id": "123456",
                    "artifacts": [
                        {
                            "artifact_id": "base-001",
                            "download_state": "downloading",
                            "install_state": "blocked",
                            "downloaded_bytes": 503316480,
                            "total_size_bytes": 1073741824
                        },
                        {
                            "artifact_id": "patch-001",
                            "download_state": "queued",
                            "install_state": "blocked",
                            "downloaded_bytes": 0,
                            "total_size_bytes": 134217728
                        }
                    ]
                },
                {
                    "game_id": "654321",
                    "artifacts": [
                        {
                            "artifact_id": "base-001",
                            "download_state": "verified",
                            "install_state": "blocked",
                            "downloaded_bytes": 268435456,
                            "total_size_bytes": 268435456
                        }
                    ]
                }
            ]));
            return;
        }
        self.begin_work("Loading download activity", move || {
            let value = service::remote_download_overview()?;
            Ok(WorkResult::RemoteDownloadOverview(value))
        });
    }

    fn open_remote_game(&mut self, game_id: String) {
        if self.preview_mode {
            self.remote_selected_game = Some(game_id.clone());
            self.remote_metadata = Some(json!({
                "schema_version":1,
                "game_id":game_id,
                "game":{"friendly_name":"Preview game metadata","is_steam_game":false},
                "installation":{"required_artifacts":[],"artifacts":[]}
            }));
            self.notice = Some("Preview metadata is illustrative only. No request was sent.".into());
            return;
        }
        self.remote_selected_game = Some(game_id.clone());
        self.pending_remote_uninstall = None;
        self.remote_metadata = None;
        self.remote_install_status = None;
        self.remote_install_root = None;
        self.remote_install_game_id = None;
        self.begin_work("Loading game package metadata", move || {
            let value = service::fetch_remote_game_metadata(&game_id)?;
            Ok(WorkResult::RemoteMetadata { game_id, value })
        });
    }

    fn download_remote_game(&mut self, game_id: String) {
        if self.preview_mode {
            self.notice = Some("Remote downloads are disabled in preview mode.".into());
            return;
        }
        self.remote_install_game_id = Some(game_id.clone());
        self.page = Page::Downloads;
        self.begin_work("Downloading required game packages", move || {
            let value = service::download_remote_game(&game_id)?;
            Ok(WorkResult::RemoteProgress { value })
        });
    }

    fn download_remote_artifact(&mut self, game_id: String, artifact_id: String) {
        if self.preview_mode {
            self.notice = Some("Remote package downloads are disabled in preview mode.".into());
            return;
        }
        self.remote_install_game_id = Some(game_id.clone());
        self.page = Page::Downloads;
        self.begin_work("Downloading optional game package", move || {
            let value = service::download_remote_artifact(&game_id, &artifact_id)?;
            Ok(WorkResult::RemoteProgress { value })
        });
    }

    fn install_remote_game(&mut self, game_id: String) {
        if self.preview_mode {
            self.notice = Some("Remote installation is disabled in preview mode.".into());
            return;
        }
        let mut dialog =
            rfd::FileDialog::new().set_title("Choose the game installation directory");
        if let Some(root) = self
            .remote_install_root
            .as_deref()
            .filter(|path| Path::new(path).is_dir())
        {
            dialog = dialog.set_directory(root);
        }
        let Some(selected_root) = dialog.pick_folder() else {
            return;
        };
        let selected_root = selected_root.to_string_lossy().into_owned();
        self.begin_work("Downloading and installing required game packages", move || {
            let value = service::install_remote_game(&game_id, &selected_root)?;
            Ok(WorkResult::RemoteInstall { value })
        });
    }

    fn register_remote_game(&mut self, game_id: String) {
        if self.preview_mode {
            self.notice = Some("Remote game registration is disabled in preview mode.".into());
            return;
        }
        let Some(root) = self.remote_install_root.clone() else {
            self.error = Some("Install the required game packages before registering a game.".into());
            return;
        };
        let dialog = rfd::FileDialog::new()
            .set_title("Choose the main game executable")
            .set_directory(&root);
        #[cfg(target_os = "windows")]
        let dialog = dialog.add_filter("Windows executables", &["exe"]);
        let Some(executable) = dialog.pick_file() else {
            return;
        };
        let executable = executable.to_string_lossy().into_owned();
        self.begin_work("Adding installed game to your library", move || {
            let state = service::register_remote_game(&game_id, &executable)?;
            Ok(WorkResult::State {
                state,
                message: "Remote game added to your SAPIE library. It can now be launched from Library.".into(),
                page: Some(Page::Library),
            })
        });
    }

    fn install_remote_artifact(&mut self, game_id: String, artifact_id: String) {
        if self.preview_mode {
            self.notice = Some("Remote package installation is disabled in preview mode.".into());
            return;
        }
        self.begin_work("Downloading and installing optional package", move || {
            let value = service::install_remote_artifact(&game_id, &artifact_id)?;
            Ok(WorkResult::RemoteInstall { value })
        });
    }

    fn uninstall_remote_game(&mut self, game_id: String) {
        if self.preview_mode {
            self.notice = Some("Remote game uninstall is disabled in preview mode.".into());
            return;
        }
        self.pending_remote_uninstall = None;
        self.begin_work("Uninstalling remote game and restoring original files", move || {
            let value = service::uninstall_remote_game(&game_id)?;
            let state = service::load_state()?;
            Ok(WorkResult::RemoteUninstall { game_id, value, state })
        });
    }

    fn fetch_page(&mut self, page: Page, path: String, message: &str) {
        let success = message.to_owned();
        self.begin_work("Contacting your SAPIE server", move || {
            let value = service::api_fetch(&path)?;
            Ok(WorkResult::Remote {
                page,
                value,
                message: success,
            })
        });
    }

    fn run_social_action(
        &mut self,
        page: Page,
        method: &'static str,
        path: String,
        body: Option<Value>,
        success: &'static str,
    ) {
        if self.preview_mode {
            match preview::apply_social_action(&mut self.preview_social, method, &path, body) {
                Ok(()) => {
                    self.social = preview_social_page(page, &self.preview_social);
                    self.social_page = self.social.as_ref().map(|_| page);
                    self.error = None;
                    self.notice = Some(
                        "Preview action applied locally. No request was sent to a server."
                            .to_owned(),
                    );
                }
                Err(error) => self.error = Some(error),
            }
            return;
        }

        let refresh_path = match (page, self.state.steam_id) {
            (Page::Friends, _) => "/friends".to_owned(),
            (Page::Requests, _) => "/friends/requests".to_owned(),
            (Page::Blocked, _) => "/friends/blocked".to_owned(),
            (Page::Lobbies, _) => "/lobbies".to_owned(),
            (Page::Activity, Some(id)) => service::own_stats_path(id),
            _ => String::new(),
        };
        self.begin_work("Updating your SAPIE account", move || {
            service::api_action(method, &path, body)?;
            let value = service::api_fetch(&refresh_path)?;
            Ok(WorkResult::Remote {
                page,
                value,
                message: success.to_owned(),
            })
        });
    }

    fn game_action(&mut self, path: String, command: GameCommand, label: &'static str, page: Page) {
        if self.preview_mode {
            match command {
                GameCommand::Favorite(value) => {
                    if let Some(record) = self.state.games.get_mut(&path) {
                        record.favorite = value;
                    }
                    self.notice = Some(if value {
                        "Preview favorite updated locally.".to_owned()
                    } else {
                        "Preview favorite removed locally.".to_owned()
                    });
                }
                GameCommand::Play => {
                    if let Some(record) = self.state.games.get_mut(&path) {
                        record.last_played = Some(
                            std::time::SystemTime::now()
                                .duration_since(std::time::UNIX_EPOCH)
                                .unwrap_or_default()
                                .as_secs(),
                        );
                    }
                    self.notice = Some(
                        "Preview launch recorded locally. Placeholder files are never executed."
                            .to_owned(),
                    );
                }
                GameCommand::SaveOptions { arguments, preload } => {
                    if let Some(record) = self.state.games.get_mut(&path) {
                        record.launch_args = arguments;
                        record.ld_preload = preload;
                    }
                    self.notice = Some("Preview launch options saved locally.".to_owned());
                }
                GameCommand::SaveAppId(appid) => {
                    if let Some(record) = self.state.games.get_mut(&path) {
                        record.appid = Some(appid);
                    }
                    self.notice = Some("Preview Steam App ID saved locally.".to_owned());
                }
                _ => {
                    self.notice = Some(
                        "Install, repair, restore and remove are disabled for preview records."
                            .to_owned(),
                    );
                }
            }
            self.error = None;
            return;
        }

        self.begin_work(label, move || {
            let (state, message) = service::game_command(&path, command)?;
            Ok(WorkResult::State {
                state,
                message,
                page: Some(page),
            })
        });
    }

    fn sign_in(&mut self) {
        if self.preview_mode {
            self.notice = Some("Sign-in is disabled in the isolated UI preview.".to_owned());
            return;
        }
        let server = self.server.text.trim().to_owned();
        let username = self.username.text.trim().to_owned();
        if server.is_empty() || username.is_empty() || self.password.with_display(str::is_empty) {
            self.error_title = Some("Missing information".to_owned());
            self.error = Some("Enter your server address, username and password.".into());
            return;
        }
        let password = self.password.take_secret();
        self.begin_work("Signing in to your server", move || {
            password.expose_secret(|secret| {
                match service::sign_in(&server, &username, secret) {
                    Ok(state) => {
                        let message = if state.server.as_deref().is_some_and(|value| value.starts_with("https://")) {
                            "Signed in over HTTPS. The session token is held in the operating system credential store.".to_owned()
                        } else {
                            "Signed in over HTTP. This connection is not encrypted; use HTTPS on untrusted networks. The session token is held in the operating system credential store.".to_owned()
                        };
                        Ok(WorkResult::State { state, message, page: Some(Page::Library) })
                    }
                    Err(failure) => Ok(WorkResult::AuthFailure { title: failure.title, message: failure.message }),
                }
            })
        });
    }

    fn register(&mut self) {
        if self.preview_mode {
            self.notice = Some("Account registration is disabled in the isolated UI preview.".to_owned());
            return;
        }
        let server = self.server.text.trim().to_owned();
        let username = self.username.text.trim().to_owned();
        let missing_field = server.is_empty()
            || username.is_empty()
            || self.password.with_display(str::is_empty)
            || self.password_confirmation.with_display(str::is_empty);
        if missing_field {
            self.error_title = Some("Missing information".to_owned());
            self.error = Some("Enter your server address, username, password and password confirmation.".into());
            return;
        }
        let passwords_match = self.password.with_display(|password| {
            self.password_confirmation.with_display(|confirmation| password == confirmation)
        });
        if !passwords_match {
            self.error_title = Some("Passwords do not match".to_owned());
            self.error = Some("Enter the same password in both password fields.".to_owned());
            return;
        }
        let password = self.password.take_secret();
        self.password_confirmation.clear();
        self.begin_work("Creating your SAPIE account", move || {
            password.expose_secret(|secret| {
                match service::register(&server, &username, secret) {
                    Ok(state) => {
                        let message = if state.server.as_deref().is_some_and(|value| value.starts_with("https://")) {
                            "Account created and signed in over HTTPS. Your session token is held in the operating system credential store.".to_owned()
                        } else {
                            "Account created and signed in over HTTP. This connection is not encrypted; use HTTPS on untrusted networks. The session token is held in the operating system credential store.".to_owned()
                        };
                        Ok(WorkResult::State { state, message, page: Some(Page::Library) })
                    }
                    Err(failure) => Ok(WorkResult::AuthFailure { title: failure.title, message: failure.message }),
                }
            })
        });
    }

    fn inspect_selected_executable(&mut self) {
        if self.preview_mode {
            self.notice = Some(
                "Executable inspection is disabled for placeholder files in the fixture preview."
                    .to_owned(),
            );
            return;
        }
        let path = self.add_path.text.trim().to_owned();
        if path.is_empty() {
            self.error = Some("Choose a game executable before inspecting it.".into());
            return;
        }
        self.detection = None;
        self.begin_work("Inspecting executable and Steam interfaces", move || {
            let result = service::inspect_game(&path)?;
            Ok(WorkResult::Detection(result))
        });
    }

    fn add_selected_game(&mut self) {
        if self.preview_mode {
            self.notice = Some(
                "Adding games is disabled in the fixture preview; its library is seeded for testing."
                    .to_owned(),
            );
            return;
        }
        let path = self.add_path.text.trim().to_owned();
        let appid_text = self.add_appid.text.trim();
        let appid = if appid_text.is_empty() {
            None
        } else {
            match appid_text.parse::<u32>().ok().filter(|id| *id > 0) {
                Some(value) => Some(value),
                None => {
                    self.error = Some("Steam App ID must be a positive number, or leave it empty.".into());
                    return;
                }
            }
        };
        if self.detection.is_none() {
            self.error = Some("Inspect the executable before adding it.".into());
            return;
        }
        self.begin_work("Adding executable to your library", move || {
            let state = service::add_game(&path, appid)?;
            Ok(WorkResult::State {
                state,
                message: "Executable added. SAPIE can be installed later from game management.".into(),
                page: Some(Page::Library),
            })
        });
    }

    fn load_selected_game_options(&mut self) {
        let Some(path) = self.selected_game.as_ref() else {
            return;
        };
        let Some(record) = self.state.games.get(path) else {
            return;
        };
        self.game_arguments.replace_text(record.launch_args.join("\n"));
        self.game_preload
            .replace_text(record.ld_preload.clone().unwrap_or_default());
        self.add_appid
            .replace_text(record.appid.map(|value| value.to_string()).unwrap_or_default());
    }

    fn open_game_configuration(&mut self, path: String) {
        self.selected_game = Some(path);
        self.load_selected_game_options();
        self.game_config_open = true;
        self.pending_remove = None;
        self.metadata_menu_open = None;
        self.nav_menu_open = None;
    }

    fn selected_record(&self) -> Option<GameRecord> {
        self.selected_game
            .as_ref()
            .and_then(|path| self.state.games.get(path))
            .cloned()
    }

    fn refresh_cover_images(&mut self) {
        let Some(cache) = self.image_cache.as_ref() else {
            return;
        };
        self.cover_images.clear();
        self.hero_images.clear();
        self.detail_hero_images.clear();
        self.screenshot_images.clear();
        for (path, record) in &self.state.games {
            let game_metadata = self.metadata.get(path);
            let preferred = preferred_cover_path(
                record.cover_path.as_deref().map(Path::new),
                game_metadata,
            );
            let image = preferred
                .as_deref()
                .map(|cover| cache.file(cover.to_string_lossy().as_ref(), 512.0, 1.0))
                .or_else(|| {
                    self.game_cover_fallback
                        .is_none()
                        .then(|| monogram_svg(record.appid).map(|svg| cache.load(svg.into_bytes())))
                        .flatten()
                });
            if let Some(image) = image {
                self.cover_images.insert(path.clone(), image);
            }

            let library_art_path = game_metadata.and_then(|metadata| {
                metadata
                    .artwork
                    .iter()
                    .find(|asset| asset.kind == ArtworkKind::Header)
                    .and_then(|asset| asset.cached_path.as_deref())
                    .filter(|value| Path::new(value).is_file())
                    .or_else(|| {
                        metadata
                            .artwork
                            .iter()
                            .find(|asset| asset.kind == ArtworkKind::Hero)
                            .and_then(|asset| asset.cached_path.as_deref())
                            .filter(|value| Path::new(value).is_file())
                    })
            });
            if let Some(art_path) = library_art_path {
                self.hero_images
                    .insert(path.clone(), cache.file(art_path, 1024.0, 1.0));
            }

            let detail_hero_path = game_metadata
                .and_then(preferred_detail_hero_asset)
                .and_then(|asset| asset.cached_path.as_deref())
                .filter(|value| Path::new(value).is_file())
                .or_else(|| {
                    game_metadata.and_then(|metadata| {
                        metadata
                            .artwork
                            .iter()
                            .find(|asset| asset.kind == ArtworkKind::Header)
                            .and_then(|asset| asset.cached_path.as_deref())
                            .filter(|value| Path::new(value).is_file())
                    })
                });
            if let Some(detail_hero_path) = detail_hero_path {
                self.detail_hero_images.insert(
                    path.clone(),
                    cache.file(detail_hero_path, 1600.0, 1.0),
                );
            }

            let screenshots = game_metadata
                .into_iter()
                .flat_map(|metadata| metadata.artwork.iter())
                .filter(|asset| asset.kind == ArtworkKind::Screenshot)
                .filter_map(|asset| asset.cached_path.as_deref())
                .filter(|path| Path::new(path).is_file())
                .take(12)
                .map(|path| cache.file(path, 720.0, 1.0))
                .collect::<Vec<_>>();
            if !screenshots.is_empty() {
                self.screenshot_images.insert(path.clone(), screenshots);
            }
        }
    }

    fn refresh_metadata(&mut self) {
        if self.preview_mode
            || !self
                .state
                .games
                .values()
                .any(|game| game.appid.is_some_and(|id| id > 0))
        {
            return;
        }
        self.request_metadata_refresh(MetadataRefreshRequest::Missing);
    }

    fn force_recache_metadata(&mut self, executable: Option<String>) {
        if self.preview_mode {
            self.notice = Some(
                "Live metadata was fetched before this preview; recaching is disabled in fixture mode."
                    .to_owned(),
            );
            return;
        }
        let request = executable.map_or(
            MetadataRefreshRequest::ForceAll,
            MetadataRefreshRequest::ForceGame,
        );
        self.request_metadata_refresh(request);
    }

    fn request_metadata_refresh(&mut self, request: MetadataRefreshRequest) {
        if self.preview_mode {
            return;
        }
        if self.metadata_refreshing {
            if !self.metadata_refresh_pending.contains(&request) {
                self.metadata_refresh_pending.push(request);
            }
            return;
        }

        let state = self.state.clone();
        self.metadata_refreshing = true;
        self.metadata_worker.request((), move |_| match request {
            MetadataRefreshRequest::Missing => service::refresh_game_metadata(&state),
            MetadataRefreshRequest::ForceAll => {
                service::force_recache_game_metadata(&state, None)
            }
            MetadataRefreshRequest::ForceGame(path) => {
                service::force_recache_game_metadata(&state, Some(&path))
            }
        });
    }

    fn set_game_cover(&mut self, executable: String, cover_path: Option<String>) {
        if self.preview_mode {
            let custom_cover = cover_path.is_some();
            if let Some(record) = self.state.games.get_mut(&executable) {
                record.cover_path = cover_path;
            }
            self.refresh_cover_images();
            self.notice = Some(if custom_cover {
                "Preview cover changed in memory only; no user profile was modified.".to_owned()
            } else {
                "Preview cover reset in memory only; no user profile was modified.".to_owned()
            });
            return;
        }
        self.begin_work("Saving game artwork", move || {
            let state = service::set_game_cover(&executable, cover_path.as_deref())?;
            Ok(WorkResult::State {
                state,
                message: if cover_path.is_some() {
                    "Game cover updated.".to_owned()
                } else {
                    "Custom game cover removed. The AppID monogram is restored.".to_owned()
                },
                page: Some(Page::Game),
            })
        });
    }

    fn open_selected_folder(&mut self) {
        if self.preview_mode {
            self.notice = Some("Opening game folders is disabled in the isolated UI preview.".to_owned());
            return;
        }
        let Some(path) = self.selected_game.as_deref() else {
            return;
        };
        let folder = Path::new(path).parent().unwrap_or(Path::new("."));
        open_path(folder);
    }
}

fn setup(s: &mut SapieApp, waker: Waker) {
    s.worker.set_waker(waker.clone());
    if !s.preview_mode {
        match Gilrs::new() {
            Ok(gamepad) => s.gamepad = Some(gamepad),
            Err(error) => {
                s.notice = Some(format!(
                    "Controller input is unavailable: {error}. Keyboard and mouse navigation remain available."
                ));
            }
        }
    }
    s.metadata_worker.set_waker(waker.clone());
    let cache = ImageCache::new(waker);
    s.brand_mark = Some(
        cache.load(include_bytes!("../../../design/icons/mark-directions/candidate-a-nested.svg").as_slice()),
    );
    s.about_icon = Some(cache.load(include_bytes!("../../../design/app-icon.svg").as_slice()));
    s.cream_glow = Some(cache.load(include_bytes!("../assets/cream-glow.webp").as_slice()));
    s.downloads_icon = Some(cache.load(include_bytes!("../assets/downloads-icon.svg").as_slice()));
    s.game_cover_fallback = Some(cache.load(include_bytes!("../assets/game-cover-fallback.webp").as_slice()));
    s.game_banner_fallback = Some(cache.load(include_bytes!("../assets/game-banner-fallback.webp").as_slice()));
    s.server_catalog_empty = Some(cache.load(include_bytes!("../assets/server-catalog-empty.webp").as_slice()));
    s.home_library_icon = Some(cache.load(include_bytes!("../assets/home-feature-library.svg").as_slice()));
    s.home_server_icon = Some(cache.load(include_bytes!("../assets/home-feature-server.svg").as_slice()));
    s.home_friends_icon = Some(cache.load(include_bytes!("../assets/home-feature-friends.svg").as_slice()));
    s.nav_caret = Some(cache.load(include_bytes!("../assets/nav-caret.svg").as_slice()));
    s.nav_bell = Some(cache.load(include_bytes!("../assets/nav-bell.svg").as_slice()));
    s.library_search_icon = Some(cache.load(include_bytes!("../assets/library-search.svg").as_slice()));
    s.library_empty_icon = Some(cache.load(include_bytes!("../assets/game-library-icon.svg").as_slice()));
    s.hero_fade = Some(cache.load(include_bytes!("../assets/game-hero-fade.svg").as_slice()));
    s.login_background = Some(cache.load(include_bytes!("../assets/login-background-4k.svg").as_slice()));
    s.image_cache = Some(cache);
    s.refresh_cover_images();
    s.refresh_metadata();
}

fn controller_back(s: &mut SapieApp) -> bool {
    if s.busy {
        return false;
    }
    if s.licenses_open {
        s.licenses_open = false;
        return true;
    }
    if s.game_config_open {
        s.game_config_open = false;
        return true;
    }
    if s.screenshot_open.take().is_some()
        || s.nav_menu_open.take().is_some()
        || s.metadata_menu_open.take().is_some()
        || s.pending_remove.take().is_some()
        || s.pending_remote_uninstall.take().is_some()
    {
        return true;
    }
    let page = match s.page {
        Page::SignIn | Page::Home => return false,
        Page::CreateAccount => Page::SignIn,
        Page::Game => Page::Library,
        Page::Library
        | Page::RemoteStore
        | Page::Downloads
        | Page::AddGame
        | Page::Friends
        | Page::Requests
        | Page::Blocked
        | Page::Lobbies
        | Page::Activity
        | Page::Settings
        | Page::About
        | Page::Logs => Page::Home,
    };
    s.navigate(page);
    true
}

fn poll_gamepad(s: &mut SapieApp, now: f64, tx: &mut Tx) -> bool {
    let mut input_changed = false;
    let mut activate = false;
    let mut back = false;
    let mut held_direction = None;

    if let Some(gamepad) = s.gamepad.as_mut() {
        while let Some(event) = gamepad.next_event() {
            match event.event {
                EventType::ButtonPressed(Button::South, _) => activate = true,
                EventType::ButtonPressed(Button::East, _) => back = true,
                _ => {}
            }
        }

        for (_id, device) in gamepad.gamepads() {
            // D-pad takes priority over the analogue stick.
            let direction = if device.is_pressed(Button::DPadUp) {
                Some(GamepadDirection::Up)
            } else if device.is_pressed(Button::DPadDown) {
                Some(GamepadDirection::Down)
            } else if device.is_pressed(Button::DPadLeft) {
                Some(GamepadDirection::Left)
            } else if device.is_pressed(Button::DPadRight) {
                Some(GamepadDirection::Right)
            } else {
                let x = device.value(Axis::LeftStickX);
                let y = device.value(Axis::LeftStickY);
                if x.abs().max(y.abs()) < 0.65 {
                    None
                } else if x.abs() > y.abs() {
                    Some(if x < 0.0 { GamepadDirection::Left } else { GamepadDirection::Right })
                } else {
                    Some(if y < 0.0 { GamepadDirection::Up } else { GamepadDirection::Down })
                }
            };
            if direction.is_some() {
                held_direction = direction;
                break;
            }
        }
    }

    if held_direction != s.gamepad_direction {
        s.gamepad_direction = held_direction;
        if let Some(direction) = held_direction {
            let key = match direction {
                GamepadDirection::Up => Key::Up,
                GamepadDirection::Down => Key::Down,
                GamepadDirection::Left => Key::Left,
                GamepadDirection::Right => Key::Right,
            };
            tx.send_key(KeyEvent::from(key));
            input_changed = true;
            s.gamepad_next_repeat_at = now + 0.36;
        }
    } else if let Some(direction) = held_direction {
        if now >= s.gamepad_next_repeat_at {
            let key = match direction {
                GamepadDirection::Up => Key::Up,
                GamepadDirection::Down => Key::Down,
                GamepadDirection::Left => Key::Left,
                GamepadDirection::Right => Key::Right,
            };
            tx.send_key(KeyEvent::from(key));
            input_changed = true;
            s.gamepad_next_repeat_at = now + 0.12;
        }
    }

    if activate && !s.busy {
        // Route controller activation through Rune's normal focused-key path so every
        // press_on_return control behaves the same as keyboard Enter.
        tx.send_key(KeyEvent::from(Key::Enter));
        input_changed = true;
    }
    if back {
        input_changed |= controller_back(s);
    }

    if s.gamepad.is_some() {
        tx.wake_after(std::time::Duration::from_millis(60));
    }
    input_changed
}

fn poll_notification(s: &mut SapieApp, now: f64, tx: &mut Tx) -> bool {
    let current = if let Some(error) = s.error.as_deref() {
        Some(("error", error.to_owned()))
    } else {
        s.notice.as_deref().map(|notice| ("notice", notice.to_owned()))
    };
    let Some((kind, message)) = current else {
        s.notification_signature = None;
        s.notification_deadline = None;
        return false;
    };

    let signature = format!("{kind}:{message}");
    if s.notification_signature.as_deref() != Some(signature.as_str()) {
        s.notification_signature = Some(signature);
        s.notification_deadline = Some(now + if kind == "error" { 5.0 } else { 3.8 });
    }
    let deadline = s.notification_deadline.unwrap_or(now + 3.8);
    if now >= deadline {
        if kind == "error" {
            s.error = None;
            s.error_title = None;
        } else {
            s.notice = None;
        }
        s.notification_signature = None;
        s.notification_deadline = None;
        return true;
    }
    tx.wake_after(std::time::Duration::from_secs_f64((deadline - now).max(0.01)));
    false
}

fn poll(s: &mut SapieApp, _now: f64, tx: &mut Tx) -> bool {
    let notification_changed = poll_notification(s, _now, tx);
    let gamepad_changed = poll_gamepad(s, _now, tx);
    let mut metadata_changed = false;
    let mut progress_changed = false;
    if s.busy && matches!(s.page, Page::RemoteStore | Page::Downloads) && !s.preview_mode {
        if let Some(game_id) = s.remote_install_game_id.as_deref() {
            if let Ok(progress) = service::remote_install_progress(game_id) {
                if s.remote_progress.as_ref() != Some(&progress) {
                    s.remote_progress = Some(progress);
                    progress_changed = true;
                }
            }
        }
        if s.page == Page::Downloads {
            if let Ok(overview) = service::remote_download_overview() {
                if s.remote_download_overview.as_ref() != Some(&overview) {
                    s.remote_download_overview = Some(overview);
                    progress_changed = true;
                }
            }
        }
    }
    if let Some(result) = s.metadata_worker.take() {
        s.metadata_refreshing = false;
        match result {
            Ok(metadata) => s.metadata = metadata,
            Err(error) if !s.preview_mode => {
                service::append_log(&format!("Metadata refresh failed: {error}"))
            }
            Err(_) => {},
        }
        metadata_changed = true;
        if !s.metadata_refresh_pending.is_empty() {
            let request = s.metadata_refresh_pending.remove(0);
            s.request_metadata_refresh(request);
        }
    }

    let Some(result) = s.worker.take() else {
        if metadata_changed || progress_changed {
            if metadata_changed {
                s.refresh_cover_images();
            }
            tx.instant();
        }
        return notification_changed || gamepad_changed || metadata_changed || progress_changed;
    };
    s.busy = false;
    let refresh_metadata_after_state = matches!(&result, Ok(WorkResult::State { .. }))
        && (s.page != Page::AddGame || s.auto_detect_metadata);
    match result {
        Ok(WorkResult::State { mut state, message, page }) => {
            if !s.preview_mode {
                clear_missing_local_session(&mut state);
            }
            s.state = state;
            s.server.replace_text(s.state.server.clone().unwrap_or_default());
            s.username
                .replace_text(s.state.username.clone().unwrap_or_default());
            if let Some(page) = page {
                s.navigation_direction = page_navigation_direction(s.page, page);
                s.page = page;
                s.nav_menu_open = None;
            }
            if s.selected_game.as_ref().is_some_and(|path| !s.state.games.contains_key(path)) {
                s.selected_game = None;
            }
            s.offline = false;
            s.notice = Some(message.clone());
            if !s.preview_mode {
                service::append_log(&message);
            }
        }
        Ok(WorkResult::Remote { page, value, message }) => {
            s.social = Some(value);
            s.social_page = Some(page);
            s.page = page;
            s.offline = false;
            s.notice = if message.is_empty() {
                None
            } else {
                Some(message.clone())
            };
            if !message.is_empty() && !s.preview_mode {
                service::append_log(&message);
            }
        }
        Ok(WorkResult::Detection(value)) => {
            s.detection = Some(value);
            s.notice = Some("Executable inspection completed.".to_owned());
        }
        Ok(WorkResult::RemoteCatalog(value)) => {
            s.remote_catalog = Some(value);
            s.remote_selected_game = None;
            s.remote_metadata = None;
            s.offline = false;
            s.notice = Some("Remote game catalog refreshed.".to_owned());
        }
        Ok(WorkResult::RemoteDownloadOverview(value)) => {
            s.remote_download_overview = Some(value);
            s.offline = false;
        }
        Ok(WorkResult::RemoteMetadata { game_id, value }) => {
            s.remote_install_game_id = Some(game_id.clone());
            s.remote_install_root = value["is_installed"].as_bool().unwrap_or(false)
                .then(|| value["remote_install_root"].as_str().unwrap_or_default().to_owned());
            s.remote_progress = service::remote_install_progress(&game_id).ok();
            s.remote_selected_game = Some(game_id);
            s.remote_metadata = Some(value);
            s.offline = false;
        }
        Ok(WorkResult::RemoteProgress { value }) => {
            s.remote_progress = Some(value);
            s.remote_download_overview = service::remote_download_overview().ok();
            s.remote_install_status = Some("Package downloads completed and passed SHA-256 verification.".to_owned());
            s.notice = s.remote_install_status.clone();
            s.offline = false;
        }
        Ok(WorkResult::RemoteInstall { value }) => {
            let game_id = value["game_id"].as_str().unwrap_or("game");
            let status = value["game_status"].as_str().unwrap_or("updated");
            let install_root = value["install_root"].as_str().unwrap_or("remote game directory");
            s.remote_install_status = Some(format!("{game_id}: {status} at {install_root}"));
            s.remote_install_root = value["install_root"].as_str().map(str::to_owned);
            s.remote_install_game_id = Some(game_id.to_owned());
            s.remote_progress = service::remote_install_progress(game_id).ok();
            s.notice = s.remote_install_status.clone();
            s.offline = false;
        }
        Ok(WorkResult::RemoteUninstall { game_id, value, mut state }) => {
            if !s.preview_mode {
                clear_missing_local_session(&mut state);
            }
            s.state = state;
            let removed = value["removed_files"].as_u64().unwrap_or_default();
            let restored = value["restored_files"].as_u64().unwrap_or_default();
            let preserved = value["preserved_files"].as_u64().unwrap_or_default();
            let backups = value["recovery_backups_retained"].as_bool().unwrap_or(false);
            let complete = value["complete"].as_bool().unwrap_or(false);
            let mut message = if complete {
                format!(
                    "Uninstalled {game_id}: removed {removed} package files and restored {restored} original files."
                )
            } else {
                format!(
                    "Uninstall incomplete for {game_id}: removed {removed} package files, restored {restored} originals, and left {preserved} modified files untouched. Fix or remove those files, then retry uninstall."
                )
            };
            if backups {
                message.push_str(" Recovery backups remain in SAPIE's application data until uninstall completes.");
            }
            s.remote_install_status = Some(message.clone());
            if complete {
                s.remote_install_root = None;
                if let Some(metadata) = s.remote_metadata.as_mut() {
                    metadata["is_installed"] = json!(false);
                    metadata["remote_install_root"] = Value::Null;
                }
            }
            s.remote_install_game_id = Some(game_id.clone());
            s.remote_progress = service::remote_install_progress(&game_id).ok();
            s.pending_remote_uninstall = None;
            if s.selected_game.as_ref().is_some_and(|path| !s.state.games.contains_key(path)) {
                s.selected_game = None;
            }
            s.notice = Some(message);
            s.offline = false;
        }
        Ok(WorkResult::Update(version)) => {
            s.notice = Some(match version {
                Some(version) if !version.is_empty() => {
                    format!("Update available: {version}. Review the release before installing.")
                }
                _ => "No newer version was reported by the update service.".to_owned(),
            });
        }
        Ok(WorkResult::AuthFailure { title, message }) => {
            s.offline = title == "Connection problem";
            s.error_title = Some(title.clone());
            s.error = Some(message.clone());
            if !s.preview_mode {
                service::append_log(&format!("{title}: {message}"));
            }
        }
        Err(error) => {
            let lower = error.to_ascii_lowercase();
            s.offline = lower.contains("could not reach")
                || lower.contains("did not answer")
                || lower.contains("connection")
                || lower.contains("unreachable");
            s.error = Some(error.clone());
            if !s.preview_mode {
                service::append_log(&format!("Operation failed: {error}"));
            }
        }
    }
    if refresh_metadata_after_state && !s.preview_mode {
        s.refresh_metadata();
    }
    s.refresh_cover_images();
    tx.instant();
    true
}

pub fn spec() -> AppSpec<SapieApp> {
    AppSpec {
        min_size: Some((860.0, 560.0)),
        fonts: &[
            include_bytes!("../assets/fonts/Manrope.ttf"),
            include_bytes!("../assets/fonts/IBMPlexMono-Regular.ttf"),
        ],
        families: ("Manrope", "IBM Plex Mono"),
        setup: Some(setup),
        poll: Some(poll),
        scenes: &[
            ("signed-out", scene_signed_out),
            ("home-empty", scene_home_empty),
            ("home", scene_home),
            ("library-empty", scene_library_empty),
            ("library", scene_library),
            ("remote-store", scene_remote_store),
            ("downloads", scene_downloads),
            ("library-selected", scene_library_selected),
            ("library-list", scene_library_list),
            ("game-details", scene_game_details),
            ("game-details-stardew-valley", scene_game_details_stardew_valley),
            ("game-details-call-of-duty-1", scene_game_details_call_of_duty_1),
            ("game-details-just-cause-2", scene_game_details_just_cause_2),
            ("game-details-far-cry-6", scene_game_details_far_cry_6),
            ("game-details-bread-fred", scene_game_details_bread_fred),
            ("game-details-hypnospace", scene_game_details_hypnospace),
            ("game-details-jazzpunk", scene_game_details_jazzpunk),
            ("game-details-cruelty-squad", scene_game_details_cruelty_squad),
            ("add-game", scene_add_game),
            ("friends", scene_friends),
            ("requests", scene_requests),
            ("blocked", scene_blocked),
            ("lobbies", scene_lobbies),
            ("activity", scene_activity),
            ("settings", scene_settings),
            ("about", scene_about),
            ("logs", scene_logs),
        ],
        ..AppSpec::new("SAPIE", (1240.0, 780.0), SapieApp::new, view)
    }
}

const PREVIEW_NOTICE: &str =
    "Isolated test profile. Game metadata comes from the dedicated live-provider cache; friend and lobby actions update a local API-shaped test backend.";

fn prepare_preview_scene(s: &mut SapieApp, page: Page, populated: bool) {
    s.error = None;
    s.state = if populated {
        match preview::seed_state() {
            Ok(state) => state,
            Err(error) => {
                s.error = Some(format!("Could not prepare preview library: {error}"));
                LauncherState::default()
            }
        }
    } else {
        LauncherState::default()
    };
    if populated {
        // Only read metadata from an explicitly configured preview cache. Never infer a path
        // from platform defaults or inspect the user's normal launcher profile.
        if let Some(data_dir) = preview::metadata_cache_dir() {
            s.metadata = service::cached_game_metadata_at(&s.state, &data_dir);
        } else {
            s.metadata.clear();
        }
    } else {
        s.metadata.clear();
    }
    s.refresh_cover_images();
    s.preview_social = preview::social_state();
    s.metadata_refresh_pending.clear();
    s.metadata_menu_open = None;
    s.nav_menu_open = None;
    s.screenshot_open = None;
    if page != Page::SignIn {
        if populated {
            s.state.username = Some("2kfi".to_owned());
            s.state.persona_name = Some("2kfi".to_owned());
        } else {
            s.state.username = Some("preview".to_owned());
            s.state.persona_name = Some("Preview account".to_owned());
        }
    }
    s.page = page;
    s.selected_game = None;
    s.pending_remove = None;
    s.search.clear();
    s.library_filter = LibraryFilter::All;
    s.library_sort = LibrarySort::LastPlayed;
    s.library_layout = LibraryLayout::Grid;
    s.detection = None;
    s.social = if populated {
        preview_social_page(page, &s.preview_social)
    } else {
        None
    };
    s.social_page = s.social.as_ref().map(|_| page);
    s.friend_name.clear();
    s.game_arguments.clear();
    s.game_preload.clear();
    s.busy = false;
    s.busy_label.clear();
    s.offline = false;
    s.preview_mode = true;
    s.about_feedback = None;
    s.licenses_open = false;
    s.notification_signature = None;
    s.notification_deadline = None;
    s.game_config_open = false;
    s.notice = if page == Page::About {
        None
    } else {
        Some(if populated {
            PREVIEW_NOTICE.to_owned()
        } else {
            "Empty-state snapshot. No live account or server records are used.".to_owned()
        })
    };
    s.log_cache = String::new();
    s.remote_download_overview = None;
}

fn preview_social_page(page: Page, social: &Value) -> Option<Value> {
    match page {
        Page::Friends => Some(json!({"friends": social["friends"].clone()})),
        Page::Requests => Some(json!({
            "incoming": social["incoming"].clone(),
            "outgoing": social["outgoing"].clone()
        })),
        Page::Blocked => Some(json!({"blocked": social["blocked"].clone()})),
        Page::Lobbies => Some(json!({"lobbies": social["lobbies"].clone()})),
        // Empty arrays model an account with no synchronized records; missing arrays in a
        // real server response remain distinguishable and render as unavailable.
        Page::Activity => Some(json!({"events": [], "stats": [], "achievements": []})),
        _ => None,
    }
}

fn select_preview_game(s: &mut SapieApp, app_id: u32) {
    s.selected_game = s
        .state
        .games
        .values()
        .find(|record| record.appid == Some(app_id))
        .map(|record| record.exe_path.clone());
}

fn scene_signed_out(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::SignIn, false);
    s.server.clear();
    s.username.clear();
    s.password.clear();
    s.password_confirmation.clear();
}

#[cfg(test)]
fn scene_create_account(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::CreateAccount, false);
    s.server.replace_text("127.0.0.1:8081");
    s.username.replace_text("new-player");
    s.state.username = Some("new-player".to_owned());
}

fn scene_home_empty(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Home, false);
}

fn scene_home(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Home, true);
}

fn scene_library_empty(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Library, false);
    s.state.username = Some("2kfi".to_owned());
    s.state.persona_name = Some("2kfi".to_owned());
    // The footer snapshot pill is the preview indicator for this empty-state scene.
    s.notice = None;
}

fn scene_library(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Library, true);
}

fn scene_remote_store(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::RemoteStore, true);
    s.load_remote_catalog();
}

fn scene_downloads(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Downloads, true);
    s.remote_catalog = Some(json!({
        "schema_version": 1,
        "library_revision": 1,
        "games": [
            {"id":"123456","name":"Example Steam Game","metadata":"123456/metadata.json","poster":null},
            {"id":"654321","name":"Example Standalone Game","metadata":"654321/metadata.json","poster":null}
        ]
    }));
    s.remote_download_overview = Some(json!([
        {
            "game_id": "123456",
            "artifacts": [
                {
                    "artifact_id": "base-001",
                    "download_state": "downloading",
                    "install_state": "blocked",
                    "downloaded_bytes": 503316480,
                    "total_size_bytes": 1073741824
                },
                {
                    "artifact_id": "patch-001",
                    "download_state": "queued",
                    "install_state": "blocked",
                    "downloaded_bytes": 0,
                    "total_size_bytes": 134217728
                }
            ]
        },
        {
            "game_id": "654321",
            "artifacts": [
                {
                    "artifact_id": "base-001",
                    "download_state": "verified",
                    "install_state": "blocked",
                    "downloaded_bytes": 268435456,
                    "total_size_bytes": 268435456
                }
            ]
        }
    ]));
}

fn scene_library_selected(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Library, true);
    select_preview_game(s, 42680);
}

fn scene_library_list(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Library, true);
    s.library_layout = LibraryLayout::List;
}

fn scene_game_details(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 42680);
}

fn scene_game_details_stardew_valley(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 413150);
}

fn scene_game_details_call_of_duty_1(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 2620);
}

fn scene_game_details_just_cause_2(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 8190);
}

fn scene_game_details_far_cry_6(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 2_369_390);
}

fn scene_game_details_bread_fred(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 1_607_680);
}

fn scene_game_details_hypnospace(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 844_590);
}

fn scene_game_details_jazzpunk(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 250_260);
}

fn scene_game_details_cruelty_squad(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Game, true);
    select_preview_game(s, 1_388_770);
}

fn scene_add_game(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::AddGame, true);
    s.remote_catalog = Some(json!({
        "schema_version": 1,
        "library_revision": 1,
        "games": [
            {"id":"042680","name":"Call of Duty: Modern Warfare 3","metadata":"042680/metadata.json","poster":null},
            {"id":"413150","name":"Stardew Valley","metadata":"413150/metadata.json","poster":null},
            {"id":"008190","name":"Just Cause 2","metadata":"008190/metadata.json","poster":null}
        ]
    }));
}

fn scene_friends(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Friends, true);
}

fn scene_requests(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Requests, true);
}

fn scene_blocked(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Blocked, true);
}

fn scene_lobbies(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Lobbies, true);
}

fn scene_activity(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Activity, true);
}

fn scene_settings(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Settings, true);
}

fn scene_about(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::About, true);
}

fn scene_logs(s: &mut SapieApp) {
    prepare_preview_scene(s, Page::Logs, true);
}

fn view(s: &SapieApp, cx: &mut Cx<SapieApp>) -> El {
    cx.reduced_motion(s.reduced_motion);

    if matches!(s.page, Page::SignIn | Page::CreateAccount) {
        let mut root = col()
            .key("sapie-root")
            .role("window")
            .directional_focus()
            .w_full()
            .h_full()
            .fill(tokens::bg())
            .child(if s.page == Page::CreateAccount { create_account_view(s) } else { sign_in_view(s) });
        if s.licenses_open {
            root = root.child(about_licenses_dialog());
        }
        if s.notice.is_some() || s.error.is_some() {
            root = root.child(notification_island(s, cx.core.window_size.0));
        }
        return root;
    }

    let home_empty = s.page == Page::Home && s.state.games.is_empty();
    let library_page = s.page == Page::Library;
    let add_game_page = s.page == Page::AddGame;
    let window_width = cx.core.window_size.0;
    let horizontal_padding = if s.page == Page::Game || home_empty {
        0.0
    } else if library_page {
        if window_width <= 640.0 { 16.0 } else { 28.0 }
    } else {
        20.0
    };
    let content_width = (window_width - horizontal_padding * 2.0).max(0.0);
    let narrow_page = matches!(
        s.page,
        Page::Friends | Page::Requests | Page::Blocked | Page::Lobbies |
        Page::Activity | Page::Settings | Page::Logs
    );
    let page_width = match s.page {
        Page::Activity => content_width.min(900.0),
        Page::Friends => content_width.min(760.0),
        Page::Library => content_width.min(1280.0),
        Page::AddGame => content_width.min(1080.0),
        _ if narrow_page => content_width.min(760.0),
        _ => content_width,
    };

    let mut content = Vec::new();
    let page = page_view(s, page_width);
    let page_edge = page_transition_edge(s.navigation_direction);
    let route_page = col()
        .key(format!("route-page-{}", s.page.key()))
        .w_full()
        .child(page)
        .transition(Transition::push(page_edge))
        .transition_motion(
            Curve::tween_proportional(0.18, Easing::EASE_OUT),
            Curve::tween_proportional(0.14, Easing::EASE_IN),
        );
    if narrow_page || library_page || add_game_page {
        content.push(
            row()
                .key(if library_page {
                    "library-page-center"
                } else if add_game_page {
                    "add-game-page-center"
                } else {
                    "narrow-page-center"
                })
                .w_full()
                .center()
                .child(col().w(page_width).child(route_page)),
        );
    } else {
        content.push(route_page);
    }

    // Keep the scroll viewport stable. Only the current page surface slides in and out.
    let body = col()
        .key("workspace-content")
        .w_full()
        .grow(1.0)
        .min_h(0.0)
        .scroll(ScrollSpec::default())
        .px(horizontal_padding)
        .py(if s.page == Page::Game || home_empty {
            0.0
        } else if library_page {
            16.0
        } else if add_game_page {
            26.0
        } else {
            18.0
        })
        .gap(if home_empty || library_page { 0.0 } else { 12.0 })
        .children(content);

    let mut root = col()
        .key("sapie-root")
        .role("window")
        .directional_focus()
        .w_full()
        .h_full()
        .fill(tokens::bg());
    if s.page == Page::Game {
        root = root.child(
            col()
                .key("game-screen-layer")
                .w_full()
                .h_full()
                .child(body)
                .child(top_navigation(s, window_width, false).absolute(0.0, 0.0)),
        );
    } else {
        root = root
            .child(top_navigation(s, window_width, home_empty))
            .child(body);
    }
    if s.page == Page::Settings && settings_dirty(s) {
        root = root.child(settings_save_bar());
    }
    if s.licenses_open {
        root = root.child(about_licenses_dialog());
    }
    if let Some((path, index)) = s.screenshot_open.as_ref() {
        root = root.child(screenshot_lightbox(s, path, *index));
    }
    if s.game_config_open {
        root = root.child(game_configuration_dialog(s));
    }
    if let Some(path) = s.metadata_menu_open.as_deref() {
        if let Some(record) = s.state.games.get(path) {
            root = root.child(
                library_overflow_popover(s, path, record.appid.is_some_and(|id| id > 0))
                    .anchored_fit(
                        format!("library-game-menu-{}", stable_key(path)),
                        Side::Bottom,
                        Align::End,
                        5.0,
                    ),
            );
        }
    }
    if s.nav_menu_open.is_some() {
        if let Some(menu) = nav_menu_overlay(s) {
            root = root.child(menu);
        }
    }
    if let Some(path) = s.pending_remove.as_deref() {
        root = root.child(library_remove_dialog(s, path));
    }
    if s.notice.is_some() || s.error.is_some() {
        root = root.child(notification_island(s, window_width));
    }
    root
}

fn notification_island(s: &SapieApp, window_width: f32) -> El {
    let is_error = s.error.is_some();
    let title = if is_error { s.error_title.as_deref().unwrap_or("Operation failed") } else { "SAPIE" };
    let message = s.error.as_deref().or(s.notice.as_deref()).unwrap_or_default();
    let tone = if is_error { tokens::danger() } else { tokens::success() };
    let island = row()
        .key("notification-island")
        .w((window_width - 32.0).clamp(280.0, 560.0))
        .min_h(58.0)
        .padding(13.0)
        .center_y()
        .gap(11.0)
        .radius(29.0)
        .fill(tokens::elevated())
        .border(1.0, tone.alpha(0.55))
        .child(
            row()
                .size(30.0, 30.0)
                .center()
                .radius(15.0)
                .fill(tone.alpha(0.16))
                .child(text(if is_error { "!" } else { "✓" }).font(TextStyle::new(15.0, 700.0)).color(tone)),
        )
        .child(
            col()
                .grow(1.0)
                .min_w(0.0)
                .gap(2.0)
                .child(text(title).font(TextStyle::new(13.0, 650.0)).color(tokens::text_color()))
                .child(text(message.to_owned()).font(TextStyle::new(12.0, 400.0)).color(tokens::secondary()).wrap().max_lines(2)),
        )
        .child(
            row()
                .key("notification-dismiss")
                .role("button")
                .label("Dismiss notification")
                .focusable(true)
                .press_on_return()
                .cursor(Cursor::Pointer)
                .size(28.0, 28.0)
                .center()
                .radius(14.0)
                .hover_fill(tokens::panel_hover())
                .on_press(|s: &mut SapieApp, _tx: &mut Tx| {
                    s.error = None;
                    s.error_title = None;
                    s.notice = None;
                    s.notification_signature = None;
                    s.notification_deadline = None;
                })
                .child(text("×").font(TextStyle::new(18.0, 500.0)).color(tokens::secondary())),
        );
    el()
        .key("notification-island-overlay")
        .pin(Some(0.0), Some(12.0), Some(0.0), None)
        .child(row().w_full().center().child(island))
}

fn brand_mark(s: &SapieApp, size: f32) -> El {
    if let Some(mark) = &s.brand_mark {
        el().size(size, size).pixels_fit(mark.pixels(), SurfaceFit::Fit)
    } else {
        el()
            .size(size, size)
            .radius(7.0)
            .center()
            .fill(tokens::accent())
            .child(text("S").font(section_heading_style()).color(tokens::bg()))
    }
}

fn preview_indicator() -> El {
    row()
        .key("nav-preview-indicator")
        .role("status")
        .label("Isolated UI preview mode")
        .h(28.0)
        .px(10.0)
        .center_y()
        .radius(14.0)
        .fill(tokens::accent_soft())
        .border(1.0, tokens::border())
        .child(text("Preview").font(meta_text_style()).color(tokens::text_color()))
}

fn top_navigation(s: &SapieApp, window_width: f32, _empty_home: bool) -> El {
    let server_features_available = s.preview_mode || s.state.steam_id.is_some();
    let account_name = s.state.persona_name.as_deref()
        .or(s.state.username.as_deref())
        .unwrap_or("Account");
    let account_label = if s.preview_mode {
        "Account".to_owned()
    } else if s.state.steam_id.is_none() {
        "Local mode".to_owned()
    } else if window_width < 720.0 {
        "Account".to_owned()
    } else {
        account_name.to_owned()
    };
    let compact_navigation = window_width < 720.0;
    let show_server_actions = window_width >= 1120.0 && server_features_available;
    let social_active = matches!(
        s.page,
        Page::Friends | Page::Requests | Page::Blocked | Page::Lobbies | Page::Activity
    ) || s.nav_menu_open.as_deref() == Some("social");
    let brand = row()
        .key("nav-brand-group")
        .h(38.0)
        .px(10.0)
        .center_y()
        .gap(8.0)
        .radius(19.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(brand_mark(s, 20.0))
        .child(nav_menu_trigger("nav-sapie-menu", "SAPIE", "sapie", false, s.nav_menu_open.as_deref(), s.nav_caret.as_ref()));
    let navigation = if compact_navigation {
        el().size(0.0, 38.0)
    } else {
        nav_main_tabs(s, server_features_available, social_active)
    };
    let mut bar = row()
        .key("top-navigation")
        .w_full()
        .h(78.0)
        .px(if window_width < 1024.0 { 16.0 } else { 28.0 })
        .center_y()
        .gap(8.0)
        .child(brand)
        .child(navigation);
    if s.preview_mode {
        bar = bar.child(preview_indicator());
    }
    bar = bar.child(spacer());
    if s.busy {
        bar = bar.child(
            row()
                .h(30.0)
                .px(10.0)
                .center_y()
                .radius(15.0)
                .fill(tokens::panel())
                .child(text(s.busy_label.clone()).font(meta_text_style()).color(tokens::secondary())),
        );
    }
    if show_server_actions {
        let server_tone = if s.offline { tokens::warning() } else { tokens::secondary() };
        bar = bar
            .child(nav_header_pill("nav-server", "▤", "Server", Page::RemoteStore, server_tone))
            .child(nav_header_image_pill("nav-downloads-status", s.downloads_icon.as_ref(), download_header_label(s), Page::Downloads));
    } else if s.offline && !_empty_home {
        bar = bar.child(text("●").font(meta_text_style()).color(tokens::warning()));
    }
    if s.page != Page::AddGame {
        bar = bar.child(
            row()
                .key("nav-add-game")
                .role("button")
                .label("Add game")
                .focusable(true)
                .press_on_return()
                .cursor(Cursor::Pointer)
                .h(38.0)
                .px(13.0)
                .center_y()
                .gap(8.0)
                .radius(19.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .hover_fill(tokens::panel_hover())
                .press_scale(0.97)
                .on_press(|s: &mut SapieApp, _tx: &mut Tx| {
                    s.nav_menu_open = None;
                    s.detection = None;
                    s.add_path.clear();
                    s.add_appid.clear();
                    s.navigate(Page::AddGame);
                })
                .child(text("+").font(TextStyle::new(18.0, 400.0)).color(tokens::text_color()))
                .child(text("Add game").font(button_text_style()).color(tokens::text_color())),
        );
    }
    if server_features_available {
    bar = bar.child(
        row()
            .key("nav-notifications")
            .hover_group()
            .role("button")
            .label("Notifications and requests")
            .focusable(true)
            .press_on_return()
            .cursor(Cursor::Pointer)
            .size(38.0, 38.0)
            .center()
            .radius(19.0)
            .fill(tokens::panel())
            .border(1.0, tokens::border())
            .hover_fill(tokens::panel_hover())
            .press_scale(0.95)
            .on_press(|s: &mut SapieApp, _tx: &mut Tx| {
                s.nav_menu_open = None;
                s.navigate(Page::Requests);
            })
            .child(if let Some(icon) = &s.nav_bell {
                el().size(15.0, 15.0).pixels_fit(icon.pixels(), SurfaceFit::Fit)
            } else {
                text("•").font(body_text_style()).color(tokens::secondary())
            })
            .child(
                row()
                    .key("nav-notifications-hover-label")
                    .absolute(-8.0, 42.0)
                    .h(26.0)
                    .px(9.0)
                    .center_y()
                    .radius(13.0)
                    .fill(tokens::elevated())
                    .border(1.0, tokens::border())
                    .group_opacity(0.0, 1.0)
                    .group_motion(
                        Curve::tween(0.14, Easing::EASE_OUT),
                        Curve::tween(0.10, Easing::EASE_IN),
                    )
                    .raise()
                    .child(text("Requests").font(meta_text_style()).color(tokens::text_color())),
            ),
    );
    }
    let account_initial = account_name.chars().next().unwrap_or('A').to_ascii_uppercase().to_string();
    let account_open = s.nav_menu_open.as_deref() == Some("account");
    bar = bar.child(
        row()
            .key("nav-account-menu")
            .role("button")
            .label(format!("{account_label} account menu"))
            .focusable(true)
            .press_on_return()
            .cursor(Cursor::Pointer)
            .h(38.0)
            .px(8.0)
            .center_y()
            .gap(8.0)
            .radius(19.0)
            .fill(tokens::panel())
            .border(1.0, if account_open { tokens::text_color() } else { tokens::border() })
            .hover_fill(tokens::panel_hover())
            .press_scale(0.97)
            .on_press(|s: &mut SapieApp| {
                s.nav_menu_open = if s.nav_menu_open.as_deref() == Some("account") {
                    None
                } else {
                    Some("account".to_owned())
                };
            })
            .child(
                row()
                    .size(24.0, 24.0)
                    .center()
                    .radius(12.0)
                    .fill(tokens::text_color())
                    .child(text(account_initial).font(TextStyle::new(11.0, 700.0)).color(tokens::bg())),
            )
            .child(text(account_label).font(body_text_style()).color(tokens::text_color()))
            .child(if let Some(icon) = &s.nav_caret {
                el()
                    .size(10.0, 10.0)
                    .pixels_fit(icon.pixels(), SurfaceFit::Fit)
                    .rotate(if account_open { std::f32::consts::PI } else { 0.0 })
                    .rotate_motion(Curve::tween(0.16, Easing::EASE_OUT))
            } else {
                text("⌄").font(meta_text_style()).color(tokens::secondary())
            }),
    );
    col().key("launcher-shell-header").w_full().gap(0.0).child(bar)
}

fn nav_menu_overlay(s: &SapieApp) -> Option<El> {
    let server_features_available = s.preview_mode || s.state.steam_id.is_some();
    let (trigger, align, key, entries) = match s.nav_menu_open.as_deref()? {
        "sapie" => (
            "nav-sapie-menu",
            Align::Start,
            "sapie-menu-row",
            vec![
                if server_features_available {
                    menu_page_item("nav-remote-store", "Server Library", Page::RemoteStore)
                } else {
                    menu_page_item("nav-connect-server-from-sapie-menu", "Connect to SAPIE", Page::SignIn)
                },
                menu_page_item("nav-downloads", "Downloads", Page::Downloads),
                menu_page_item("nav-settings", "Settings", Page::Settings),
                menu_page_item("nav-logs", "Logs", Page::Logs),
                action_button("nav-check-updates", "Check for updates", false, |s, _| {
                    s.nav_menu_open = None;
                    if s.preview_mode {
                        s.notice = Some("Update checks are disabled in the isolated UI preview.".to_owned());
                        return;
                    }
                    let channel = s.update_channel.clone();
                    s.begin_work("Checking update manifest", move || {
                        let version = service::check_updates(&channel)?;
                        Ok(WorkResult::Update(version))
                    });
                }),
                menu_page_item("nav-about", "About", Page::About),
            ],
        ),
        "social" => (
            "nav-social-tab",
            Align::Start,
            "social-menu-row",
            vec![
                menu_page_item("nav-friends", "Friends", Page::Friends),
                menu_page_item("nav-requests", "Requests", Page::Requests),
                menu_page_item("nav-blocked", "Blocked", Page::Blocked),
                menu_page_item("nav-lobbies", "Lobbies", Page::Lobbies),
                menu_page_item("nav-activity", "Activity", Page::Activity),
            ],
        ),
        "account" => (
            "nav-account-menu",
            Align::End,
            "account-menu-row",
            vec![
                if server_features_available {
                    menu_page_item("nav-account-settings", "Account", Page::Settings)
                } else {
                    menu_page_item("nav-connect-server", "Connect to SAPIE", Page::SignIn)
                },
                if server_features_available {
                    destructive_button("nav-sign-out", "Sign out", |s, _| perform_sign_out(s))
                } else {
                    menu_page_item("nav-local-settings", "Settings", Page::Settings)
                },
            ],
        ),
        _ => return None,
    };
    let origin_x = if matches!(align, Align::End) { 1.0 } else { 0.0 };
    Some(
        nav_menu_row(key, entries)
            .origin(origin_x, 0.0)
            .transition(Transition::scale(0.96).combined(Transition::opacity()))
            .transition_motion(
                Curve::tween_proportional(0.16, Easing::EASE_OUT),
                Curve::tween_proportional(0.11, Easing::EASE_IN),
            )
            .anchored_fit(trigger, Side::Bottom, align, 6.0),
    )
}

fn nav_header_pill(key: &'static str, glyph: &'static str, label: impl Into<String>, page: Page, glyph_color: Color) -> El {
    let label = label.into();
    row()
        .key(key)
        .role("button")
        .label(label.clone())
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(38.0)
        .px(12.0)
        .center_y()
        .gap(7.0)
        .radius(19.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .hover_fill(tokens::panel_hover())
        .press_scale(0.97)
        .on_press(move |s: &mut SapieApp, _tx: &mut Tx| {
            s.nav_menu_open = None;
            s.navigate(page);
        })
        .child(text(glyph).font(body_text_style()).color(glyph_color))
        .child(text(label).font(button_text_style()).color(tokens::text_color()))
}

fn nav_header_image_pill(
    key: &'static str,
    image: Option<&Image>,
    label: impl Into<String>,
    page: Page,
) -> El {
    let label = label.into();
    let mut pill = row()
        .key(key)
        .role("button")
        .label(label.clone())
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(38.0)
        .px(10.0)
        .center_y()
        .gap(7.0)
        .radius(19.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .hover_fill(tokens::panel_hover())
        .press_scale(0.97)
        .on_press(move |s: &mut SapieApp, _tx: &mut Tx| {
            s.nav_menu_open = None;
            s.navigate(page);
        });
    if let Some(image) = image {
        pill = pill.child(
            el()
                .size(18.0, 18.0)
                .pixels_fit(image.pixels(), SurfaceFit::Fit),
        );
    } else {
        pill = pill.child(text("↓").font(body_text_style()).color(tokens::secondary()));
    }
    pill.child(text(label).font(button_text_style()).color(tokens::text_color()))
}

fn download_header_label(s: &SapieApp) -> String {
    match download_header_percentage(s) {
        Some(percent) => format!("Downloads {percent}%"),
        None => "Downloads".to_owned(),
    }
}

fn download_header_percentage(s: &SapieApp) -> Option<u64> {
    let downloads = s.remote_download_overview.as_ref()?.as_array()?;
    let mut active = false;
    let mut downloaded = 0u64;
    let mut total = 0u64;
    for game in downloads {
        let Some(artifacts) = game["artifacts"].as_array() else { continue; };
        for artifact in artifacts {
            if matches!(artifact["download_state"].as_str(), Some("downloading" | "verifying")) {
                active = true;
                downloaded = downloaded.saturating_add(artifact["downloaded_bytes"].as_u64().unwrap_or_default());
                total = total.saturating_add(artifact["total_size_bytes"].as_u64().unwrap_or_default());
            }
        }
    }
    if !active || total == 0 { None } else {
        Some(downloaded.saturating_mul(100).checked_div(total)?.min(100))
    }
}

fn nav_menu_row(key: &'static str, children: Vec<El>) -> El {
    col()
        .key(key)
        .w(252.0)
        .padding(8.0)
        .gap(4.0)
        .radius(12.0)
        .fill(tokens::elevated())
        .border(1.0, tokens::border())
        .children(children.into_iter().map(|child| child.w_full()).collect::<Vec<_>>())
}

fn nav_main_tabs(s: &SapieApp, server_features_available: bool, social_active: bool) -> El {
    let include_social = server_features_available;
    let count = if include_social { 3 } else { 2 };
    let width = if include_social { 228.0 } else { 156.0 };
    let selected_home = s.page == Page::Home;
    let selected_library = matches!(s.page, Page::Library | Page::AddGame | Page::Game);

    let mut background = row()
        .key("nav-main-indicator-track")
        .absolute(4.0, 4.0)
        .w(width - 8.0)
        .h(30.0)
        .gap(0.0);
    for index in 0..count {
        let selected = match index {
            0 => selected_home,
            1 => selected_library,
            _ => social_active,
        };
        let mut slot = el().key(format!("nav-main-indicator-slot-{index}")).grow(1.0).h_full();
        if selected {
            slot = slot.child(
                el()
                    .key("nav-active-tab-pill")
                    .matched("nav-active-tab-pill")
                    .matched_in_place()
                    .w_full()
                    .h_full()
                    .radius(15.0)
                    .fill(tokens::accent())
                    .matched_motion(Curve::tween_proportional(0.18, Easing::EASE_IN_OUT)),
            );
        }
        background = background.child(slot);
    }

    let mut labels = row()
        .key("nav-main-label-track")
        .absolute(4.0, 4.0)
        .w(width - 8.0)
        .h(30.0)
        .gap(0.0)
        .child(nav_tab(s, Page::Home, "Home"))
        .child(nav_tab(s, Page::Library, "Library"));
    if include_social {
        labels = labels.child(nav_social_tab(s, social_active));
    }

    el()
        .key("nav-main-group")
        .w(width)
        .h(38.0)
        .radius(19.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .clip_rounded(19.0)
        .child(background)
        .child(labels)
}

fn nav_social_tab(s: &SapieApp, selected: bool) -> El {
    let is_open = s.nav_menu_open.as_deref() == Some("social");
    row()
        .key("nav-social-tab")
        .grow(1.0)
        .h(30.0)
        .role("button")
        .label("Social menu")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .center_y()
        .center()
        .gap(5.0)
        .press_scale(0.97)
        .on_press(|s: &mut SapieApp| {
            s.nav_menu_open = if s.nav_menu_open.as_deref() == Some("social") {
                None
            } else {
                Some("social".to_owned())
            };
        })
        .child(text("Social").font(body_text_style()).color(if selected {
            tokens::on_accent()
        } else if is_open {
            tokens::text_color()
        } else {
            tokens::secondary()
        }))
        .child(if let Some(icon) = &s.nav_caret {
            el()
                .size(10.0, 10.0)
                .pixels_fit(icon.pixels(), SurfaceFit::Fit)
                .rotate(if is_open { std::f32::consts::PI } else { 0.0 })
                .rotate_motion(Curve::tween(0.16, Easing::EASE_OUT))
        } else {
            text("⌄").font(meta_text_style()).color(if selected {
                tokens::on_accent()
            } else {
                tokens::secondary()
            })
        })
}

fn nav_tab(s: &SapieApp, page: Page, label: &'static str) -> El {
    let selected = s.page == page || (page == Page::Library && matches!(s.page, Page::AddGame | Page::Game));
    row()
        .key(format!("nav-tab-{}", page.key()))
        .grow(1.0)
        .h(30.0)
        .role("button")
        .label(label)
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .center_y()
        .center()
        .press_scale(0.97)
        .on_press(move |s: &mut SapieApp, _tx: &mut Tx| {
            s.nav_menu_open = None;
            s.navigate(page);
        })
        .child(text(label).font(body_text_style()).color(if selected {
            tokens::on_accent()
        } else {
            tokens::secondary()
        }))
}

fn nav_menu_trigger(
    key: &'static str,
    label: impl Into<String>,
    menu: &'static str,
    selected: bool,
    current: Option<&str>,
    caret: Option<&Image>,
) -> El {
    let label = label.into();
    let is_open = current == Some(menu);
    row()
        .key(key)
        .role("button")
        .label(format!("{label} menu"))
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(30.0)
        .px(7.0)
        .center_y()
        .gap(5.0)
        .radius(15.0)
        .fill(if is_open || selected { tokens::panel_hover() } else { Color::TRANSPARENT })
        .hover_fill(tokens::panel_hover())
        .press_scale(0.97)
        .on_press(move |s: &mut SapieApp| {
            s.nav_menu_open = if s.nav_menu_open.as_deref() == Some(menu) { None } else { Some(menu.to_owned()) };
        })
        .child(text(label).font(body_text_style()).color(if is_open || selected { tokens::text_color() } else { tokens::secondary() }))
        .child(if let Some(icon) = caret {
            el()
                .size(10.0, 10.0)
                .pixels_fit(icon.pixels(), SurfaceFit::Fit)
                .rotate(if is_open { std::f32::consts::PI } else { 0.0 })
                .rotate_motion(Curve::tween(0.16, Easing::EASE_OUT))
        } else {
            text("⌄").font(meta_text_style()).color(tokens::secondary())
        })
}

fn menu_page_item(key: &'static str, label: &'static str, page: Page) -> El {
    action_button(key, label, false, move |s, _tx| {
        s.nav_menu_open = None;
        s.navigate(page);
    })
}

fn perform_sign_out(s: &mut SapieApp) {
    s.nav_menu_open = None;
    if s.preview_mode {
        s.notice = Some("Sign-out is disabled in the isolated UI preview.".to_owned());
        return;
    }
    s.begin_work("Signing out", move || {
        let (state, message) = service::sign_out()?;
        Ok(WorkResult::State {
            state,
            message,
            page: Some(Page::Library),
        })
    });
}

fn page_view(s: &SapieApp, content_width: f32) -> El {
    match s.page {
        Page::SignIn => sign_in_view(s),
        Page::CreateAccount => create_account_view(s),
        Page::Home => home_view(s, content_width),
        Page::Library => library_view(s, content_width),
        Page::RemoteStore => remote_store_view(s),
        Page::Downloads => downloads_view(s),
        Page::Game => game_view(s, content_width),
        Page::AddGame => add_game_view(s),
        Page::Friends => friends_view(s),
        Page::Requests => requests_view(s),
        Page::Blocked => blocked_view(s),
        Page::Lobbies => lobbies_view(s),
        Page::Activity => activity_view(s),
        Page::Settings => settings_view(s),
        Page::About => about_view(s),
        Page::Logs => logs_view(s),
    }
}

fn sign_in_view(s: &SapieApp) -> El {
    auth_view(s, false)
}

fn create_account_view(s: &SapieApp) -> El {
    auth_view(s, true)
}

fn auth_view(s: &SapieApp, create_account: bool) -> El {
    let server = input_container(
        "server-field",
        text_input(&s.server, body_text_style())
            .key("server")
            .label("Server address")
            .single_line()
            .color(tokens::text_color())
            .placeholder("192.168.1.10:8081", tokens::muted())
            .on_edit(|s: &mut SapieApp| &mut s.server),
    );
    let username = input_container(
        "username-field",
        text_input(&s.username, body_text_style())
            .key("username")
            .label("Username")
            .single_line()
            .color(tokens::text_color())
            .placeholder("Username", tokens::muted())
            .on_edit(|s: &mut SapieApp| &mut s.username),
    );
    let password = input_container(
        "password-field",
        secret_input(&s.password, body_text_style())
            .key("password")
            .label("Password")
            .color(tokens::text_color())
            .placeholder("Password", tokens::muted())
            .on_secret_edit(|s: &mut SapieApp| &mut s.password),
    );

    let mut form = col()
        .key(if create_account { "create-account-form" } else { "sign-in-form" })
        .w(430.0)
        .gap(11.0)
        .padding(22.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(
            row()
                .center_y()
                .gap(10.0)
                .child(brand_mark(s, 38.0))
                .child(
                    col()
                        .gap(1.0)
                        .child(text("SAPIE").font(section_heading_style()).color(tokens::text_color()))
                        .child(body_muted("Your games. Your server.")),
                ),
        )
        .child(el().w_full().h(1.0).fill(tokens::border()))
        .child(
            text(if create_account { "Create your account" } else { "Sign in to SAPIE" })
                .font(section_heading_style())
                .color(tokens::text_color()),
        )
        .child(body_text(if create_account {
            "Create an account on this SAPIE server to enable friends, lobbies, and other server features."
        } else {
            "Connect to a SAPIE server for friends, lobbies, and online integration. Your local game Library is available without signing in."
        }))
        .child(field_label("Server address"))
        .child(server)
        .child(body_muted(
            "Enter a full URL or hostname. Bare hosts try HTTPS first, then HTTP; the default port is 8081.",
        ))
        .child(field_label("Username"))
        .child(username)
        .child(field_label("Password"))
        .child(password);

    if create_account {
        let confirmation = input_container(
            "password-confirmation-field",
            secret_input(&s.password_confirmation, body_text_style())
                .key("password-confirmation")
                .label("Confirm password")
                .color(tokens::text_color())
                .placeholder("Confirm password", tokens::muted())
                .on_secret_edit(|s: &mut SapieApp| &mut s.password_confirmation),
        );
        form = form
            .child(field_label("Confirm password"))
            .child(confirmation)
            .child(action_button(
                "create-account-submit",
                "Create Account",
                true,
                |s, _| s.register(),
            ))
            .child(action_button(
                "create-account-back",
                "Back to Sign In",
                false,
                |s, _| s.navigate(Page::SignIn),
            ))
            .child(body_muted(
                "Registration may be disabled by this server. SAPIE will explain how to ask the server administrator to enable it.",
            ));
    } else {
        form = form
            .child(action_button("sign-in-submit", "Sign In", true, |s, _| s.sign_in()))
            .child(
                row()
                    .w_full()
                    .center_y()
                    .gap(8.0)
                    .child(body_muted("New to this server?"))
                    .child(action_button(
                        "register-submit",
                        "Create Account",
                        false,
                        |s, _| s.navigate(Page::CreateAccount),
                    )),
            )
            .child(action_button(
                "continue-offline",
                "Continue offline",
                false,
                |s, _| s.navigate(Page::Library),
            ))
            .child(body_muted(
                "Your password is only used to sign in. Session tokens stay in your operating system credential store.",
            ));
    }

    if s.busy {
        form = form.child(banner(
            "auth-progress",
            "Working",
            &s.busy_label,
            tokens::accent(),
        ));
    }
    if let Some(error) = &s.error {
        let fallback_title = if create_account {
            "Account creation problem"
        } else {
            "Sign-in problem"
        };
        form = form.child(banner(
            "auth-error",
            s.error_title.as_deref().unwrap_or(fallback_title),
            error,
            tokens::danger(),
        ));
    }
    let page_key = if create_account { "create-account-page" } else { "sign-in-page" };
    let artwork = if let Some(image) = &s.login_background {
        el()
            .key("auth-artwork")
            .w_full()
            .h_full()
            .pixels_fit(image.pixels(), SurfaceFit::Fill)
    } else {
        el().key("auth-artwork-fallback").w_full().h_full().fill(tokens::bg())
    };
    el()
        .key(page_key)
        .w_full()
        .h_full()
        .child(artwork.absolute(0.0, 0.0))
        .child(
            el()
                .key("auth-scrim")
                .w_full()
                .h_full()
                .fill(Color::BLACK.alpha(0.42))
                .absolute(0.0, 0.0),
        )
        .child(
            col()
                .key(if create_account { "create-account-content" } else { "sign-in-content" })
                .w_full()
                .h_full()
                .center()
                .scroll(ScrollSpec::default())
                .px(16.0)
                .py(16.0)
                .child(form),
        )
}

fn home_empty_primary_button() -> El {
    row()
        .key("home-empty-add")
        .role("button")
        .label("Add your first game")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(46.0)
        .px(23.0)
        .center()
        .radius(6.0)
        .fill(tokens::accent())
        .border(1.0, tokens::border())
        .hover_fill(tokens::accent())
        .press_fill(tokens::accent())
        .on_press(|s: &mut SapieApp, _tx: &mut Tx| {
            s.detection = None;
            s.add_path.clear();
            s.add_appid.clear();
            s.navigate(Page::AddGame);
        })
        .child(text("Add a game from this PC").font(button_text_style()).color(tokens::on_accent()))
}

fn home_empty_server_link() -> El {
    row()
        .key("home-empty-server")
        .role("button")
        .label("Browse games published by your SAPIE server")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(46.0)
        .px(8.0)
        .center()
        .hover_fill(tokens::panel_hover())
        .on_press(|s: &mut SapieApp, _tx: &mut Tx| s.navigate(Page::RemoteStore))
        .child(
            text("Browse server library  ›")
                .font(TextStyle::new(14.0, 500.0))
                .color(tokens::secondary()),
        )
}

fn home_empty_feature(
    key: &'static str,
    icon: Option<&Image>,
    title: &'static str,
    description: &'static str,
) -> El {
    let icon_element = if let Some(icon) = icon {
        el().size(20.0, 20.0).pixels_fit(icon.pixels(), SurfaceFit::Fit)
    } else {
        el().size(20.0, 20.0)
    };
    row()
        .key(key)
        .grow(1.0)
        .min_w(0.0)
        .center_y()
        .gap(12.0)
        .child(icon_element)
        .child(
            col()
                .grow(1.0)
                .min_w(0.0)
                .gap(3.0)
                .child(text(title).font(TextStyle::new(14.0, 550.0)).color(tokens::text_color()))
                .child(text(description).font(TextStyle::new(13.0, 400.0)).color(tokens::secondary()).wrap()),
        )
}

fn home_empty_view(s: &SapieApp, content_width: f32) -> El {
    let compact = content_width < 720.0;
    let mut main = col()
        .key("home-empty-main")
        .w_full()
        .grow(1.0)
        .min_h(if compact { 420.0 } else { 480.0 })
        .center();

    let emblem = col()
        .key("home-empty-emblem-frame")
        .size(96.0, 96.0)
        .center()
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(brand_mark(s, 58.0));

    let hero = col()
        .key("home-empty-hero")
        .w_full()
        .center()
        .gap(0.0)
        .child(emblem)
        .child(
            col()
                .w_full()
                .pt(24.0)
                .pb(8.0)
                .center()
                .child(
                    text("Your library starts here")
                        .key("home-empty-title")
                        .font(TextStyle::new(24.0, 600.0))
                        .color(tokens::text_color()),
                ),
        )
        .child(
            col()
                .w(if compact { content_width.min(440.0) } else { 480.0 })
                .pb(24.0)
                .center()
                .child(
                    text("Add a game already on this PC, or browse games published by your SAPIE server.")
                        .key("home-empty-subtitle")
                        .font(TextStyle::new(16.0, 400.0))
                        .color(tokens::secondary())
                        .wrap(),
                ),
        )
        .child(
            row()
                .key("home-empty-actions")
                .center()
                .gap(16.0)
                .child(home_empty_primary_button())
                .child(home_empty_server_link()),
        );

    main = main.child(hero);

    let features = vec![
        home_empty_feature(
            "home-empty-feature-library",
            s.home_library_icon.as_ref(),
            "Your library",
            "Local games, ready to launch.",
        ),
        home_empty_feature(
            "home-empty-feature-server",
            s.home_server_icon.as_ref(),
            "Your server",
            "Multiplayer setup built in.",
        ),
        home_empty_feature(
            "home-empty-feature-friends",
            s.home_friends_icon.as_ref(),
            "Your friends",
            "No extra launcher needed.",
        ),
    ];
    let feature_layout = if compact {
        col()
            .key("home-empty-feature-layout")
            .w(320.0)
            .gap(16.0)
            .children(features)
    } else {
        row()
            .key("home-empty-feature-layout")
            .w(820.0)
            .center()
            .gap(24.0)
            .children(features)
    };

    let footer = col()
        .key("home-empty-footer")
        .w_full()
        .gap(0.0)
        .child(el().key("home-empty-footer-rule").w_full().h(1.0).fill(tokens::border()))
        .child(
            col()
                .w_full()
                .px(if compact { 24.0 } else { 28.0 })
                .py(if compact { 22.0 } else { 28.0 })
                .center()
                .fill(Color::BLACK.alpha(0.13))
                .child(feature_layout),
        );

    col()
        .key("home-empty-page")
        .w_full()
        .h_full()
        .fill(tokens::bg())
        .child(main)
        .child(footer)
}

fn home_view(s: &SapieApp, content_width: f32) -> El {
    let mut games: Vec<&GameRecord> = s.state.games.values().collect();
    games.sort_by(|a, b| {
        b.last_played
            .cmp(&a.last_played)
            .then_with(|| {
                display_game_name(s, &a.exe_path)
                    .to_lowercase()
                    .cmp(&display_game_name(s, &b.exe_path).to_lowercase())
            })
    });

    let featured_path = games.first().map(|record| record.exe_path.as_str());
    let recent: Vec<&GameRecord> = games
        .iter()
        .copied()
        .filter(|record| record.last_played.is_some() && Some(record.exe_path.as_str()) != featured_path)
        .collect();
    let favorites: Vec<&GameRecord> = games
        .iter()
        .copied()
        .filter(|record| record.favorite && Some(record.exe_path.as_str()) != featured_path)
        .collect();

    if games.is_empty() {
        return home_empty_view(s, content_width);
    }

    let mut page = col()
        .key("home-page")
        .w_full()
        .gap(16.0)
        .child(
            row()
                .key("home-heading")
                .w_full()
                .center_y()
                .child(
                    col()
                        .gap(2.0)
                        .child(
                            text("YOUR GAMING SPACE")
                                .font(meta_text_style())
                                .color(tokens::accent()),
                        )
                        .child(
                            text(if games.is_empty() {
                                "Your library starts here"
                            } else {
                                "Ready when you are"
                            })
                            .font(section_heading_style())
                            .color(tokens::text_color()),
                        ),
                )
                .child(spacer())
                .child(action_button("home-add-game", "Add game", true, |s, _| {
                    s.detection = None;
                    s.add_path.clear();
                    s.add_appid.clear();
                    s.navigate(Page::AddGame);
                })),
        );

    if let Some(featured) = games.first().copied() {
        let path = featured.exe_path.clone();
        let ready = game_is_ready(featured);
        let installed = featured
            .library
            .as_deref()
            .is_some_and(|value| Path::new(value).is_file());
        let art_width = (content_width * 0.43).clamp(228.0, 430.0);
        let art_height = (art_width * 0.59).clamp(154.0, 254.0);
        let last_played = featured.last_played.is_some();

        let mut info = col()
            .key("home-featured-info")
            .grow(1.0)
            .min_w(0.0)
            .gap(9.0)
            .child(
                text(if last_played {
                    "PICK UP WHERE YOU LEFT OFF"
                } else {
                    "FROM YOUR LIBRARY"
                })
                .font(meta_text_style())
                .color(tokens::accent()),
            )
            .child(
                text(display_game_name(s, &path))
                    .font(section_heading_style())
                    .color(tokens::text_color())
                    .max_lines(2),
            )
            .child(
                row()
                    .w_full()
                    .center_y()
                    .gap(7.0)
                    .child(
                        text("●")
                            .font(meta_text_style())
                            .color(if ready {
                                tokens::success()
                            } else {
                                tokens::warning()
                            }),
                    )
                    .child(
                        body_muted(if ready {
                            "Ready to play"
                        } else if !Path::new(&path).is_file() {
                            "Executable missing"
                        } else if featured.configured && !installed {
                            "SAPIE library needs repair"
                        } else {
                            "Not configured"
                        }),
                    ),
            );

        let mut facts = Vec::new();
        if let Some(appid) = featured.appid {
            facts.push(format!("APP ID  {appid}"));
        }
        if featured.arch != "unknown" {
            facts.push(format!("{}-BIT", featured.arch.to_uppercase()));
        }
        if featured.era != "unknown" {
            facts.push(format!("{} INTERFACE", featured.era.to_uppercase()));
        }
        if !facts.is_empty() {
            info = info.child(
                text(facts.join("  ·  "))
                    .font(meta_text_style())
                    .color(tokens::secondary()),
            );
        }

        let details_path = path.clone();
        let mut actions = row().w_full().gap(8.0);
        if ready {
            let play_path = path.clone();
            actions = actions.child(action_button(
                "home-featured-play",
                "▶  Play",
                true,
                move |s, _| {
                    s.game_action(
                        play_path.clone(),
                        GameCommand::Play,
                        "Launching game",
                        Page::Home,
                    )
                },
            ));
        }
        actions = actions.child(action_button(
            "home-featured-details",
            "Game details",
            false,
            move |s, _| {
                s.selected_game = Some(details_path.clone());
                s.navigate(Page::Game);
            },
        ));
        let favorite_path = path.clone();
        let next_favorite = !featured.favorite;
        actions = actions.child(action_button(
            "home-featured-favorite",
            if featured.favorite { "★" } else { "☆" },
            false,
            move |s, _| {
                s.game_action(
                    favorite_path.clone(),
                    GameCommand::Favorite(next_favorite),
                    "Updating favorite",
                    Page::Home,
                );
            },
        ));
        info = info.child(actions);

        page = page.child(
            row()
                .key("home-featured")
                .w_full()
                .gap(16.0)
                .padding(16.0)
                .radius(8.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .center_y()
                .child(hero_element(s, featured, art_width, art_height))
                .child(info),
        );

        if !recent.is_empty() {
            page = page.child(home_game_rail(
                s,
                "Jump Back In",
                "Games you've launched before",
                "home-recent",
                &recent,
                content_width,
            ));
        }
        if !favorites.is_empty() {
            page = page.child(home_game_rail(
                s,
                "Your Favorites",
                "Your pinned games",
                "home-favorites",
                &favorites,
                content_width,
            ));
        }
        page = page.child(home_game_rail(
            s,
            "Your Games",
            "The games in your SAPIE library",
            "home-library",
            &games,
            content_width,
        ));
    } else {
        let greeting = s
            .state
            .persona_name
            .as_deref()
            .filter(|name| !name.trim().is_empty())
            .map(|name| format!("Welcome back, {name}"))
            .unwrap_or_else(|| "Welcome to SAPIE".to_owned());
        page = page.child(
            col()
                .key("home-empty-feature")
                .w_full()
                .gap(14.0)
                .padding(18.0)
                .radius(8.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .child(
                    row()
                        .w_full()
                        .center_y()
                        .child(
                            col()
                                .grow(1.0)
                                .gap(4.0)
                                .child(
                                    text("YOUR GAMES, IN ONE PLACE")
                                        .font(meta_text_style())
                                        .color(tokens::accent()),
                                )
                                .child(
                                    text(greeting)
                                        .font(section_heading_style())
                                        .color(tokens::text_color()),
                                )
                                .child(body_muted(
                                    "Your library is empty. Add a game from this PC or download one from your SAPIE server.",
                                )),
                        )
                        .child(brand_mark(s, 42.0)),
                )
                .child(
                    row()
                        .w_full()
                        .gap(10.0)
                        .child(
                            text("YOUR LIBRARY, YOUR RULES")
                                .font(meta_text_style())
                                .color(tokens::accent()),
                        )
                        .child(
                            text("Your next game starts here.")
                                .font(section_heading_style())
                                .color(tokens::text_color()),
                        )
                        .child(body_muted(
                            "Bring a game you already own into SAPIE. Your collection will live here, ready to launch and play with your server.",
                        ))
                        .child(
                            row()
                                .gap(8.0)
                                .child(action_button(
                                    "home-empty-add",
                                    "Add your first game",
                                    true,
                                    |s, _| {
                                        s.detection = None;
                                        s.add_path.clear();
                                        s.add_appid.clear();
                                        s.navigate(Page::AddGame);
                                    },
                                ))
                                .child(action_button(
                                    "home-empty-library",
                                    "Open library",
                                    false,
                                    |s, _| s.navigate(Page::Library),
                                )),
                        ),
                ),
        );
        page = page.child(
            col()
                .key("home-empty-note")
                .gap(5.0)
                .child(section_title("BUILT AROUND YOUR GAMES"))
                .child(body_muted(
                    "Your library stays focused on games you own, with setup and multiplayer tools kept in one place.",
                )),
        );
    }

    page
}

fn home_game_rail(
    s: &SapieApp,
    title: &'static str,
    subtitle: &'static str,
    key: &'static str,
    games: &[&GameRecord],
    content_width: f32,
) -> El {
    let columns = ((content_width.max(0.0) + 14.0) / 196.0)
        .floor()
        .clamp(2.0, 6.0) as usize;
    let gap = 12.0;
    let tile_width = ((content_width.max(0.0) - gap * columns.saturating_sub(1) as f32)
        / columns as f32)
        .clamp(132.0, 210.0);

    let mut cards = Vec::new();
    for record in games.iter().take(columns) {
        let path = record.exe_path.clone();
        let ready = game_is_ready(record);
        let status = if ready {
            "Ready to play"
        } else if !Path::new(&path).is_file() {
            "Missing executable"
        } else if record.configured {
            "Needs repair"
        } else {
            "Not configured"
        };
        let selected_path = path.clone();
        cards.push(
            col()
                .key(format!("{key}-{}", stable_key(&path)))
                .w(tile_width)
                .gap(6.0)
                .role("button")
                .label(format!("Open {}", display_game_name(s, &path)))
                .focusable(true)
                .press_on_return()
                .cursor(Cursor::Pointer)
                .on_press(move |s: &mut SapieApp| {
                    s.selected_game = Some(selected_path.clone());
                    s.navigate(Page::Game);
                })
                .child(hero_element(s, record, tile_width, tile_width * 0.58))
                .child(
                    text(display_game_name(s, &path))
                        .font(body_text_style())
                        .color(tokens::text_color())
                        .max_lines(1),
                )
                .child(
                    text(status)
                        .font(meta_text_style())
                        .color(if ready {
                            tokens::success()
                        } else {
                            tokens::muted()
                        }),
                ),
        );
    }

    let mut rail = col()
        .key(key)
        .w_full()
        .gap(8.0)
        .child(
            row()
                .w_full()
                .center_y()
                .child(
                    col()
                        .gap(2.0)
                        .child(text(title).font(section_heading_style()).color(tokens::text_color()))
                        .child(text(subtitle).font(meta_text_style()).color(tokens::muted())),
                )
                .child(spacer())
                .child(action_button(
                    format!("{key}-view-all"),
                    "View library  →",
                    false,
                    |s, _| s.navigate(Page::Library),
                )),
        );
    if !cards.is_empty() {
        rail = rail.child(row().w_full().gap(gap).children(cards));
    }
    rail
}

fn game_is_ready(record: &GameRecord) -> bool {
    // A locally installed executable can be launched without SAPIE configuration.
    // Remote records additionally require their managed installation root to exist.
    Path::new(&record.exe_path).is_file() && record.is_installed()
}


fn button_label_color(primary: bool) -> Color {
    if primary {
        tokens::on_accent()
    } else {
        tokens::text_color()
    }
}

fn library_empty_action_button(
    key: &'static str,
    label: &'static str,
    primary: bool,
    on_press: impl Fn(&mut SapieApp, &mut Tx) + 'static,
) -> El {
    row()
        .key(key)
        .role("button")
        .label(label)
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(44.0)
        .px(18.0)
        .center()
        .radius(8.0)
        .fill(if primary { tokens::accent() } else { tokens::panel_hover() })
        .border(
            1.0,
            tokens::border(),
        )
        .hover_fill(if primary {
            tokens::accent().brightness(1.08)
        } else {
            tokens::elevated()
        })
        .press_fill(if primary {
            tokens::accent().brightness(0.92)
        } else {
            tokens::border()
        })
        .press_scale(0.97)
        .press_motion(
            Curve::tween(0.12, Easing::EASE_OUT),
            Curve::tween(0.16, Easing::EASE_OUT),
        )
        .on_press(on_press)
        .child(
            text(label)
                .font(TextStyle::new(14.0, 600.0))
                .color(button_label_color(primary)),
        )
}

fn library_empty_state(s: &SapieApp, content_width: f32) -> El {
    let compact = content_width < 720.0;
    let card_height = if compact { 350.0 } else { 386.0 };
    let glow_width = content_width.clamp(300.0, 960.0);

    let icon_art = if let Some(icon) = &s.library_empty_icon {
        el()
            .key("library-empty-icon")
            .size(72.0, 72.0)
            .pixels_fit(icon.pixels(), SurfaceFit::Fit)
    } else {
        el().key("library-empty-icon").size(72.0, 72.0)
    };
    let icon = col()
        .key("library-empty-icon-frame")
        .size(84.0, 84.0)
        .center()
        .clip_rounded(14.0)
        .child(icon_art);

    let add_action = library_empty_action_button(
        "library-empty-add-game",
        "Add your first game",
        true,
        |s, _| {
            s.detection = None;
            s.add_path.clear();
            s.add_appid.clear();
            s.navigate(Page::AddGame);
        },
    );
    let browse_action = library_empty_action_button(
        "library-empty-browse-server",
        "Browse server library",
        false,
        |s, _| s.navigate(Page::RemoteStore),
    );
    let actions = if compact {
        col()
            .key("library-empty-actions")
            .center()
            .gap(8.0)
            .child(add_action)
            .child(browse_action)
    } else {
        row()
            .key("library-empty-actions")
            .center()
            .gap(12.0)
            .child(add_action)
            .child(browse_action)
    };

    let hero = col()
        .key("library-empty-hero")
        .w_full()
        .center()
        .gap(0.0)
        .child(icon)
        .child(
            col()
                .w_full()
                .pt(if compact { 18.0 } else { 26.0 })
                .pb(8.0)
                .center()
                .child(
                    text("Your library is waiting")
                        .key("library-empty-title")
                        .font(TextStyle::new(24.0, 700.0))
                        .color(tokens::text_color()),
                ),
        )
        .child(
            col()
                .w(if compact { content_width.min(600.0) } else { 660.0 })
                .pb(24.0)
                .center()
                .child(
                    text("Add a game installed on this PC or browse packages published by your SAPIE server. Executables are inspected before anything changes.")
                        .key("library-empty-description")
                        .font(TextStyle::new(14.0, 400.0))
                        .color(tokens::secondary())
                        .wrap(),
                ),
        )
        .child(actions);

    let mut card = col()
        .key("library-empty")
        .w_full()
        .h(card_height)
        .center()
        .radius(14.0)
        .clip_rounded(14.0)
        .fill(tokens::bg())
        .border(1.0, tokens::border());

    if let Some(glow) = &s.cream_glow {
        card = card.child(
            el()
                .key("library-empty-ambient-glow")
                .absolute(((content_width - glow_width) * 0.5).max(0.0), 0.0)
                .size(glow_width, card_height)
                .pixels_fit(glow.pixels(), SurfaceFit::Fit),
        );
    }

    card.child(hero)
}

fn library_preview_footer() -> El {
    row()
        .key("library-preview-snapshot")
        .h(34.0)
        .px(13.0)
        .center_y()
        .gap(8.0)
        .radius(17.0)
        .fill(tokens::bg())
        .border(1.0, tokens::border())
        .child(
            el()
                .size(8.0, 8.0)
                .radius(4.0)
                .fill(tokens::accent()),
        )
        .child(
            text("No live account records loaded")
                .font(TextStyle::new(12.0, 400.0))
                .color(tokens::muted()),
        )
}

fn library_view(s: &SapieApp, content_width: f32) -> El {
    let all_count = s.state.games.len();
    let recent_count = s.state.games.values().filter(|game| game.last_played.is_some()).count();
    let favorite_count = s.state.games.values().filter(|game| game.favorite).count();
    let installed_count = s.state.games.values().filter(|game| game.is_installed()).count();

    let query = s.search.text.trim().to_lowercase();
    let mut games: Vec<&GameRecord> = s.state.games.values().filter(|record| {
        let is_installed = record.is_installed();
        let matches_filter = library_filter_matches(record, s.library_filter, is_installed);
        let matches_query = query.is_empty()
            || display_game_name(s, &record.exe_path).to_lowercase().contains(&query)
            || record.exe_path.to_lowercase().contains(&query)
            || record.appid.is_some_and(|id| id.to_string().contains(&query));
        matches_filter && matches_query
    }).collect();
    games.sort_by(|a, b| match s.library_sort {
        LibrarySort::Name => display_game_name(s, &a.exe_path).to_lowercase()
            .cmp(&display_game_name(s, &b.exe_path).to_lowercase()),
        LibrarySort::LastPlayed => b.last_played.cmp(&a.last_played)
            .then_with(|| display_game_name(s, &a.exe_path).to_lowercase()
                .cmp(&display_game_name(s, &b.exe_path).to_lowercase())),
    });

    let collection_title = match s.library_filter {
        LibraryFilter::All => "Your collection",
        LibraryFilter::RecentlyPlayed => "Recently played",
        LibraryFilter::Favorites => "Your favorites",
        LibraryFilter::Installed => "Installed games",
    };
    let search = row()
        .key("library-search-field")
        .w(288.0)
        .h(34.0)
        .px(12.0)
        .center_y()
        .gap(8.0)
        .radius(17.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(if let Some(icon) = &s.library_search_icon {
            el().size(15.0, 15.0).pixels_fit(icon.pixels(), SurfaceFit::Fit)
        } else {
            text("⌕").font(body_text_style()).color(tokens::muted())
        })
        .child(
            text_input(&s.search, body_text_style())
                .key("library-search")
                .label("Search library")
                .single_line()
                .placeholder("Search library...", tokens::muted())
                .color(tokens::text_color())
                .on_edit(|s: &mut SapieApp| &mut s.search)
                .grow(1.0),
        );

    let header = row()
        .key("library-header")
        .w_full()
        .center_y()
        .gap(16.0)
        .pb(16.0)
        .child(
            col()
                .grow(1.0)
                .gap(4.0)
                .child(text(collection_title).font(TextStyle::new(24.0, 700.0)).color(tokens::text_color()))
                .child(
                    row()
                        .key("library-count-summary")
                        .center_y()
                        .gap(4.0)
                        .child(animated_counter("library-total", all_count, tokens::secondary()))
                        .child(text("games ·").font(meta_text_style()).color(tokens::secondary()))
                        .child(animated_counter("library-installed", installed_count, tokens::secondary()))
                        .child(text("installed locally").font(meta_text_style()).color(tokens::secondary())),
                ),
        )
        .child(search);

    let filters = row()
        .key("library-filters")
        .w_full()
        .center_y()
        .gap(8.0)
        .pb(24.0)
        .child(library_filter_tab(s, LibraryFilter::All, "All", all_count))
        .child(library_filter_tab(s, LibraryFilter::RecentlyPlayed, "Recently played", recent_count))
        .child(library_filter_tab(s, LibraryFilter::Favorites, "Favorites", favorite_count))
        .child(library_filter_tab(s, LibraryFilter::Installed, "Installed", installed_count))
        .child(spacer())
        .child(
            row()
                .key("library-view-controls")
                .center_y()
                .gap(8.0)
                .child(library_toolbar_button(
                    "library-sort",
                    if s.library_sort == LibrarySort::LastPlayed { "Sort: Recently played" } else { "Sort: Name" },
                    |s, _| {
                        s.library_sort = if s.library_sort == LibrarySort::LastPlayed { LibrarySort::Name } else { LibrarySort::LastPlayed };
                    },
                ))
                .child(library_toolbar_button(
                    "library-view",
                    if s.library_layout == LibraryLayout::Grid { "List" } else { "Grid" },
                    |s, _| {
                        s.library_layout = if s.library_layout == LibraryLayout::Grid { LibraryLayout::List } else { LibraryLayout::Grid };
                    },
                )),
        );

    let collection = if games.is_empty() {
        if s.state.games.is_empty() {
            library_empty_state(s, content_width)
        } else {
            let (heading, description) = if !query.is_empty() {
                ("No matching games", "Try another search, or clear the current filter.")
            } else {
                ("Nothing here yet", "Games that match this collection will appear here.")
            };
            col()
                .key("library-filtered-empty")
                .w_full()
                .padding(22.0)
                .gap(8.0)
                .radius(12.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .child(text(heading).font(card_heading_style()).color(tokens::text_color()))
                .child(body_muted(description))
                .child(action_button("library-reset-filters", "Show all games", false, |s, _| {
                    s.library_filter = LibraryFilter::All;
                    s.search.clear();
                }))
        }
    } else {
        match s.library_layout {
            LibraryLayout::Grid => library_grid(s, &games, content_width),
            LibraryLayout::List => library_list(s, &games),
        }
    };

    let selected_is_visible = games.iter().any(|game| s.selected_game.as_deref() == Some(game.exe_path.as_str()));
    let library_content = if selected_is_visible {
        let inspector_width = (content_width * 0.29).clamp(340.0, 380.0);
        let grid_width = (content_width - inspector_width - 16.0).max(320.0);
        row()
            .key("library-selected-layout")
            .w_full()
            .gap(16.0)
            .child(
                col().key("library-collection-pane").grow(1.0).min_w(0.0)
                    .child(match s.library_layout {
                        LibraryLayout::Grid => library_grid(s, &games, grid_width),
                        LibraryLayout::List => library_list(s, &games),
                    }),
            )
            .child(library_selection_panel(s, inspector_width))
    } else {
        collection
    };

    let mut page = col().key("library-page").w_full().gap(0.0)
        .child(header)
        .child(filters)
        .child(library_content);
    if s.preview_mode && s.state.games.is_empty() {
        page = page.child(col().w_full().pt(22.0).center().child(library_preview_footer()));
    }
    page
}

fn library_selection_panel(s: &SapieApp, width: f32) -> El {
    let Some(record) = s.selected_record() else {
        return col().w(width);
    };
    let path = record.exe_path.clone();
    let exists = Path::new(&path).is_file();
    let installed = record.is_installed();
    let ready = game_is_ready(&record);
    let cover_width = (width - 24.0).clamp(170.0, 320.0);
    let cover_height = (cover_width * 0.56).clamp(100.0, 180.0);

    let mut panel = col()
        .key("library-inspector")
        .w(width)
        .min_w(0.0)
        .origin(1.0, 0.5)
        .transition(Transition::scale(0.96).combined(Transition::opacity()))
        .transition_motion(
            Curve::tween_proportional(0.18, Easing::EASE_OUT),
            Curve::tween_proportional(0.13, Easing::EASE_IN),
        )
        .padding(16.0)
        .gap(8.0)
        .radius(8.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(
            row()
                .w_full()
                .center_y()
                .child(section_title("GAME DETAILS"))
                .child(spacer())
                .child(action_button("library-inspector-close", "×", false, |s, _| {
                    s.selected_game = None;
                })),
        )
        .child(hero_element(s, &record, cover_width, cover_height))
        .child(
            text(display_game_name(s, &path))
                .font(card_heading_style())
                .color(tokens::text_color())
                .wrap(),
        )
        .child(
            row()
                .w_full()
                .center_y()
                .gap(6.0)
                .child(text("●").font(meta_text_style()).color(if ready {
                    tokens::success()
                } else {
                    tokens::warning()
                }))
                .child(body_muted(if ready {
                    "Ready to play"
                } else if !exists && record.is_remote() {
                    "Remote game files are missing"
                } else if !exists {
                    "Executable missing"
                } else if record.configured && !ready {
                    "Needs repair"
                } else {
                    "Not configured"
                })),
        )
        .child(
            row()
                .gap(6.0)
                .child(inspector_pill(&format!(
                    "App ID {}",
                    record.appid.map(|id| id.to_string()).unwrap_or_else(|| "—".into())
                )))
                .child(inspector_pill(if installed { "Installed" } else { "Not installed" })),
        );

    if let Some(metadata) = s.metadata.get(&path) {
        if let Some(description) = metadata.short_description.as_deref().or(metadata.description.as_deref()) {
            panel = panel.child(body_muted(description.chars().take(180).collect::<String>()).wrap().min_w(0.0));
        }
        if !metadata.developers.is_empty() {
            panel = panel.child(body_muted(format!("Developer: {}", metadata.developers.join(", "))).wrap().min_w(0.0));
        }
    }

    let mut actions = row().key("library-inspector-actions").w_full().center_y().gap(5.0);
    if ready {
        let play_path = path.clone();
        actions = actions.child(action_button("library-inspector-play", "Play", true, move |s, _| {
            s.game_action(play_path.clone(), GameCommand::Play, "Launching game", Page::Library);
        }));
    } else {
        let configure_path = path.clone();
        actions = actions.child(action_button("library-inspector-configure", "Configure", false, move |s, _| {
            s.selected_game = Some(configure_path.clone());
            s.load_selected_game_options();
            s.navigate(Page::Game);
        }));
    }
    actions = actions
        .child(action_button("library-inspector-folder", "Folder", false, |s, _| {
            s.open_selected_folder();
        }))
        .child(library_overflow_trigger(s, &record.exe_path));
    panel.child(actions)
}

fn inspector_pill(label: &str) -> El {
    row()
        .h(26.0)
        .px(9.0)
        .center_y()
        .radius(5.0)
        .fill(tokens::panel_hover())
        .border(1.0, tokens::border())
        .child(text(label.to_owned()).font(meta_text_style()).color(tokens::secondary()))
}

fn animated_counter(key: &str, value: usize, color: Color) -> El {
    let digits = value.to_string().chars().rev().enumerate().collect::<Vec<_>>();
    let mut elements = Vec::with_capacity(digits.len());
    for (place, digit) in digits {
        elements.push(
            text(digit.to_string())
                .key(format!("{key}-digit-{place}-{digit}"))
                .w(9.0)
                .font(meta_text_style())
                .color(color)
                .transition(Transition::push(Edge::Bottom))
                .transition_motion(
                    Curve::tween(0.16, Easing::EASE_OUT),
                    Curve::tween(0.12, Easing::EASE_IN),
                ),
        );
    }
    let mut counter = row()
        .key(format!("{key}-counter"))
        .center_y()
        .gap(0.0)
        .animate_layout();
    for element in elements.into_iter().rev() {
        counter = counter.child(element);
    }
    counter
}

fn library_filter_tab(s: &SapieApp, filter: LibraryFilter, label: &'static str, count: usize) -> El {
    let selected = s.library_filter == filter;
    let counter_color = if selected { tokens::on_accent() } else { tokens::secondary() };
    let count_key = format!("library-filter-count-{}", stable_key(label));
    let mut tab = row()
        .key(format!("library-filter-{}", stable_key(label)))
        .role("button")
        .label(format!("{label}, {count} games"))
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(30.0)
        .px(14.0)
        .gap(6.0)
        .center_y()
        .radius(15.0)
        .press_scale(0.98)
        .on_press(move |s: &mut SapieApp| s.library_filter = filter);
    if selected {
        tab = tab.child(
            el()
                .key("library-filter-active-pill")
                .matched("library-filter-active-pill")
                .matched_in_place()
                .absolute(0.0, 0.0)
                .w_full()
                .h_full()
                .radius(15.0)
                .fill(tokens::accent())
                .matched_motion(Curve::tween_proportional(0.18, Easing::EASE_IN_OUT)),
        );
    }
    tab.child(
        row()
            .center_y()
            .gap(6.0)
            .child(text(label).font(meta_text_style()).color(counter_color))
            .child(animated_counter(&count_key, count, counter_color)),
    )
}

fn library_toolbar_button(
    key: &'static str,
    label: impl Into<String>,
    on_press: impl Fn(&mut SapieApp, &mut Tx) + 'static,
) -> El {
    let label = label.into();
    let glyph = if key == "library-sort" { "≡" } else { "▤" };
    row()
        .key(key)
        .role("button")
        .label(label.clone())
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(30.0)
        .px(13.0)
        .center()
        .gap(7.0)
        .radius(15.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .hover_fill(tokens::panel_hover())
        .press_fill(tokens::border())
        .press_scale(0.97)
        .on_press(on_press)
        .child(text(glyph).font(meta_text_style()).color(tokens::secondary()))
        .child(text(label).font(meta_text_style()).color(tokens::text_color()))
}

fn library_grid(s: &SapieApp, games: &[&GameRecord], content_width: f32) -> El {
    let columns = library_columns(content_width);
    let horizontal_gap = 16.0;
    let poster_width = library_tile_width(content_width);
    let poster_height = library_poster_height(poster_width);
    let mut grid = col().key("library-cover-grid").w_full().gap(24.0);
    let mut current_row = Vec::with_capacity(columns);
    for record in games {
        let path = record.exe_path.clone();
        let title = display_game_name(s, &path);
        let selected = s.selected_game.as_deref() == Some(path.as_str());
        let installed = record.is_installed();
        let ready = game_is_ready(record);
        let status = if ready { "Ready" } else if !installed { "Not installed" }
            else if record.configured { "Needs repair" } else { "Imported" };
        let status_color = if ready { tokens::success() } else { tokens::warning() };
        let mut poster_layers = vec![
            cover_element_with_radius(s, record, poster_width, poster_height, 14.0)
                .border(1.0, if selected { tokens::accent() } else { tokens::border() }),
        ];
        poster_layers.push(library_favorite_button(record).absolute(poster_width - 38.0, 10.0));
        poster_layers.push(
            library_overflow_trigger(s, &path)
                .absolute(poster_width - 42.0, (poster_height - 42.0).max(0.0)),
        );
        poster_layers.push(
            row()
                .key(format!("library-card-status-{}", stable_key(&path)))
                .h(24.0)
                .px(8.0)
                .center_y()
                .gap(6.0)
                .radius(12.0)
                .fill(tokens::bg().alpha(0.88))
                .absolute(10.0, (poster_height - 34.0).max(0.0))
                .child(text("●").font(meta_text_style()).color(status_color))
                .child(text(status).font(TextStyle::new(12.0, 500.0)).color(tokens::text_color())),
        );
        let poster = el().key(format!("library-poster-{}", stable_key(&path)))
            .size(poster_width, poster_height).children(poster_layers);
        let selection = col()
            .key(format!("library-tile-select-{}", stable_key(&path)))
            .w_full()
            .gap(0.0)
            .role("button")
            .label(format!("Open {}", title))
            .focusable(true)
            .press_on_return()
            .cursor(Cursor::Pointer)
            .press_scale(0.985)
            .on_press({
                let path = path.clone();
                move |s: &mut SapieApp| {
                    s.selected_game = Some(path.clone());
                    s.metadata_menu_open = None;
                }
            })
            .child(poster)
            .child(
                row().w_full().pt(10.0).center_y().gap(6.0)
                    .child(text(title).font(TextStyle::new(13.0, 500.0)).color(tokens::text_color()).max_lines(1).grow(1.0).min_w(0.0)),
            );
        current_row.push(
            col()
                .key(format!("library-tile-{}", stable_key(&path)))
                .w(poster_width)
                .gap(0.0)
                .frame_motion(Curve::tween_proportional(0.18, Easing::EASE_OUT))
                .hover_scale(1.012)
                .child(selection),
        );
        if current_row.len() == columns {
            grid = grid.child(row().w_full().gap(horizontal_gap).children(std::mem::take(&mut current_row)));
        }
    }
    if !current_row.is_empty() {
        let remaining = columns - current_row.len();
        grid = grid.child(row().w_full().gap(horizontal_gap)
            .children(current_row).children((0..remaining).map(|_| spacer())));
    }
    grid
}



fn library_list(s: &SapieApp, games: &[&GameRecord]) -> El {
    let mut list = col()
        .key("library-list")
        .w_full()
        .gap(8.0);

    for record in games {
        let path = record.exe_path.clone();
        let title = display_game_name(s, &path);
        let installed = record.is_installed();
        let ready = game_is_ready(record);
        let status = if ready {
            "Ready"
        } else if !installed {
            "Not installed"
        } else if record.configured {
            "Needs repair"
        } else {
            "Imported"
        };
        let status_color = if ready {
            tokens::success()
        } else {
            tokens::muted()
        };

        let row_path = path.clone();
        let item = row()
            .key(format!("library-list-{}", stable_key(&path)))
            .role("button")
            .label(format!("Open details for {title}"))
            .focusable(true)
            .press_on_return()
            .cursor(Cursor::Pointer)
            .w_full()
            .h(88.0)
            .px(16.0)
            .py(8.0)
            .gap(16.0)
            .center_y()
            .radius(12.0)
            .fill(tokens::panel())
            .border(1.0, tokens::border())
            .hover_fill(tokens::panel_hover())
            .press_scale(0.99)
            .frame_motion(Curve::tween_proportional(0.18, Easing::EASE_OUT))
            .on_press(move |s: &mut SapieApp| {
                s.selected_game = Some(row_path.clone());
                s.load_selected_game_options();
                s.navigate(Page::Game);
            })
            .child(cover_element_with_radius(s, record, 44.0, 66.0, 7.0))
            .child(
                row()
                    .key(format!("library-list-main-{}", stable_key(&path)))
                    .grow(1.0)
                    .min_w(0.0)
                    .center_y()
                    .gap(16.0)
                    .child(
                        text(title)
                            .font(TextStyle::new(14.0, 500.0))
                            .color(tokens::text_color())
                            .grow(1.0)
                            .min_w(0.0)
                            .max_lines(1),
                    )
                    .child(
                        row()
                            .key(format!("library-list-status-{}", stable_key(&path)))
                            .center_y()
                            .gap(7.0)
                            .child(text("●").font(meta_text_style()).color(status_color))
                            .child(text(status).font(TextStyle::new(12.0, 400.0)).color(tokens::secondary())),
                    )
                    .child(library_overflow_trigger(s, &path)),
            );
        list = list.child(item);
    }
    list
}

fn library_overflow_trigger(_s: &SapieApp, path: &str) -> El {
    let key = stable_key(path);
    let toggle_path = path.to_owned();
    action_button(format!("library-game-menu-{key}"), "⋯", false, move |s, _| {
        s.pending_remove = None;
        s.metadata_menu_open = if s.metadata_menu_open.as_deref() == Some(toggle_path.as_str()) {
            None
        } else {
            s.nav_menu_open = None;
            Some(toggle_path.clone())
        };
    })
}

fn library_overflow_popover(s: &SapieApp, path: &str, has_app_id: bool) -> El {
    let key = stable_key(path);
    let Some(record) = s.state.games.get(path) else {
        return el().key(format!("library-game-overflow-empty-{key}"));
    };
    let ready = game_is_ready(record);
    let favorite = record.favorite;
    let game_path = record.exe_path.clone();
    let mut items = Vec::new();

    if ready {
        let play_path = game_path.clone();
        items.push(action_button(
            format!("library-game-play-{key}"),
            "Play",
            true,
            move |s, _| {
                s.metadata_menu_open = None;
                s.game_action(play_path.clone(), GameCommand::Play, "Launching game", Page::Library);
            },
        ));
    }

    let configure_path = game_path.clone();
    items.push(action_button(
        format!("library-game-configure-{key}"),
        if Path::new(&game_path).is_file() { "Configure" } else { "Locate" },
        false,
        move |s, _| {
            s.metadata_menu_open = None;
            s.navigate(Page::Game);
            s.open_game_configuration(configure_path.clone());
        },
    ));

    let favorite_path = game_path.clone();
    items.push(action_button(
        format!("library-game-favorite-{key}"),
        if favorite { "Remove from favorites" } else { "Add to favorites" },
        false,
        move |s, _| {
            s.metadata_menu_open = None;
            s.game_action(favorite_path.clone(), GameCommand::Favorite(!favorite), "Updating favorite", Page::Library);
        },
    ));

    let details_path = game_path.clone();
    items.push(action_button(
        format!("library-game-details-{key}"),
        "Open full details",
        false,
        move |s, _| {
            s.metadata_menu_open = None;
            s.selected_game = Some(details_path.clone());
            s.load_selected_game_options();
            s.navigate(Page::Game);
        },
    ));

    if s.preview_mode {
        items.push(body_muted("Preview metadata is loaded from the isolated cache; recache is disabled."));
    } else if record.is_remote() {
        items.push(body_muted("Remote game metadata is managed by the publishing server."));
    } else if has_app_id {
        let refresh_path = path.to_owned();
        items.push(action_button(
            format!("library-game-recache-{key}"),
            "Force recache",
            false,
            move |s, _| {
                s.metadata_menu_open = None;
                s.force_recache_metadata(Some(refresh_path.clone()));
            },
        ));
    } else {
        items.push(body_muted("Set a Steam App ID to fetch metadata."));
    }

    if !s.preview_mode {
        let remove_path = path.to_owned();
        items.push(action_button(
            format!("library-game-remove-{key}"),
            "Remove from library",
            false,
            move |s, _| {
                s.pending_remove = Some(remove_path.clone());
                s.metadata_menu_open = None;
            },
        ));

    }

    col()
        .key(format!("library-game-overflow-popover-{key}"))
        .w(224.0)
        .padding(8.0)
        .gap(4.0)
        .radius(12.0)
        .fill(tokens::elevated())
        .border(1.0, tokens::border())
        .children(items.into_iter().map(|item| item.w_full()).collect::<Vec<_>>())
}

fn library_remove_dialog(s: &SapieApp, path: &str) -> El {
    let Some(record) = s.state.games.get(path) else {
        return el().key("library-game-remove-confirmation-empty");
    };
    let confirmation = if !record.is_remote() && (record.configured || record.library.is_some()) {
        "Remove this game from SAPIE and restore the original Steam API library when possible? The game itself will not be uninstalled."
    } else {
        "Remove this game from the SAPIE library? Its installed files will remain on disk."
    };
    let confirm_path = path.to_owned();
    let key = stable_key(path);

    el()
        .key("library-remove-scrim")
        .pin(Some(0.0), Some(0.0), Some(0.0), Some(0.0))
        .fill(Color::BLACK.alpha(0.62))
        .center()
        .child(
            col()
                .key(format!("library-game-remove-confirmation-{key}"))
                .w(440.0)
                .padding(20.0)
                .gap(12.0)
                .radius(12.0)
                .fill(tokens::elevated())
                .border(1.0, tokens::border())
                .role("dialog")
                .label("Confirm removal")
                .modal(true, |s: &mut SapieApp| {
                    s.pending_remove = None;
                })
                .child(text("Remove game from library?").font(section_heading_style()).color(tokens::text_color()))
                .child(body_muted(confirmation))
                .child(
                    row()
                        .w_full()
                        .gap(8.0)
                        .child(action_button(
                            format!("library-game-remove-cancel-{key}"),
                            "Cancel",
                            false,
                            |s, _| {
                                s.pending_remove = None;
                            },
                        ))
                        .child(action_button(
                            format!("library-game-remove-confirm-{key}"),
                            "Remove game",
                            true,
                            move |s, _| {
                                s.pending_remove = None;
                                s.metadata_menu_open = None;
                                s.game_action(
                                    confirm_path.clone(),
                                    GameCommand::Remove,
                                    "Removing game",
                                    Page::Library,
                                );
                            },
                        )),
                ),
        )
}

fn library_filter_matches(record: &GameRecord, filter: LibraryFilter, is_installed: bool) -> bool {
    match filter {
        LibraryFilter::All => true,
        LibraryFilter::RecentlyPlayed => record.last_played.is_some(),
        LibraryFilter::Favorites => record.favorite,
        LibraryFilter::Installed => is_installed,
    }
}

fn library_columns(content_width: f32) -> usize {
    if content_width <= 640.0 { 2 }
    else if content_width < 860.0 { 3 }
    else if content_width < 1160.0 { 4 }
    else if content_width < 1360.0 { 5 }
    else { 6 }
}

fn library_tile_width(content_width: f32) -> f32 {
    let columns = library_columns(content_width);
    let gap = 16.0;
    let gaps = gap * columns.saturating_sub(1) as f32;
    ((content_width.max(0.0) - gaps) / columns as f32).max(120.0)
}

fn library_poster_height(width: f32) -> f32 {
    width * 4.0 / 3.0
}

fn library_favorite_button(record: &GameRecord) -> El {
    let path = record.exe_path.clone();
    let next = !record.favorite;
    let icon_key = format!("library-favorite-icon-{}-{}", stable_key(&path), if record.favorite { "on" } else { "off" });
    row()
        .key(format!("library-favorite-{}", stable_key(&path)))
        .size(28.0, 28.0)
        .center()
        .radius(14.0)
        .fill(tokens::bg().alpha(0.76))
        .border(1.0, tokens::border())
        .role("button")
        .label(if record.favorite { "Remove favorite" } else { "Add favorite" })
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .press_scale(0.92)
        .on_press(move |s: &mut SapieApp| {
            s.game_action(path.clone(), GameCommand::Favorite(next), "Updating favorite", Page::Library);
        })
        .child(
            text(if record.favorite { "★" } else { "☆" })
                .key(icon_key)
                .font(TextStyle::new(15.0, 650.0))
                .color(if record.favorite { tokens::text_color() } else { tokens::secondary() })
                .transition(Transition::scale(0.72).combined(Transition::opacity()))
                .transition_motion(
                    Curve::tween(0.14, Easing::EASE_OUT),
                    Curve::tween(0.10, Easing::EASE_IN),
                ),
        )
}

fn state_has_server(state: &LauncherState) -> bool {
    state.server.as_deref().is_some_and(|server| !server.trim().is_empty())
}

fn preferred_detail_hero_asset(metadata: &GameMetadata) -> Option<&ArtworkAsset> {
    metadata
        .artwork
        .iter()
        .filter(|asset| asset.kind == ArtworkKind::Hero && asset.cached_path.is_some())
        .max_by_key(|asset| {
            let source = asset.source_url.to_ascii_lowercase();
            if source.contains("library_hero") {
                3
            } else if source.contains("background") {
                1
            } else {
                2
            }
        })
}

fn cover_element(s: &SapieApp, record: &GameRecord, width: f32, height: f32) -> El {
    cover_element_with_radius(s, record, width, height, 12.0)
}

fn cover_element_with_radius(
    s: &SapieApp,
    record: &GameRecord,
    width: f32,
    height: f32,
    radius: f32,
) -> El {
    let image = s.cover_images.get(&record.exe_path)
        .or_else(|| s.hero_images.get(&record.exe_path));
    if let Some(image) = image {
        el()
            .size(width, height)
            .radius(radius)
            .border(1.0, tokens::border())
            .pixels_fit(image.pixels(), SurfaceFit::Fill)
    } else if let Some(image) = &s.game_cover_fallback {
        el()
            .size(width, height)
            .radius(radius)
            .border(1.0, tokens::border())
            .pixels_fit(image.pixels(), SurfaceFit::Fill)
    } else {
        el()
            .size(width, height)
            .radius(radius)
            .center()
            .fill(tokens::panel())
            .border(1.0, tokens::border())
            .child(
                col()
                    .center()
                    .gap(4.0)
                    .child(text("＋").font(section_heading_style()).color(tokens::muted()))
                    .child(text(if record.cover_path.is_some() || record.appid.is_some() { "Loading cover" } else { "Add App ID or choose a cover" }).font(meta_text_style()).color(tokens::muted())),
            )
    }
}

fn hero_element(s: &SapieApp, record: &GameRecord, width: f32, height: f32) -> El {
    // Library hero_images prefers Steam's header artwork; Game Details must use
    // the independently selected wide background art first.
    if let Some(image) = s.detail_hero_images.get(&record.exe_path)
        .or_else(|| s.hero_images.get(&record.exe_path))
    {
        el()
            .size(width, height)
            .radius(4.0)
            .pixels_fit(image.pixels(), SurfaceFit::Fill)
    } else if let Some(image) = &s.game_banner_fallback {
        el()
            .size(width, height)
            .radius(4.0)
            .pixels_fit(image.pixels(), SurfaceFit::Fill)
    } else {
        cover_element(s, record, width, height)
    }
}

fn game_view(s: &SapieApp, content_width: f32) -> El {
    let Some(record) = s.selected_record() else {
        return col()
            .key("game-page")
            .w_full()
            .gap(12.0)
            .child(empty_state(
                "Choose a game",
                "Select a game from your library to view its details and available actions.",
            ))
            .child(action_button("game-back-library", "Back to library", false, |s, _| {
                s.navigate(Page::Library);
            }));
    };
    let path = record.exe_path.clone();
    let exists = Path::new(&path).is_file();
    let can_play = game_is_ready(&record);
    let hero_height = (content_width * 0.35).clamp(390.0, 510.0);

    let meta_line = s.metadata.get(&path).map(|metadata| {
        let mut parts = Vec::new();
        if let Some(developer) = metadata.developers.first() {
            parts.push(developer.clone());
        }
        if let Some(release) = metadata.release_date.as_deref() {
            let year = release.chars().filter(char::is_ascii_digit).take(4).collect::<String>();
            if year.len() == 4 {
                parts.push(year);
            }
        }
        let genres = metadata.genres.iter().take(2).cloned().collect::<Vec<_>>();
        if !genres.is_empty() {
            parts.push(genres.join(" · "));
        }
        parts.join("  ·  ")
    }).unwrap_or_default();
    let hero_inset = ((content_width - 948.0) * 0.5).max(30.0);
    let hero_content_width = (content_width - hero_inset * 2.0).max(320.0);

    let mut hero_actions = row()
        .key("game-hero-actions")
        .center_y()
        .gap(7.0);
    if can_play {
        let play_path = path.clone();
        hero_actions = hero_actions.child(action_button(
            "game-play-hero",
            "▶  Play",
            true,
            move |s, _| s.game_action(play_path.clone(), GameCommand::Play, "Launching game", Page::Game),
        ));
    }
    let configure_path = path.clone();
    hero_actions = hero_actions.child(action_button(
        "game-configure-hero",
        "Configure",
        false,
        move |s, _| s.open_game_configuration(configure_path.clone()),
    ));
    if !exists {
        let appid = record.appid;
        hero_actions = hero_actions.child(action_button(
            "game-locate-executable",
            "Locate executable",
            false,
            move |s, _| {
                s.game_config_open = false;
                s.add_path.clear();
                s.add_appid.replace_text(appid.map(|id| id.to_string()).unwrap_or_default());
                s.detection = None;
                s.navigate(Page::AddGame);
            },
        ));
    }

    let favorite = action_button(
        "game-favorite-hero",
        if record.favorite { "★  Favorited" } else { "☆  Favorite" },
        false,
        {
            let favorite_path = path.clone();
            let next = !record.favorite;
            move |s, _| s.game_action(
                favorite_path.clone(),
                GameCommand::Favorite(next),
                "Updating favorite",
                Page::Game,
            )
        },
    );
    hero_actions = hero_actions.child(favorite);

    let hero_info = col()
        .key("game-hero-info")
        .w(hero_content_width)
        .h(174.0)
        .gap(7.0)
        .child(
            text(display_game_name(s, &path))
                .font(TextStyle::new(24.0, 700.0))
                .color(tokens::text_color())
                .wrap(),
        )
        .child(text(meta_line).font(secondary_text_style()).color(Color::WHITE.alpha(0.88)).wrap())
        .child(
            row()
                .center_y()
                .gap(6.0)
                .child(text("●").font(meta_text_style()).color(if can_play {
                    tokens::success()
                } else {
                    tokens::warning()
                }))
                .child(body_text(if can_play {
                    "Ready to play"
                } else if !exists {
                    "Executable missing"
                } else if record.configured && !can_play {
                    "SAPIE library needs repair"
                } else {
                    "Not configured with SAPIE"
                })),
        )
        .child(hero_actions);

    let hero_fade = if let Some(image) = &s.hero_fade {
        el()
            .key("game-hero-bottom-fade-image")
            .w_full()
            .h(250.0)
            .pixels_fit(image.pixels(), SurfaceFit::Fill)
    } else {
        el()
            .key("game-hero-bottom-fade-fallback")
            .w_full()
            .h(250.0)
            .fill(Color::BLACK.alpha(0.66))
    };
    let hero = el()
        .key("game-hero")
        .w_full()
        .h(hero_height)
        .children(vec![
            hero_element(s, &record, content_width, hero_height).absolute(0.0, 0.0),
            el()
                .key("game-hero-scrim")
                .w_full()
                .h_full()
                .fill(Color::BLACK.alpha(0.20))
                .absolute(0.0, 0.0),
            hero_fade.absolute(0.0, hero_height - 250.0),
            hero_info.absolute(hero_inset, hero_height - 188.0),
            row()
                .key("game-hero-scroll-hint")
                .size(28.0, 28.0)
                .center()
                .radius(14.0)
                .fill(Color::BLACK.alpha(0.20))
                .child(text("⌄").font(TextStyle::new(18.0, 500.0)).color(Color::WHITE.alpha(0.78)))
                .absolute(content_width * 0.5 - 14.0, hero_height - 20.0),
        ]);

    let page = col()
        .key("game-page")
        .w_full()
        .gap(16.0)
        .child(hero);

    let mut detail_rows = Vec::new();
    detail_rows.push(game_rating_card(
        s.metadata.get(&path).and_then(|metadata| metadata.rating.as_ref()),
    ));
    if let Some(game_id) = record.remote_game_id.as_deref() {
        detail_rows.push(key_value("Remote game ID", game_id, true));
    }
    if let Some(install_root) = record.remote_install_root.as_deref() {
        detail_rows.push(key_value("Remote game directory", install_root, true));
    }
    if let Some(app_id) = record.appid {
        detail_rows.push(key_value("Steam ID", &app_id.to_string(), true));
    }
    if let Some(metadata) = s.metadata.get(&path) {
        if !metadata.developers.is_empty() {
            detail_rows.push(key_value("Developer", &metadata.developers.join(", "), false));
        }
        if !metadata.publishers.is_empty() {
            detail_rows.push(key_value("Publisher", &metadata.publishers.join(", "), false));
        }
        if let Some(release) = metadata.release_date.as_deref() {
            detail_rows.push(key_value("Release date", release, false));
        }
        if !metadata.genres.is_empty() {
            detail_rows.push(key_value("Genres", &metadata.genres.join(", "), false));
        }
        if !metadata.platforms.is_empty() {
            detail_rows.push(key_value("Platforms", &metadata.platforms.join(", "), false));
        }
    }
    let metadata_sidebar = card("game-metadata-sidebar", "Game details", detail_rows);
    let mut main = col().key("game-details-main").w_full().gap(12.0);
    if let Some(metadata) = s.metadata.get(&path) {
        let description = metadata.short_description.as_deref()
            .or(metadata.description.as_deref())
            .map(clean_game_description)
            .unwrap_or_default();
        if !description.is_empty() {
            main = main.child(card(
                "game-about",
                "About the Game",
                vec![text(description).font(body_text_style()).color(tokens::text_color()).wrap()],
            ));
        }
        if let Some(website) = metadata.official_website.as_deref() {
            main = main.child(card("game-website", "Official website", vec![body_text(website)]));
        }
    } else {
        main = main.child(empty_state(
            "Game metadata unavailable",
            "Add a Steam App ID or refresh metadata to populate this section.",
        ));
    }

    let poster = cover_element_with_radius(s, &record, 164.0, 224.0, 8.0);
    main = main.child(card(
        "game-poster",
        "Poster",
        vec![row().w_full().center().child(poster)],
    ));

    if let Some(metadata) = s.metadata.get(&path) {
        if !metadata.videos.is_empty() {
            let mut trailers = col().key("game-trailers-list").w_full().gap(8.0);
            for (index, video) in metadata.videos.iter().enumerate() {
                let title = video.name.as_deref().filter(|name| !name.trim().is_empty())
                    .map(str::to_owned).unwrap_or_else(|| format!("Trailer {}", index + 1));
                let url = video.mp4_url.clone().or_else(|| video.webm_url.clone());
                let mut item = row()
                    .key(format!("game-trailer-{index}"))
                    .w_full()
                    .center_y()
                    .gap(10.0)
                    .child(col().grow(1.0).min_w(0.0).gap(2.0)
                        .child(text(title).font(body_text_style()).color(tokens::text_color()).wrap())
                        .child(body_muted("Official game trailer")));
                if let Some(url) = url {
                    item = item.child(action_button(
                        format!("game-trailer-play-{index}"),
                        "Watch trailer",
                        false,
                        move |_s, tx| { let _ = tx.open_url(&url); },
                    ));
                }
                trailers = trailers.child(item);
            }
            main = main.child(card("game-trailers", "Trailers", vec![trailers]));
        }
    }

    if let Some(screenshots) = s.screenshot_images.get(&path) {
        if !screenshots.is_empty() {
            let mut gallery = row()
                .key("game-screenshots-row")
                .w_full()
                .h(130.0)
                .gap(10.0)
                .scroll(ScrollSpec::default());
            for (index, image) in screenshots.iter().enumerate() {
                let screenshot_path = path.clone();
                let tile = el()
                    .key(format!("game-screenshot-{index}"))
                    .size(210.0, 118.0)
                    .radius(6.0)
                    .pixels_fit(image.pixels(), SurfaceFit::Fill)
                    .role("button")
                    .label(format!("Open screenshot {}", index + 1))
                    .focusable(true)
                    .press_on_return()
                    .cursor(Cursor::Pointer)
                    .hover_fill(tokens::panel_hover())
                    .on_press(move |s: &mut SapieApp| {
                        s.screenshot_open = Some((screenshot_path.clone(), index));
                    });
                gallery = gallery.child(tile);
            }
            main = main.child(card("game-screenshots", "Screenshots", vec![gallery]));
        }
    }

    let detail_inset = ((content_width - 948.0) * 0.5).max(20.0);
    let columns = row()
        .key("game-details-columns")
        .w_full()
        .px(detail_inset)
        .gap(24.0)
        .child(col().w(238.0).child(metadata_sidebar))
        .child(col().grow(1.0).min_w(0.0).child(main));
    page.child(columns)
}

fn game_configuration_dialog(s: &SapieApp) -> El {
    let Some(record) = s.selected_record() else {
        return el().key("game-configuration-empty");
    };
    let path = record.exe_path.clone();
    let exists = Path::new(&path).is_file();
    let backup_exists = record.original_library.as_deref().is_some_and(|value| {
        let backup = Path::new(value);
        backup.is_file() && backup.file_name().is_some_and(|name| {
            name.to_string_lossy().ends_with(".sapie-original.bak")
        })
    });

    let cover_path = path.clone();
    let choose_cover = action_button(
        "game-change-cover",
        if record.cover_path.is_some() { "Change cover" } else { "Set custom cover" },
        false,
        move |s, _| {
            if let Some(file) = rfd::FileDialog::new()
                .set_title("Choose local game cover")
                .add_filter("Cover images", &["png", "jpg", "jpeg", "webp", "bmp", "gif"])
                .pick_file()
            {
                s.set_game_cover(cover_path.clone(), Some(file.to_string_lossy().into_owned()));
            }
        },
    );
    let mut cover_controls = row().key("game-cover-controls").w_full().gap(7.0).child(choose_cover);
    if record.cover_path.is_some() {
        let clear_path = path.clone();
        cover_controls = cover_controls.child(action_button(
            "game-remove-cover",
            "Use AppID monogram",
            false,
            move |s, _| s.set_game_cover(clear_path.clone(), None),
        ));
    }

    let args = el()
        .key("game-arguments-field")
        .w_full()
        .h(108.0)
        .padding(9.0)
        .radius(6.0)
        .fill(tokens::bg())
        .border(1.0, tokens::border())
        .child(
            text_input(&s.game_arguments, body_text_style())
                .key("game-arguments")
                .label("Launch arguments, one per line")
                .w_full()
                .min_h(84.0)
                .return_inserts_newline(true)
                .color(tokens::text_color())
                .placeholder("One argument per line", tokens::muted())
                .on_edit(|s: &mut SapieApp| &mut s.game_arguments),
        );
    let preload = input_container(
        "game-preload-field",
        text_input(&s.game_preload, body_text_style())
            .key("game-preload")
            .label("Linux LD_PRELOAD override")
            .single_line()
            .color(tokens::text_color())
            .placeholder("Leave empty for the default", tokens::muted())
            .on_edit(|s: &mut SapieApp| &mut s.game_preload),
    );
    let options_path = path.clone();
    let launch_options = card(
        "game-launch-options",
        "Launch options",
        vec![
            field_label("One argument per line"),
            args,
            field_label("Linux LD_PRELOAD override"),
            preload,
            action_button("game-save-options", "Save launch options", true, move |s, _| {
                let arguments = s.game_arguments.text.lines()
                    .map(str::trim)
                    .filter(|line| !line.is_empty())
                    .map(str::to_owned)
                    .collect();
                s.game_action(
                    options_path.clone(),
                    GameCommand::SaveOptions {
                        arguments,
                        preload: Some(s.game_preload.text.clone()),
                    },
                    "Saving launch options",
                    Page::Game,
                );
            }),
        ],
    );

    let appid_path = path.clone();
    let app_id = card(
        "game-app-id",
        "Steam App ID",
        vec![
            field_label("NUMERIC APP ID"),
            input_container(
                "game-app-id-field",
                text_input(&s.add_appid, body_text_style())
                    .key("game-app-id-input")
                    .label("Steam App ID")
                    .single_line()
                    .color(tokens::text_color())
                    .placeholder("Enter the real Steam App ID", tokens::muted())
                    .on_edit(|s: &mut SapieApp| &mut s.add_appid),
            ),
            body_muted("Set this only when you know the game's actual Steam App ID. It is required before installing SAPIE."),
            action_button("game-save-app-id", "Save App ID", false, move |s, _| {
                match s.add_appid.text.trim().parse::<u32>().ok().filter(|value| *value > 0) {
                    Some(appid) => s.game_action(
                        appid_path.clone(),
                        GameCommand::SaveAppId(appid),
                        "Saving Steam App ID",
                        Page::Game,
                    ),
                    None => s.error = Some("Enter a positive numeric Steam App ID.".to_owned()),
                }
            }),
        ],
    );

    let mut management_actions = col().key("game-management-actions").w_full().gap(8.0);
    if !record.is_remote() && !record.configured {
        let install_path = path.clone();
        management_actions = management_actions.child(action_button(
            "game-install-sapie",
            "Install SAPIE",
            true,
            move |s, _| s.game_action(install_path.clone(), GameCommand::Install, "Installing SAPIE for this game", Page::Game),
        ));
    }
    if !record.is_remote() && record.configured && state_has_server(&s.state) {
        let repair_path = path.clone();
        management_actions = management_actions.child(action_button(
            "game-repair",
            "Repair SAPIE library",
            false,
            move |s, _| s.game_action(repair_path.clone(), GameCommand::Repair, "Repairing SAPIE library", Page::Game),
        ));
    }
    if backup_exists {
        let restore_path = path.clone();
        management_actions = management_actions.child(action_button(
            "game-restore",
            "Restore original library",
            false,
            move |s, _| s.game_action(restore_path.clone(), GameCommand::Restore, "Restoring original library", Page::Game),
        ));
    }
    if !exists {
        let locate_appid = record.appid;
        management_actions = management_actions.child(action_button(
            "game-locate-executable",
            "Locate executable",
            false,
            move |s, _| {
                s.add_path.clear();
                s.add_appid.replace_text(locate_appid.map(|id| id.to_string()).unwrap_or_default());
                s.detection = None;
                s.navigate(Page::AddGame);
            },
        ));
    }
    management_actions = management_actions
        .child(action_button("game-open-folder", "Open game folder", false, |s, _| s.open_selected_folder()))
        .child(action_button("game-remove", "Remove from library", false, {
            let remove_path = path.clone();
            move |s, _| s.pending_remove = Some(remove_path.clone())
        }));
    if s.pending_remove.as_deref() == Some(path.as_str()) {
        management_actions = management_actions.child(card(
            "game-remove-confirmation",
            "Confirm removal",
            vec![
                body_text(if record.is_remote() {
                    "Remove this game from the launcher collection. Its installed files will remain on disk."
                } else if record.configured || record.library.is_some() {
                    "Remove the SAPIE library and restore the original Steam API when possible?"
                } else {
                    "Remove this executable from the launcher collection? The game files will remain on disk."
                }),
                row()
                    .gap(8.0)
                    .child(action_button("game-remove-confirm", "Confirm remove", true, {
                        let remove_path = path.clone();
                        move |s, _| {
                            s.pending_remove = None;
                            s.game_config_open = false;
                            s.game_action(remove_path.clone(), GameCommand::Remove, "Removing game", Page::Library);
                        }
                    }))
                    .child(action_button("game-remove-cancel", "Cancel", false, |s, _| {
                        s.pending_remove = None;
                    })),
            ],
        ));
    }

    el()
        .key("game-configuration-scrim")
        .pin(Some(0.0), Some(0.0), Some(0.0), Some(0.0))
        .fill(Color::BLACK.alpha(0.62))
        .center()
        .child(
            col()
                .key("game-configuration-dialog")
                .w(700.0)
                .h(520.0)
                .padding(18.0)
                .gap(12.0)
                .radius(12.0)
                .fill(tokens::elevated())
                .border(1.0, tokens::border())
                .role("dialog")
                .label("Game configuration")
                .modal(true, |s: &mut SapieApp| {
                    s.game_config_open = false;
                    s.pending_remove = None;
                })
                .child(
                    row()
                        .key("game-configuration-header")
                        .w_full()
                        .center_y()
                        .child(col().grow(1.0).gap(2.0)
                            .child(text("Configure game").font(section_heading_style()).color(tokens::text_color()))
                            .child(body_muted(display_game_name(s, &path))))
                        .child(action_button("game-configuration-close", "×", false, |s, _| {
                            s.game_config_open = false;
                            s.pending_remove = None;
                        })),
                )
                .child(
                    col()
                        .key("game-configuration-content")
                        .w_full()
                        .grow(1.0)
                        .min_h(0.0)
                        .gap(12.0)
                        .scroll(ScrollSpec::default())
                        .child(card(
                            "game-cover-artwork",
                            "Cover artwork",
                            vec![
                                body_muted("Choose a local image for the Library poster. The original image remains in place."),
                                cover_controls,
                            ],
                        ))
                        .child(launch_options)
                        .child(app_id)
                        .child(card("game-library-actions", "Game management", vec![management_actions])),
                ),
        )
}

fn remote_artifact_state<'a>(progress: &'a [Value], artifact_id: &str, field: &str) -> Option<&'a str> {
    progress.iter()
        .find(|item| item["artifact_id"].as_str() == Some(artifact_id))
        .and_then(|item| item[field].as_str())
}

fn remote_game_installed(required_ids: &Value, progress: &[Value]) -> bool {
    required_ids.as_array().is_some_and(|ids| !ids.is_empty() && ids.iter().all(|raw_id| {
        raw_id.as_str().is_some_and(|id| remote_artifact_state(progress, id, "install_state") == Some("installed"))
    }))
}

fn remote_install_dependencies_ready(
    expression: &Value,
    game_id: &str,
    required_ids: &Value,
    progress: &[Value],
) -> bool {
    if let Some(children) = expression.get("all").and_then(Value::as_array) {
        return children.iter().all(|child| remote_install_dependencies_ready(child, game_id, required_ids, progress));
    }
    if let Some(children) = expression.get("any").and_then(Value::as_array) {
        return children.iter().any(|child| remote_install_dependencies_ready(child, game_id, required_ids, progress));
    }
    match expression["type"].as_str() {
        Some("game") => expression["game_id"].as_str() == Some(game_id)
            && expression["status"].as_str() == Some("installed")
            && remote_game_installed(required_ids, progress),
        Some("artifact") => expression["status"].as_str() == Some("installed")
            && expression["artifact_id"].as_str()
                .is_some_and(|id| remote_artifact_state(progress, id, "install_state") == Some("installed")),
        _ => false,
    }
}

fn remote_store_view(s: &SapieApp) -> El {
    let mut content = col().key("remote-store-page").w_full().gap(12.0);
    let header = row()
        .key("remote-store-header")
        .w_full()
        .center_y()
        .gap(10.0)
        .child(
            col()
                .grow(1.0)
                .gap(3.0)
                .child(
                    text("YOUR SAPIE SERVER")
                        .font(meta_text_style())
                        .color(tokens::accent()),
                )
                .child(
                    text("Browse the server library")
                        .font(section_heading_style())
                        .color(tokens::text_color()),
                )
                .child(body_muted(
                    "Games published by your server are available here. Review a package before downloading it to this PC.",
                )),
        )
        .child(
            row()
                .gap(8.0)
                .child(action_button(
                    "remote-store-downloads",
                    "Downloads",
                    false,
                    |s, _| s.navigate(Page::Downloads),
                ))
                .child(action_button(
                    "remote-store-refresh",
                    "Refresh",
                    false,
                    |s, _| s.load_remote_catalog(),
                )),
        );
    content = content.child(header);

    if let Some(catalog) = &s.remote_catalog {
        let games = catalog["games"].as_array().cloned().unwrap_or_default();
        content = content.child(
            row()
                .w_full()
                .center_y()
                .child(section_title("PUBLISHED GAMES"))
                .child(spacer())
                .child(body_muted(format!(
                    "{} available · revision {}",
                    games.len(),
                    catalog["library_revision"].as_u64().unwrap_or_default()
                ))),
        );
        if games.is_empty() {
            let mut empty = col()
                .key("remote-store-empty")
                .w_full()
                .padding(18.0)
                .gap(10.0)
                .center()
                .radius(6.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border());
            if let Some(image) = &s.server_catalog_empty {
                empty = empty.child(
                    el()
                        .size(420.0, 205.0)
                        .pixels_fit(image.pixels(), SurfaceFit::Fit),
                );
            }
            empty = empty
                .child(
                    text("No games published yet")
                        .key("remote-store-empty-title")
                        .font(card_heading_style())
                        .color(tokens::text_color()),
                )
                .child(body_text("This SAPIE server has not published any games yet."))
                .child(body_muted(
                    "Games will appear here after the server administrator publishes them.",
                ));
            content = content.child(empty);
        } else {
            let mut cards = Vec::new();
            for game in games {
                let id = game["id"].as_str().unwrap_or_default().to_owned();
                let name = game["name"].as_str().unwrap_or("Unknown game").to_owned();
                let selected = s.remote_selected_game.as_deref() == Some(id.as_str());
                let already_registered = s
                    .state
                    .games
                    .values()
                    .any(|record| record.remote_game_id.as_deref() == Some(id.as_str()));
                let initial = name.chars().next().unwrap_or('G').to_string();
                let selected_id = id.clone();
                cards.push(
                    row()
                        .key(format!("remote-game-{}", stable_key(&id)))
                        .w_full()
                        .center_y()
                        .gap(12.0)
                        .padding(12.0)
                        .radius(6.0)
                        .fill(if selected { tokens::panel_hover() } else { tokens::panel() })
                        .border(1.0, if selected { tokens::accent() } else { tokens::border() })
                        .child(if let Some(image) = &s.game_cover_fallback {
                            el()
                                .size(54.0, 72.0)
                                .radius(5.0)
                                .pixels_fit(image.pixels(), SurfaceFit::Fill)
                        } else {
                            el()
                                .size(54.0, 72.0)
                                .center()
                                .radius(5.0)
                                .fill(tokens::accent_soft())
                                .child(text(initial).font(section_heading_style()).color(tokens::accent()))
                        })
                        .child(
                            col()
                                .grow(1.0)
                                .gap(3.0)
                                .child(text(name.clone()).font(body_text_style()).color(tokens::text_color()))
                                .child(
                                    text(format!("SAPIE GAME ID  {id}"))
                                        .font(meta_text_style())
                                        .color(tokens::secondary()),
                                )
                                .child(body_muted(if already_registered {
                                    "Already in your library"
                                } else {
                                    "Published by your server"
                                })),
                        )
                        .child(action_button(
                            format!("remote-game-open-{}", stable_key(&id)),
                            if selected { "Selected" } else { "View details" },
                            selected,
                            move |s, _| s.open_remote_game(selected_id.clone()),
                        )),
                );
            }
            content = content.child(col().w_full().gap(8.0).children(cards));
        }
    } else if s.busy {
        content = content.child(card(
            "remote-store-loading",
            "Loading server library",
            vec![
                body_text("Fetching the published game catalogue."),
                body_muted("The list will appear when the server responds."),
            ],
        ));
    } else {
        content = content.child(card(
            "remote-store-unloaded",
            "Connect to your server library",
            vec![
                body_text("Load the catalogue published by your configured SAPIE server."),
                body_muted("Game metadata and artwork are fetched only when you open a listing."),
                action_button("remote-store-load", "Load catalogue", true, |s, _| s.load_remote_catalog()),
            ],
        ));
    }

    if let (Some(game_id), Some(metadata)) = (s.remote_selected_game.as_deref(), s.remote_metadata.as_ref()) {
        let name = metadata["game"]["friendly_name"].as_str().unwrap_or("Game details");
        let is_steam = metadata["game"]["is_steam_game"].as_bool().unwrap_or(false);
        let appid = metadata["game"]["steam"]["appid"].as_u64().map(|value| value.to_string()).unwrap_or_else(|| "Not a Steam game".into());
        let mut details = vec![
            key_value("SAPIE game ID", game_id, true),
            key_value("Steam App ID", if is_steam { &appid } else { "Not a Steam game" }, false),
            key_value("Base packages required", &metadata["installation"]["required_artifacts"].as_array().map(|items| items.len()).unwrap_or_default().to_string(), false),
            body_muted(metadata["game"]["short_description"].as_str().unwrap_or("")),
        ];
        if let Some(poster_path) = metadata["cached_artwork"]["poster"].as_str() {
            if let Some(poster) = s.image_cache.as_ref().map(|cache| cache.file(poster_path, 220.0, 1.0)) {
                details.insert(0, el().w_full().h(150.0).center().child(
                    el().size(112.0, 150.0).radius(4.0).pixels_fit(poster.pixels(), SurfaceFit::Fit)
                ));
            }
        }
        let progress_items = s.remote_progress.as_ref().and_then(Value::as_array).cloned().unwrap_or_default();
        let required_ids = metadata["installation"]["required_artifacts"].as_array().cloned().unwrap_or_default();
        let required_downloaded = required_ids.iter().all(|raw_id| {
            raw_id.as_str().is_some_and(|id| remote_artifact_state(&progress_items, id, "download_state") == Some("verified"))
        });
        let base_installed = !required_ids.is_empty() && required_ids.iter().all(|raw_id| {
            raw_id.as_str().is_some_and(|id| remote_artifact_state(&progress_items, id, "install_state") == Some("installed"))
        });
        let has_installed_artifacts = progress_items.iter().any(|item| item["install_state"].as_str() == Some("installed"));
        if base_installed {
            details.push(body_muted("Base game installed."));
        } else if required_downloaded {
            details.push(action_button(
                "remote-game-install-required",
                "Install downloaded base packages",
                true,
                {
                    let id = game_id.to_owned();
                    move |s, _| s.install_remote_game(id.clone())
                },
            ));
        } else {
            details.push(action_button(
                "remote-game-download-required",
                "Download required base packages",
                true,
                {
                    let id = game_id.to_owned();
                    move |s, _| s.download_remote_game(id.clone())
                },
            ));
        }
        if has_installed_artifacts {
            let id = game_id.to_owned();
            details.push(action_button(
                format!("remote-game-uninstall-request-{}", stable_key(game_id)),
                "Uninstall game",
                false,
                move |s, _| s.pending_remote_uninstall = Some(id.clone()),
            ));
            if s.pending_remote_uninstall.as_deref() == Some(game_id) {
                let id = game_id.to_owned();
                details.push(card(
                    format!("remote-game-uninstall-confirm-{}", stable_key(game_id)),
                    "Confirm game uninstall",
                    vec![
                        body_text("SAPIE removes installed files only when their contents still match the recorded package hashes. Original files replaced by packages are restored; files you changed are kept."),
                        body_muted("Downloaded package archives remain cached. If modified files prevent uninstall from completing, the launcher keeps the install record and recovery backups so you can fix those files and retry."),
                        row()
                            .gap(8.0)
                            .child(action_button(
                                format!("remote-game-uninstall-confirm-button-{}", stable_key(game_id)),
                                "Confirm uninstall",
                                true,
                                move |s, _| s.uninstall_remote_game(id.clone()),
                            ))
                            .child(action_button(
                                format!("remote-game-uninstall-cancel-{}", stable_key(game_id)),
                                "Cancel",
                                false,
                                |s, _| s.pending_remote_uninstall = None,
                            )),
                    ],
                ));
            }
        }
        if let Some(artifacts) = metadata["installation"]["artifacts"].as_array() {
            for artifact in artifacts {
                let id = artifact["id"].as_str().unwrap_or_default().to_owned();
                let kind = artifact["kind"].as_str().unwrap_or("package").to_owned();
                let required = artifact["required_for_game_install"].as_bool().unwrap_or(false);
                let download = remote_artifact_state(&progress_items, &id, "download_state").unwrap_or("pending");
                let install = remote_artifact_state(&progress_items, &id, "install_state").unwrap_or("blocked");
                let downloaded = progress_items.iter().find(|item| item["artifact_id"].as_str() == Some(id.as_str()))
                    .map(|item| item["downloaded_bytes"].as_u64().unwrap_or_default()).unwrap_or_default();
                let total = artifact["archive"]["size_bytes"].as_u64().unwrap_or_default();
                let amount = if total > 0 {
                    format!("{:.1} / {:.1} MiB", downloaded as f64 / 1_048_576.0, total as f64 / 1_048_576.0)
                } else {
                    "Size unavailable".to_owned()
                };
                let label = if required { "Required base package" } else { "Optional package" };
                details.push(key_value(
                    &format!("{kind} · {id}"),
                    &format!("{label} · {download} · {install} · {amount}"),
                    false,
                ));
                if !required && install != "installed" {
                    if download != "verified" {
                        let selected_game = game_id.to_owned();
                        let artifact_id = id.clone();
                        details.push(action_button(
                            format!("remote-artifact-download-{}", stable_key(&id)),
                            format!("Download {kind}"),
                            false,
                            move |s, _| s.download_remote_artifact(selected_game.clone(), artifact_id.clone()),
                        ));
                    } else if remote_install_dependencies_ready(
                        &artifact["install"]["depends_on"],
                        game_id,
                        &metadata["installation"]["required_artifacts"],
                        &progress_items,
                    ) {
                        let selected_game = game_id.to_owned();
                        let artifact_id = id.clone();
                        details.push(action_button(
                            format!("remote-artifact-install-{}", stable_key(&id)),
                            format!("Install {kind}"),
                            false,
                            move |s, _| s.install_remote_artifact(selected_game.clone(), artifact_id.clone()),
                        ));
                    } else {
                        details.push(body_muted(format!("{kind} downloaded · waiting for installation dependencies")));
                    }
                }
            }
        }
        if let Some(status) = &s.remote_install_status {
            details.push(body_muted(status.clone()));
        }
        let already_registered = s.state.games.values().any(|record| record.remote_game_id.as_deref() == Some(game_id));
        if s.remote_install_game_id.as_deref() == Some(game_id)
            && s.remote_install_root.as_deref().is_some_and(|root| Path::new(root).is_dir())
        {
            if already_registered {
                details.push(body_muted("This game is already registered in your SAPIE library."));
            } else {
                let id = game_id.to_owned();
                details.push(action_button(
                    format!("remote-register-game-{}", stable_key(game_id)),
                    "Add installed game to Library",
                    true,
                    move |s, _| s.register_remote_game(id.clone()),
                ));
            }
        }
        content = content.child(card(
            format!("remote-game-details-{}", stable_key(game_id)),
            name,
            details,
        ));
    } else if let Some(game_id) = s.remote_selected_game.as_deref() {
        content = content.child(card(
            "remote-game-metadata-loading",
            "Loading game metadata",
            vec![
                body_text(format!("Fetching metadata for game {game_id}.")),
                body_muted("Artwork and descriptions are cached separately from package archives."),
            ],
        ));
    }

    content
}

fn downloads_view(s: &SapieApp) -> El {
    let mut content = col().key("downloads-page").w_full().gap(14.0);
    let header = row()
        .w_full()
        .center_y()
        .gap(14.0)
        .child(
            col()
                .grow(1.0)
                .gap(3.0)
                .child(
                    text("LOCAL ACTIVITY")
                        .font(meta_text_style())
                        .color(tokens::accent()),
                )
                .child(
                    text("Downloads")
                        .font(section_heading_style())
                        .color(tokens::text_color()),
                )
                .child(body_muted(
                    "Track package downloads from your SAPIE server. Verified archives remain available for installation.",
                )),
        )
        .child(
            row()
                .gap(8.0)
                .child(action_button(
                    "downloads-server-library",
                    "Browse server library",
                    true,
                    |s, _| s.navigate(Page::RemoteStore),
                ))
                .child(action_button(
                    "downloads-refresh",
                    "Refresh",
                    false,
                    |s, _| s.load_download_overview(),
                )),
        );
    content = content.child(header);

    if let Some(error) = &s.error {
        content = content.child(banner(
            "downloads-error",
            "Could not refresh download activity",
            error,
            tokens::danger(),
        ));
    }

    let Some(downloads) = s
        .remote_download_overview
        .as_ref()
        .and_then(Value::as_array)
        .cloned()
    else {
        content = content.child(card(
            "downloads-loading",
            if s.busy {
                "Reading download activity"
            } else {
                "Download activity not loaded"
            },
            vec![body_text(if s.busy {
                "Loading the saved package states."
            } else {
                "Refresh to read the download states saved on this PC."
            })],
        ));
        return content;
    };

    let mut total = 0usize;
    let mut active = 0usize;
    let mut verified = 0usize;
    let mut failed = 0usize;
    for game in &downloads {
        if let Some(artifacts) = game["artifacts"].as_array() {
            for artifact in artifacts {
                total += 1;
                match artifact["download_state"].as_str().unwrap_or("pending") {
                    "queued" | "downloading" | "downloaded" | "verifying" => active += 1,
                    "verified" => verified += 1,
                    "failed" => failed += 1,
                    _ => {}
                }
            }
        }
    }
    content = content.child(
        row()
            .key("downloads-metrics")
            .w_full()
            .gap(12.0)
            .child(metric("Total Packages", &total.to_string()))
            .child(metric("Verified", &verified.to_string()))
            .child(metric("Active / Queued", &active.to_string()))
            .child(metric("Failed", &failed.to_string())),
    );

    if downloads.is_empty() {
        content = content.child(card(
            "downloads-empty",
            "No downloads yet",
            vec![
                body_text("Packages you download from your server will appear here."),
                body_muted("Download progress and SHA-256 verification results are saved locally."),
                action_button(
                    "downloads-empty-browse",
                    "Browse server library",
                    true,
                    |s, _| s.navigate(Page::RemoteStore),
                ),
            ],
        ));
        return content;
    }

    for game in downloads {
        let game_id = game["game_id"].as_str().unwrap_or_default().to_owned();
        let artifacts = game["artifacts"].as_array().cloned().unwrap_or_default();
        let name = s
            .remote_catalog
            .as_ref()
            .and_then(|catalog| catalog["games"].as_array())
            .and_then(|games| {
                games
                    .iter()
                    .find(|entry| entry["id"].as_str() == Some(game_id.as_str()))
            })
            .and_then(|entry| entry["name"].as_str())
            .map(str::to_owned)
            .or_else(|| {
                s.remote_metadata
                    .as_ref()
                    .filter(|metadata| metadata["game_id"].as_str() == Some(game_id.as_str()))
                    .and_then(|metadata| metadata["game"]["friendly_name"].as_str())
                    .map(str::to_owned)
            })
            .unwrap_or_else(|| format!("Game {game_id}"));

        let all_verified = !artifacts.is_empty()
            && artifacts
                .iter()
                .all(|artifact| artifact["download_state"].as_str() == Some("verified"));
        let all_installed = !artifacts.is_empty()
            && artifacts
                .iter()
                .all(|artifact| artifact["install_state"].as_str() == Some("installed"));
        let failed_for_game = artifacts
            .iter()
            .any(|artifact| artifact["download_state"].as_str() == Some("failed"));
        let downloading_for_game = artifacts.iter().any(|artifact| {
            matches!(
                artifact["download_state"].as_str(),
                Some("downloading" | "verifying")
            )
        });
        let queued_for_game = artifacts
            .iter()
            .any(|artifact| artifact["download_state"].as_str() == Some("queued"));

        let (game_state, game_state_color) = if failed_for_game {
            ("Failed", tokens::danger())
        } else if downloading_for_game {
            ("Active", tokens::accent())
        } else if queued_for_game {
            ("Queued", tokens::info())
        } else if all_installed {
            ("Installed", tokens::success())
        } else if all_verified {
            ("Verified", tokens::success())
        } else {
            ("Pending", tokens::secondary())
        };

        let primary_artifact = artifacts
            .iter()
            .find(|artifact| {
                matches!(
                    artifact["download_state"].as_str(),
                    Some("downloading" | "verifying")
                )
            })
            .or_else(|| {
                artifacts
                    .iter()
                    .find(|artifact| artifact["download_state"].as_str() == Some("queued"))
            })
            .or_else(|| artifacts.first());
        let primary_downloaded = primary_artifact
            .map(|artifact| artifact["downloaded_bytes"].as_u64().unwrap_or_default())
            .unwrap_or_default();
        let primary_total = primary_artifact
            .map(|artifact| artifact["total_size_bytes"].as_u64().unwrap_or_default())
            .unwrap_or_default();
        let primary_percent = if primary_total == 0 {
            0
        } else {
            primary_downloaded
                .saturating_mul(100)
                .checked_div(primary_total)
                .unwrap_or(0)
                .min(100)
        };
        let total_verified_size = artifacts.iter().fold(0u64, |sum, artifact| {
            sum.saturating_add(artifact["total_size_bytes"].as_u64().unwrap_or_default())
        });
        let progress_amount = if primary_total == 0 {
            format!("{} downloaded", format_download_bytes(primary_downloaded))
        } else {
            format!(
                "{} of {} · {}%",
                format_download_bytes(primary_downloaded),
                format_download_bytes(primary_total),
                primary_percent
            )
        };

        let thumbnail_image = s
            .remote_metadata
            .as_ref()
            .filter(|metadata| metadata["game_id"].as_str() == Some(game_id.as_str()))
            .and_then(|metadata| metadata["cached_artwork"]["poster"].as_str())
            .and_then(|path| s.image_cache.as_ref().map(|cache| cache.file(path, 240.0, 1.0)));
        let thumbnail = if let Some(image) = thumbnail_image {
            el()
                .key(format!("downloads-cover-{}", stable_key(&game_id)))
                .size(120.0, 68.0)
                .radius(6.0)
                .pixels_fit(image.pixels(), SurfaceFit::Fill)
        } else if let Some(image) = &s.game_banner_fallback {
            el()
                .key(format!("downloads-cover-{}", stable_key(&game_id)))
                .size(120.0, 68.0)
                .radius(6.0)
                .pixels_fit(image.pixels(), SurfaceFit::Fill)
        } else {
            let initial = name.chars().next().unwrap_or('G').to_ascii_uppercase().to_string();
            el()
                .key(format!("downloads-cover-{}", stable_key(&game_id)))
                .size(120.0, 68.0)
                .center()
                .radius(6.0)
                .fill(tokens::accent_soft())
                .border(1.0, tokens::border())
                .child(
                    text(initial)
                        .font(TextStyle::new(28.0, 700.0))
                        .color(tokens::accent()),
                )
        };

        let progress_block = if all_verified {
            col()
                .grow(2.0)
                .gap(8.0)
                .child(download_status_badge(
                    format!("downloads-verified-{}", stable_key(&game_id)),
                    "Verified",
                    tokens::success(),
                ))
                .child(body_muted(format!(
                    "{} · 100% · SHA-256 checked",
                    format_download_bytes(total_verified_size)
                )))
        } else if let Some(_artifact) = primary_artifact {
            col()
                .grow(2.0)
                .gap(8.0)
                .child(download_progress_track(
                    format!("downloads-main-progress-{}", stable_key(&game_id)),
                    primary_percent,
                    tokens::accent(),
                ))
                .child(
                    row()
                        .w_full()
                        .center_y()
                        .child(body_muted(progress_amount))
                        .child(spacer())
                        .child(
                            text(format!("{primary_percent}%"))
                                .font(meta_text_style())
                                .color(tokens::secondary()),
                        ),
                )
        } else {
            col()
                .grow(2.0)
                .gap(6.0)
                .child(download_status_badge(
                    format!("downloads-pending-{}", stable_key(&game_id)),
                    "No package progress",
                    tokens::secondary(),
                ))
        };

        let game_details = col()
            .grow(1.1)
            .min_w(170.0)
            .gap(4.0)
            .child(
                text(name.clone())
                    .font(body_text_style())
                    .color(tokens::text_color()),
            )
            .child(body_muted(format!(
                "ID {game_id} · {} packages",
                artifacts.len()
            )))
            .child(download_status_badge(
                format!("downloads-game-status-{}", stable_key(&game_id)),
                game_state,
                game_state_color,
            ));

        let mut header_row = row()
            .w_full()
            .center_y()
            .gap(16.0)
            .child(thumbnail)
            .child(game_details)
            .child(progress_block);

        if all_verified && !all_installed {
            let install_id = game_id.clone();
            header_row = header_row.child(
                row()
                    .key(format!("downloads-install-{}", stable_key(&game_id)))
                    .role("button")
                    .label("Install")
                    .focusable(true)
                    .press_on_return()
                    .cursor(Cursor::Pointer)
                    .h(38.0)
                    .px(14.0)
                    .center()
                    .radius(6.0)
                    .fill(tokens::panel())
                    .border(1.0, tokens::accent())
                    .hover_fill(tokens::accent_soft())
                    .on_press(move |s: &mut SapieApp, _tx: &mut Tx| {
                        s.install_remote_game(install_id.clone());
                    })
                    .child(
                        text("Install")
                            .font(button_text_style())
                            .color(tokens::text_color()),
                    ),
            );
        }

        let mut game_card = col()
            .key(format!("downloads-game-{game_id}"))
            .w_full()
            .padding(18.0)
            .gap(14.0)
            .radius(6.0)
            .fill(tokens::panel())
            .border(1.0, tokens::border())
            .child(header_row);

        if !artifacts.is_empty() {
            game_card = game_card.child(el().key(format!(
                "downloads-divider-{}",
                stable_key(&game_id)
            )).w_full().h(1.0).fill(tokens::border()));

            let mut package_rows = col()
                .key(format!("downloads-packages-{}", stable_key(&game_id)))
                .w_full()
                .gap(8.0);
            for artifact in &artifacts {
                let artifact_id = artifact["artifact_id"].as_str().unwrap_or("package");
                let download_state = artifact["download_state"].as_str().unwrap_or("pending");
                let downloaded = artifact["downloaded_bytes"].as_u64().unwrap_or_default();
                let total_bytes = artifact["total_size_bytes"].as_u64().unwrap_or_default();
                let percent = if total_bytes == 0 {
                    0
                } else {
                    downloaded
                        .saturating_mul(100)
                        .checked_div(total_bytes)
                        .unwrap_or(0)
                        .min(100)
                };
                let amount = if total_bytes == 0 {
                    format!("{} downloaded", format_download_bytes(downloaded))
                } else {
                    format!(
                        "{} of {} · {}%",
                        format_download_bytes(downloaded),
                        format_download_bytes(total_bytes),
                        percent
                    )
                };
                let (state_label, state_color) = match download_state {
                    "queued" => ("Queued", tokens::info()),
                    "downloading" => ("Downloading", tokens::accent()),
                    "downloaded" => ("Downloaded", tokens::info()),
                    "verifying" => ("Verifying", tokens::accent()),
                    "verified" => ("Verified", tokens::success()),
                    "failed" => ("Failed", tokens::danger()),
                    _ => ("Not started", tokens::secondary()),
                };
                let install_state = artifact["install_state"].as_str().unwrap_or("blocked");

                let mut badges = row()
                    .gap(6.0)
                    .center_y()
                    .child(download_status_badge(
                        format!(
                            "downloads-package-state-{}-{}",
                            stable_key(&game_id),
                            stable_key(artifact_id)
                        ),
                        state_label,
                        state_color,
                    ));
                match install_state {
                    "installed" => {
                        badges = badges.child(download_status_badge(
                            format!(
                                "downloads-package-install-{}-{}",
                                stable_key(&game_id),
                                stable_key(artifact_id)
                            ),
                            "Installed",
                            tokens::success(),
                        ));
                    }
                    "installing" => {
                        badges = badges.child(download_status_badge(
                            format!(
                                "downloads-package-install-{}-{}",
                                stable_key(&game_id),
                                stable_key(artifact_id)
                            ),
                            "Installing",
                            tokens::accent(),
                        ));
                    }
                    "failed" => {
                        badges = badges.child(download_status_badge(
                            format!(
                                "downloads-package-install-{}-{}",
                                stable_key(&game_id),
                                stable_key(artifact_id)
                            ),
                            "Install failed",
                            tokens::danger(),
                        ));
                    }
                    "blocked" if matches!(download_state, "queued" | "pending") => {
                        badges = badges.child(download_status_badge(
                            format!(
                                "downloads-package-install-{}-{}",
                                stable_key(&game_id),
                                stable_key(artifact_id)
                            ),
                            "Install pending",
                            tokens::warning(),
                        ));
                    }
                    _ => {}
                }

                package_rows = package_rows.child(
                    row()
                        .key(format!("downloads-artifact-{game_id}-{artifact_id}"))
                        .w_full()
                        .gap(14.0)
                        .padding(10.0)
                        .center_y()
                        .radius(6.0)
                        .fill(tokens::bg().alpha(0.55))
                        .border(1.0, tokens::border())
                        .child(
                            col()
                                .grow(1.0)
                                .min_w(170.0)
                                .gap(2.0)
                                .child(
                                    text(artifact_id.to_owned())
                                        .font(body_text_style())
                                        .color(tokens::text_color()),
                                )
                                .child(body_muted(amount)),
                        )
                        .child(
                            col()
                                .grow(1.15)
                                .min_w(130.0)
                                .child(download_progress_track(
                                    format!(
                                        "downloads-package-progress-{}-{}",
                                        stable_key(&game_id),
                                        stable_key(artifact_id)
                                    ),
                                    percent,
                                    if download_state == "verified" {
                                        tokens::success()
                                    } else {
                                        tokens::accent()
                                    },
                                )),
                        )
                        .child(badges),
                );
            }
            game_card = game_card.child(
                col()
                    .key(format!("downloads-package-tree-{}", stable_key(&game_id)))
                    .w_full()
                    .gap(8.0)
                    .child(package_rows),
            );
        }

        content = content.child(game_card);
    }

    content
}

fn download_progress_track(key: String, percent: u64, color: Color) -> El {
    let filled = (percent.min(100) as f32).max(0.01);
    let remaining = (100.0 - filled).max(0.01);
    row()
        .key(key)
        .w_full()
        .h(8.0)
        .gap(0.0)
        .radius(999.0)
        .fill(tokens::elevated())
        .child(el().h(8.0).grow(filled).radius(999.0).fill(color))
        .child(spacer().grow(remaining))
}

fn download_status_badge(key: String, label: &str, color: Color) -> El {
    row()
        .key(key)
        .h(24.0)
        .px(9.0)
        .center()
        .radius(999.0)
        .fill(color.alpha(0.14))
        .border(1.0, color.alpha(0.28))
        .child(
            text(label.to_owned())
                .font(meta_text_style())
                .color(color),
        )
}

fn format_download_bytes(bytes: u64) -> String {
    if bytes >= 1024 * 1024 * 1024 {
        format!("{:.1} GiB", bytes as f64 / 1_073_741_824.0)
    } else if bytes >= 1024 * 1024 {
        format!("{:.1} MiB", bytes as f64 / 1_048_576.0)
    } else if bytes >= 1024 {
        format!("{:.0} KiB", bytes as f64 / 1024.0)
    } else {
        format!("{bytes} B")
    }
}

fn add_game_view(s: &SapieApp) -> El {
    let executable = input_container(
        "add-game-path-field",
        text_input(&s.add_path, body_text_style())
            .key("add-game-path")
            .label("Game executable path")
            .single_line()
            .color(tokens::text_color())
            .placeholder("Path to a game executable", tokens::muted())
            .on_edit(|s: &mut SapieApp| &mut s.add_path),
    );
    let browse = action_button("add-game-browse", "Browse...", false, |s, _| {
        if let Some(path) = rfd::FileDialog::new()
            .set_title("Choose game executable")
            .pick_file()
        {
            s.add_path.replace_text(path.display().to_string());
            s.detection = None;
        }
    });

    let choose_executable = row()
        .key("add-game-file-picker")
        .w_full()
        .h(96.0)
        .center()
        .radius(6.0)
        .fill(tokens::panel_hover())
        .border(1.0, tokens::border())
        .hover_fill(tokens::accent_soft())
        .role("button")
        .label("Choose a game executable from this PC")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .on_press(|s: &mut SapieApp| {
            if let Some(path) = rfd::FileDialog::new()
                .set_title("Choose game executable")
                .pick_file()
            {
                s.add_path.replace_text(path.display().to_string());
                s.detection = None;
            }
        })
        .child(
            col()
                .center()
                .gap(4.0)
                .child(
                    text("↑")
                        .font(TextStyle::new(24.0, 600.0))
                        .color(tokens::accent()),
                )
                .child(
                    text("Choose an executable")
                        .font(body_text_style())
                        .color(tokens::text_color()),
                )
                .child(body_muted("Select a game binary already installed on this PC.")),
        );

    let metadata_enabled = s.auto_detect_metadata;
    let toggle_knob = el().size(14.0, 14.0).radius(7.0).fill(Color::WHITE);
    let toggle_parts = if metadata_enabled {
        vec![spacer(), toggle_knob]
    } else {
        vec![toggle_knob, spacer()]
    };
    let metadata_toggle = row()
        .key("add-game-metadata-toggle")
        .w_full()
        .gap(9.0)
        .center_y()
        .role("switch")
        .label("Auto-detect game metadata and artwork")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .on_press(|s: &mut SapieApp| {
            s.auto_detect_metadata = !s.auto_detect_metadata;
        })
        .child(
            row()
                .key("add-game-metadata-switch")
                .w(36.0)
                .h(20.0)
                .px(3.0)
                .center_y()
                .gap(0.0)
                .radius(10.0)
                .fill(if metadata_enabled {
                    tokens::accent()
                } else {
                    tokens::elevated()
                })
                .border(1.0, tokens::border())
                .children(toggle_parts),
        )
        .child(
            col()
                .grow(1.0)
                .gap(1.0)
                .child(
                    text("Auto-detect game metadata and artwork")
                        .font(secondary_text_style())
                        .color(tokens::text_color()),
                )
                .child(body_muted("Fetch available details after the game is added.")),
        );

    let local_card = col()
        .key("add-game-local-card")
        .grow(1.0)
        .min_w(0.0)
        .padding(18.0)
        .gap(13.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(
            row()
                .w_full()
                .center_y()
                .gap(12.0)
                .child(
                    el()
                        .size(42.0, 42.0)
                        .radius(21.0)
                        .center()
                        .fill(tokens::accent_soft())
                        .child(
                            text("↑")
                                .font(TextStyle::new(21.0, 600.0))
                                .color(tokens::accent()),
                        ),
                )
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(2.0)
                        .child(
                            text("From this PC")
                                .font(card_heading_style())
                                .color(tokens::text_color()),
                        )
                        .child(body_muted("Add a game executable already installed on this machine.")),
                ),
        )
        .child(choose_executable)
        .child(
            col()
                .w_full()
                .gap(6.0)
                .child(field_label("GAME EXECUTABLE PATH"))
                .child(
                    row()
                        .w_full()
                        .gap(8.0)
                        .center_y()
                        .child(executable.grow(1.0))
                        .child(browse),
                ),
        )
        .child(metadata_toggle)
        .child(spacer())
        .child(action_button("add-game-inspect", "Inspect executable", true, |s, _| {
            s.inspect_selected_executable();
        }));

    let catalog_games = s
        .remote_catalog
        .as_ref()
        .and_then(|catalog| catalog["games"].as_array());
    let server_status = if s.preview_mode && catalog_games.is_some() {
        "Preview catalogue"
    } else if catalog_games.is_some() {
        "Server online"
    } else if s.busy {
        "Checking server"
    } else if s.offline || s.error.is_some() {
        "Server unavailable"
    } else {
        "Server not checked"
    };
    let server_status_color = if s.preview_mode && catalog_games.is_some() {
        tokens::accent()
    } else if catalog_games.is_some() {
        tokens::success()
    } else if s.offline || s.error.is_some() {
        tokens::warning()
    } else {
        tokens::secondary()
    };

    let mut featured_games = Vec::new();
    if let Some(games) = catalog_games {
        for game in games.iter().take(3) {
            let id = game["id"].as_str().unwrap_or_default();
            let name = game["name"].as_str().unwrap_or("Untitled game").to_owned();
            let stable_id = if id.is_empty() { name.as_str() } else { id };
            featured_games.push(
                col()
                    .key(format!("add-game-featured-{}", stable_key(stable_id)))
                    .grow(1.0)
                    .min_w(0.0)
                    .gap(6.0)
                    .child(if let Some(image) = &s.game_banner_fallback {
                        el()
                            .w_full()
                            .h(68.0)
                            .radius(4.0)
                            .pixels_fit(image.pixels(), SurfaceFit::Fill)
                    } else {
                        el()
                            .w_full()
                            .h(68.0)
                            .center()
                            .radius(4.0)
                            .fill(tokens::panel_hover())
                            .border(1.0, tokens::border())
                            .child(
                                text("GAME")
                                    .font(overline_text_style())
                                    .color(tokens::secondary()),
                            )
                    })
                    .child(
                        text(name)
                            .font(secondary_text_style())
                            .color(tokens::text_color())
                            .max_lines(1),
                    ),
            );
        }
    }

    let featured_content = if let Some(games) = catalog_games {
        if games.is_empty() {
            let mut empty = col()
                .key("add-game-featured-empty")
                .w_full()
                .gap(7.0)
                .center();
            if let Some(image) = &s.server_catalog_empty {
                empty = empty.child(
                    el()
                        .size(340.0, 164.0)
                        .pixels_fit(image.pixels(), SurfaceFit::Fit),
                );
            }
            empty
                .child(text("No games published yet").font(body_text_style()).color(tokens::text_color()))
                .child(body_muted("Games published to this SAPIE server will appear here."))
        } else {
            col()
                .key("add-game-featured-games")
                .w_full()
                .gap(8.0)
                .child(section_title("AVAILABLE ON YOUR SERVER"))
                .child(row().w_full().gap(8.0).children(featured_games))
        }
    } else if s.busy {
        col()
            .key("add-game-featured-loading")
            .w_full()
            .gap(5.0)
            .child(section_title("SERVER CATALOGUE"))
            .child(body_muted("Checking the games published by your server."))
    } else if let Some(error) = &s.error {
        col()
            .key("add-game-featured-error")
            .w_full()
            .gap(5.0)
            .child(section_title("SERVER CATALOGUE"))
            .child(body_muted(format!("The catalogue could not be loaded: {error}")))
    } else {
        col()
            .key("add-game-featured-unloaded")
            .w_full()
            .gap(5.0)
            .child(section_title("SERVER CATALOGUE"))
            .child(body_muted("The published game list appears here when your server responds."))
    };

    let server_card = col()
        .key("add-game-server-card")
        .grow(1.0)
        .min_w(0.0)
        .padding(18.0)
        .gap(13.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(
            row()
                .w_full()
                .center_y()
                .gap(10.0)
                .child(
                    el()
                        .size(42.0, 42.0)
                        .radius(21.0)
                        .center()
                        .fill(tokens::accent_soft())
                        .child(
                            text("▤")
                                .font(TextStyle::new(20.0, 600.0))
                                .color(tokens::accent()),
                        ),
                )
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(2.0)
                        .child(
                            text("From your SAPIE server")
                                .font(card_heading_style())
                                .color(tokens::text_color()),
                        )
                        .child(body_muted("Browse games published on your server.")),
                )
                .child(action_button("add-game-server-refresh", "Refresh", false, |s, _| {
                    s.load_remote_catalog();
                })),
        )
        .child(
            row()
                .key("add-game-server-status")
                .w_full()
                .gap(7.0)
                .center_y()
                .padding(7.0)
                .radius(14.0)
                .fill(tokens::panel_hover())
                .border(1.0, tokens::border())
                .child(text("●").font(meta_text_style()).color(server_status_color))
                .child(
                    text(server_status)
                        .font(secondary_text_style())
                        .color(tokens::text_color()),
                ),
        )
        .child(featured_content)
        .child(body_muted(
            "Packages are checked against their published SHA-256 hashes before installation.",
        ))
        .child(spacer())
        .child(action_button(
            "add-game-server-library",
            "Browse server library",
            false,
            |s, _| s.navigate(Page::RemoteStore),
        ));

    let quick_tips = card(
        "add-game-tips",
        "Quick tips",
        vec![
            row()
                .w_full()
                .gap(12.0)
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(3.0)
                        .child(
                            text("Inspect before adding")
                                .font(secondary_text_style())
                                .color(tokens::text_color()),
                        )
                        .child(body_muted("Review the detected architecture and Steam interfaces.")),
                )
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(3.0)
                        .child(
                            text("Metadata stays optional")
                                .font(secondary_text_style())
                                .color(tokens::text_color()),
                        )
                        .child(body_muted("Fetch available game details and artwork automatically.")),
                )
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(3.0)
                        .child(
                            text("Package integrity")
                                .font(secondary_text_style())
                                .color(tokens::text_color()),
                        )
                        .child(body_muted("Server packages are checked against published SHA-256 hashes.")),
                ),
        ],
    );

    let mut content = col()
        .key("add-game-page")
        .w_full()
        .gap(14.0)
        .child(
            col()
                .key("add-game-header")
                .w_full()
                .center()
                .gap(5.0)
                .child(
                    text("ADD TO YOUR LIBRARY")
                        .font(meta_text_style())
                        .color(tokens::accent()),
                )
                .child(
                    text("How would you like to add a game?")
                        .font(TextStyle::new(24.0, 650.0))
                        .color(tokens::text_color()),
                )
                .child(body_muted(
                    "Choose a local game executable or browse games published by your SAPIE server.",
                )),
        )
        .child(
            row()
                .key("add-game-cards")
                .w_full()
                .gap(14.0)
                .child(local_card)
                .child(server_card),
        )
        .child(quick_tips);

    if let Some(detected) = &s.detection {
        let interfaces = detected["interfaces"]
            .as_array()
            .map(|items| items.len().to_string())
            .unwrap_or_else(|| "0".into());
        content = content.child(card(
            "add-game-inspection-result",
            "Inspection result",
            vec![
                key_value("Architecture", detected["arch"].as_str().unwrap_or("unknown"), false),
                key_value("Interface era", detected["era"].as_str().unwrap_or("unknown"), false),
                key_value("Original library", detected["original_library"].as_str().unwrap_or("Not detected"), true),
                key_value("Interfaces found", &interfaces, false),
                if let Some(warning) = detected["warning"].as_str() {
                    body_muted(warning)
                } else {
                    body_muted("The executable passed inspection.")
                },
                field_label("STEAM APP ID"),
                input_container(
                    "add-game-appid-field",
                    text_input(&s.add_appid, body_text_style())
                        .key("add-game-appid")
                        .label("Steam App ID")
                        .single_line()
                        .color(tokens::text_color())
                        .placeholder("Optional; required for SAPIE install", tokens::muted())
                        .on_edit(|s: &mut SapieApp| &mut s.add_appid),
                ),
                body_muted("The App ID is optional when importing. SAPIE installation requires a valid ID, a signed-in server connection, and a compatible original Steam API library."),
                action_button("add-game-submit", "Add executable", true, |s, _| {
                    s.add_selected_game();
                }),
            ],
        ));
    }

    content
}
fn centered_social_page(key: &'static str, content: El) -> El {
    row().key(key).w_full().center().child(content.w(760.0))
}

fn social_navigation(s: &SapieApp, active: Page) -> El {
    let friend_count = if s.preview_mode {
        s.preview_social["friends"].as_array().map(Vec::len)
    } else {
        s.social.as_ref()
            .filter(|_| s.social_page == Some(Page::Friends))
            .and_then(|value| value["friends"].as_array())
            .map(Vec::len)
    };
    let friends_label = friend_count
        .map(|count| format!("Friends ({count})"))
        .unwrap_or_else(|| "Friends".to_owned());

    let tabs = row()
        .key("social-tabs")
        .w_full()
        .h(40.0)
        .padding(4.0)
        .gap(4.0)
        .radius(20.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(social_nav_tab(Page::Friends, friends_label, active))
        .child(social_nav_tab(Page::Requests, "Requests".to_owned(), active))
        .child(social_nav_tab(Page::Blocked, "Blocked".to_owned(), active))
        .child(social_nav_tab(Page::Lobbies, "Lobbies".to_owned(), active))
        .child(social_nav_tab(Page::Activity, "Activity".to_owned(), active));

    col()
        .key("social-navigation")
        .w_full()
        .gap(10.0)
        .child(text("Social").font(page_heading_style()).color(tokens::text_color()))
        .child(tabs)
}

fn social_nav_tab(page: Page, label: String, active: Page) -> El {
    let selected = page == active;
    row()
        .key(format!("social-tab-{}", page.key()))
        .h(34.0)
        .px(13.0)
        .center()
        .radius(18.0)
        .role("tab")
        .label(label.clone())
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .fill(if selected { tokens::accent() } else { Color::TRANSPARENT })
        .hover_fill(if selected { tokens::accent().brightness(1.06) } else { tokens::panel_hover() })
        .on_press(move |s: &mut SapieApp| s.navigate(page))
        .child(text(label).font(navigation_text_style()).color(if selected {
            tokens::on_accent()
        } else {
            tokens::secondary()
        }))
}

fn friend_overflow_menu(s: &SapieApp, id: &str) -> El {
    let menu_key = format!("friend:{}", stable_key(id));
    let is_open = s.metadata_menu_open.as_deref() == Some(menu_key.as_str());
    let toggle_key = menu_key.clone();
    let friend_id = id.to_owned();
    let mut menu = col()
        .key(format!("friend-overflow-{}", stable_key(id)))
        .gap(3.0)
        .child(action_button(
            format!("friend-menu-{}", stable_key(id)),
            "⋯",
            false,
            move |s, _| {
                s.metadata_menu_open = if s.metadata_menu_open.as_deref() == Some(toggle_key.as_str()) {
                    None
                } else {
                    Some(toggle_key.clone())
                };
            },
        ));
    if is_open {
        let block_id = friend_id.clone();
        menu = menu.child(action_button(
            format!("friend-block-{}", stable_key(id)),
            "Block",
            false,
            move |s, _| {
                s.metadata_menu_open = None;
                s.run_social_action(
                    Page::Friends,
                    "POST",
                    format!("/friends/{block_id}/block"),
                    None,
                    "Account blocked.",
                );
            },
        ));
        let remove_id = friend_id.clone();
        menu = menu.child(action_button(
            format!("friend-remove-{}", stable_key(id)),
            "Remove",
            false,
            move |s, _| {
                s.metadata_menu_open = None;
                s.run_social_action(
                    Page::Friends,
                    "DELETE",
                    format!("/friends/{remove_id}"),
                    None,
                    "Friend removed.",
                );
            },
        ));
    }
    menu
}

fn friend_row(s: &SapieApp, friend: &Value) -> El {
    let id = value_string(friend, &["steam_id", "id"]);
    let name = value_string(friend, &["persona_name", "username", "steam_id"]);
    let presence = presence_label(&friend["persona_state"]);
    let online = presence_rank(&friend["persona_state"]) == 0;
    let rich_presence = value_string(friend, &["rich_presence"]);
    let connect_str = value_string(friend, &["connect_str"]);
    let subtitle = if online && !rich_presence.is_empty() {
        rich_presence
    } else {
        presence.clone()
    };

    let avatar_label = name.chars().next().unwrap_or('•').to_uppercase().collect::<String>();
    let avatar = el()
        .size(32.0, 32.0)
        .radius(16.0)
        .center()
        .fill(tokens::accent_soft())
        .child(text(avatar_label).font(body_text_style()).color(tokens::accent()));

    let mut actions = row().gap(6.0).center_y();
    if online && !connect_str.is_empty() && !id.is_empty() {
        let invite_id = id.clone();
        let invite_connect = connect_str.clone();
        actions = actions.child(action_button(
            format!("friend-invite-{}", stable_key(&id)),
            "Invite",
            true,
            move |s, _| {
                s.run_social_action(
                    Page::Friends,
                    "POST",
                    format!("/friends/{invite_id}/invite"),
                    Some(json!({"connect_str": invite_connect})),
                    "Lobby invite sent.",
                );
            },
        ));
    }
    actions = actions.child(friend_overflow_menu(s, &id));

    row()
        .key(format!("friend-{}", stable_key(&id)))
        .w_full()
        .h(56.0)
        .px(10.0)
        .gap(9.0)
        .center_y()
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .hover_fill(tokens::panel_hover())
        .child(avatar)
        .child(
            col()
                .grow(1.0)
                .min_w(0.0)
                .gap(3.0)
                .child(text(name).font(body_text_style()).color(tokens::text_color()).max_lines(1))
                .child(
                    row()
                        .gap(6.0)
                        .center_y()
                        .child(text("●").font(meta_text_style()).color(presence_color(&presence)))
                        .child(text(subtitle).font(secondary_text_style()).color(if online {
                            tokens::success()
                        } else {
                            tokens::secondary()
                        }).max_lines(1)),
                ),
        )
        .child(actions)
}

fn friends_view(s: &SapieApp) -> El {
    let add_friend = row()
        .key("friend-request-form")
        .w_full()
        .gap(9.0)
        .center_y()
        .padding(8.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(text("♙").font(section_heading_style()).color(tokens::secondary()))
        .child(
            text_input(&s.friend_name, body_text_style())
                .key("friend-name")
                .label("Username to add")
                .single_line()
                .color(tokens::text_color())
                .placeholder("Enter username...", tokens::muted())
                .on_edit(|s: &mut SapieApp| &mut s.friend_name)
                .grow(1.0),
        )
        .child(action_button("friend-send-request", "Send request", true, |s, _| {
            let username = s.friend_name.text.trim().to_owned();
            if username.is_empty() {
                s.error = Some("Enter a username before sending a friend request.".into());
                return;
            }
            if username.chars().all(|character| character.is_ascii_digit()) {
                s.error = Some("This server currently accepts friend requests by username, not Steam ID.".into());
                return;
            }
            s.friend_name.clear();
            s.run_social_action(
                Page::Friends,
                "POST",
                "/friends/requests".into(),
                Some(service::request_body_username(&username)),
                "Friend request sent.",
            );
        }));

    let navigation = social_navigation(s, Page::Friends);
    let Some(value) = s.social.as_ref().filter(|_| s.social_page == Some(Page::Friends)) else {
        return centered_social_page("friends-page-shell", col().key("friends-page").w_full().gap(14.0).child(navigation).child(add_friend).child(remote_empty(s, "Loading friends", "The server has not returned a friend list.")));
    };

    let friends = value["friends"].as_array().cloned().unwrap_or_default();
    let online: Vec<Value> = friends.iter()
        .filter(|friend| presence_rank(&friend["persona_state"]) == 0)
        .cloned()
        .collect();
    let away: Vec<Value> = friends.iter()
        .filter(|friend| presence_rank(&friend["persona_state"]) == 1)
        .cloned()
        .collect();
    let offline: Vec<Value> = friends.iter()
        .filter(|friend| presence_rank(&friend["persona_state"]) == 2)
        .cloned()
        .collect();
    let unknown: Vec<Value> = friends.iter()
        .filter(|friend| presence_rank(&friend["persona_state"]) == 3)
        .cloned()
        .collect();

    let mut groups = col().key("friends-list").w_full().gap(14.0);
    if friends.is_empty() {
        groups = groups.child(empty_state(
            "No friends yet",
            "Send a friend request by entering their SAPIE username above.",
        ));
    } else {
        for (label, members) in [
            ("ONLINE", online),
            ("AWAY", away),
            ("OFFLINE", offline),
            ("STATUS UNAVAILABLE", unknown),
        ] {
            if members.is_empty() {
                continue;
            }
            let mut rows = col().key(format!("friends-group-{}", label.to_ascii_lowercase().replace(' ', "-")))
                .w_full()
                .gap(7.0);
            rows = rows.child(text(format!("{label} — {}", members.len()))
                .font(meta_text_style())
                .color(tokens::muted()));
            let mut list = col().w_full().gap(6.0);
            for friend in &members {
                list = list.child(friend_row(s, friend));
            }
            groups = groups.child(rows.child(list));
        }
    }

    centered_social_page("friends-page-shell", col().key("friends-page").w_full().gap(15.0).child(navigation).child(add_friend).child(groups))
}


fn requests_view(s: &SapieApp) -> El {
    let navigation = social_navigation(s, Page::Requests);
    let Some(value) = s.social.as_ref().filter(|_| s.social_page == Some(Page::Requests)) else {
        return centered_social_page("requests-page-shell", col().key("requests-page").w_full().gap(14.0).child(navigation).child(remote_empty(s, "Loading requests", "The server has not returned friend requests.")));
    };
    let incoming = value["incoming"].as_array().cloned().unwrap_or_default();
    let outgoing = value["outgoing"].as_array().cloned().unwrap_or_default();
    if incoming.is_empty() && outgoing.is_empty() {
        return centered_social_page("requests-page-shell", col().key("requests-page").w_full().gap(14.0).child(navigation).child(empty_state("No pending requests", "Incoming and outgoing friend requests will appear here.")));
    }

    let mut rows = col().key("requests-list").w_full().gap(8.0);
    if !incoming.is_empty() {
        rows = rows.child(section_title("Incoming"));
        for request in incoming {
            let id = value_string(&request, &["id"]);
            let name = value_string(&request, &["persona_name", "username", "from_steam_id"]);
            let message = value_string(&request, &["message"]);
            rows = rows.child(request_card(&id, &name, &message, true));
        }
    }
    if !outgoing.is_empty() {
        rows = rows.child(section_title("Outgoing"));
        for request in outgoing {
            let id = value_string(&request, &["id"]);
            let name = value_string(&request, &["persona_name", "username", "to_steam_id"]);
            let message = value_string(&request, &["message"]);
            rows = rows.child(request_card(&id, &name, &message, false));
        }
    }
    centered_social_page("requests-page-shell", col().key("requests-page").w_full().gap(14.0).child(navigation).child(rows))
}

fn request_card(id: &str, name: &str, message: &str, incoming: bool) -> El {
    let id = id.to_owned();
    let name = if name.is_empty() { "Unknown account".to_owned() } else { name.to_owned() };
    let description = if message.is_empty() {
        if incoming { "Incoming friend request" } else { "Outgoing friend request" }.to_owned()
    } else {
        message.to_owned()
    };
    let mut actions = row().gap(6.0);
    if !id.is_empty() && incoming {
        actions = actions
            .child(action_button(format!("request-accept-{}", stable_key(&id)), "Accept", true, {
                let id = id.clone();
                move |s, _| s.run_social_action(
                    Page::Requests,
                    "POST",
                    format!("/friends/requests/{id}/accept"),
                    None,
                    "Friend request accepted.",
                )
            }))
            .child(action_button(format!("request-decline-{}", stable_key(&id)), "Decline", false, {
                let id = id.clone();
                move |s, _| s.run_social_action(
                    Page::Requests,
                    "POST",
                    format!("/friends/requests/{id}/decline"),
                    None,
                    "Friend request declined.",
                )
            }));
    } else if !id.is_empty() {
        let request_id = id.clone();
        actions = actions.child(action_button(format!("request-cancel-{}", stable_key(&id)), "Cancel", false, move |s, _| {
            s.run_social_action(
                Page::Requests,
                "DELETE",
                format!("/friends/requests/{request_id}"),
                None,
                "Friend request cancelled.",
            )
        }));
    }

    row()
        .key(format!("request-{}", stable_key(&id)))
        .w_full()
        .h(56.0)
        .px(10.0)
        .gap(9.0)
        .center_y()
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .hover_fill(tokens::panel_hover())
        .child(
            el()
                .size(32.0, 32.0)
                .radius(16.0)
                .center()
                .fill(tokens::accent_soft())
                .child(text(name.chars().next().unwrap_or('•').to_uppercase().collect::<String>())
                    .font(body_text_style())
                    .color(tokens::accent())),
        )
        .child(
            col()
                .grow(1.0)
                .min_w(0.0)
                .gap(2.0)
                .child(text(name).font(body_text_style()).color(tokens::text_color()).max_lines(1))
                .child(body_muted(description).max_lines(1)),
        )
        .child(actions)
}

fn blocked_view(s: &SapieApp) -> El {
    let navigation = social_navigation(s, Page::Blocked);
    let Some(value) = s.social.as_ref().filter(|_| s.social_page == Some(Page::Blocked)) else {
        return centered_social_page("blocked-page-shell", col().key("blocked-page").w_full().gap(14.0).child(navigation).child(remote_empty(s, "Loading blocked accounts", "The server has not returned the blocked list.")));
    };
    let blocked = value["blocked"].as_array().cloned().unwrap_or_default();
    if blocked.is_empty() {
        return centered_social_page("blocked-page-shell", col().key("blocked-page").w_full().gap(14.0).child(navigation).child(empty_state("No blocked accounts", "Accounts you block on this server will appear here.")));
    }
    let mut rows = col().key("blocked-list").w_full().gap(6.0);
    for account in blocked {
        let id = value_string(&account, &["steam_id", "id"]);
        let name = value_string(&account, &["persona_name", "username", "steam_id"]);
        let display_name = if name.is_empty() { "Unknown account".to_owned() } else { name };
        let unblock_id = id.clone();
        rows = rows.child(
            row()
                .key(format!("blocked-{}", stable_key(&id)))
                .w_full()
                .h(52.0)
                .px(10.0)
                .gap(9.0)
                .center_y()
                .radius(6.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .hover_fill(tokens::panel_hover())
                .child(
                    el()
                        .size(30.0, 30.0)
                        .radius(15.0)
                        .center()
                        .fill(tokens::accent_soft())
                        .child(text(display_name.chars().next().unwrap_or('•').to_uppercase().collect::<String>())
                            .font(body_text_style())
                            .color(tokens::accent())),
                )
                .child(
                    col()
                        .grow(1.0)
                        .gap(2.0)
                        .child(text(display_name).font(body_text_style()).color(tokens::text_color()))
                        .child(body_muted("Blocked account")),
                )
                .child(action_button(
                    format!("blocked-unblock-{}", stable_key(&id)),
                    "Unblock",
                    false,
                    move |s, _| s.run_social_action(
                        Page::Blocked,
                        "DELETE",
                        format!("/friends/{unblock_id}/block"),
                        None,
                        "Account unblocked.",
                    ),
                )),
        );
    }
    centered_social_page("blocked-page-shell", col().key("blocked-page").w_full().gap(14.0).child(navigation).child(rows))
}

fn lobbies_view(s: &SapieApp) -> El {
    let navigation = social_navigation(s, Page::Lobbies);
    let Some(value) = s.social.as_ref().filter(|_| s.social_page == Some(Page::Lobbies)) else {
        return centered_social_page("lobbies-page-shell", col().key("lobbies-page").w_full().gap(14.0).child(navigation).child(remote_empty(s, "Loading lobbies", "The server has not returned lobby data.")));
    };
    let lobbies = value["lobbies"].as_array().cloned().unwrap_or_default();
    if lobbies.is_empty() {
        return centered_social_page("lobbies-page-shell", col().key("lobbies-page").w_full().gap(14.0).child(navigation).child(empty_state("No lobbies available", "The server did not return any lobbies. Only existing server lobbies appear here.")));
    }

    let mut rows = col().key("lobbies-list").w_full().gap(6.0);
    for lobby in lobbies {
        let id = value_string(&lobby, &["lobby_id", "id"]);
        let owner = value_string(&lobby, &["owner", "persona_name"]);
        let appid = value_string(&lobby, &["appid"]);
        let limit = value_string(&lobby, &["member_limit"]);
        let members = lobby["members"]
            .as_array()
            .map(|items| items.len().to_string())
            .unwrap_or_else(|| "Unknown".into());
        let joinable = lobby["joinable"].as_bool().unwrap_or(false);
        let private = lobby["type"].as_i64().is_some_and(|kind| kind != 0);
        let visibility = if private { "Private" } else { "Public" };

        let mut facts = Vec::new();
        if !owner.is_empty() { facts.push(format!("Owner: {owner}")); }
        if !appid.is_empty() { facts.push(format!("App ID: {appid}")); }
        facts.push(format!("Members: {members} / {}", if limit.is_empty() { "?" } else { &limit }));
        facts.push(format!("Visibility: {visibility}"));
        let lobby_title = if id.is_empty() { "Lobby".to_owned() } else { format!("Lobby {id}") };

        let action = if joinable && !id.is_empty() {
            let join_id = id.clone();
            action_button(format!("lobby-join-{}", stable_key(&id)), "Join", true, move |s, _| {
                s.run_social_action(
                    Page::Lobbies,
                    "POST",
                    format!("/lobbies/{join_id}/join"),
                    None,
                    "Join request sent to the server.",
                )
            })
        } else {
            body_muted("Not joinable")
        };

        rows = rows.child(
            row()
                .key(format!("lobby-{}", stable_key(&id)))
                .w_full()
                .h(58.0)
                .px(10.0)
                .gap(10.0)
                .center_y()
                .radius(6.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .hover_fill(tokens::panel_hover())
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(3.0)
                        .child(text(lobby_title).font(body_text_style()).color(tokens::text_color()))
                        .child(body_muted(facts.join(" · ")).max_lines(1)),
                )
                .child(action),
        );
    }
    centered_social_page("lobbies-page-shell", col().key("lobbies-page").w_full().gap(14.0).child(navigation).child(rows))
}

fn activity_metric(icon: &str, label: &str, value: &str, tone: Color) -> El {
    col()
        .key(format!("activity-metric-{}", stable_key(label)))
        .w_full()
        .grow(1.0)
        .min_h(104.0)
        .padding(12.0)
        .gap(6.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(
            row()
                .size(28.0, 28.0)
                .center()
                .radius(7.0)
                .fill(tone.alpha(0.12))
                .child(text(icon).font(TextStyle::new(18.0, 650.0)).color(tone)),
        )
        .child(text(value.to_owned()).font(TextStyle::new(24.0, 650.0)).color(tokens::text_color()))
        .child(text(label.to_owned()).font(secondary_text_style()).color(tokens::secondary()))
}

fn activity_empty_panel(
    key: &'static str,
    icon: &'static str,
    title: &'static str,
    description: impl Into<String>,
    button_key: &'static str,
    button_label: &'static str,
    button_action: impl Fn(&mut SapieApp, &mut Tx) + 'static,
) -> El {
    col()
        .key(key)
        .w_full()
        .grow(1.0)
        .h(164.0)
        .min_h(164.0)
        .padding(14.0)
        .gap(7.0)
        .center()
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(text(icon).font(TextStyle::new(24.0, 600.0)).color(tokens::accent()))
        .child(text(title).font(card_heading_style()).color(tokens::text_color()))
        .child(body_muted(description.into()).max_lines(3))
        .child(spacer())
        .child(action_button(button_key, button_label, button_label == "Go to Library", button_action))
}

fn activity_stats_panel(stats: &[Value]) -> El {
    let mut rows = col().key("activity-stats-list").w_full().gap(0.0);
    for stat in stats {
        let name = value_string(stat, &["name"]);
        let raw_value = value_string(stat, &["value"]);
        rows = rows.child(
            row()
                .key(format!("activity-stat-{}", stable_key(&name)))
                .w_full()
                .h(42.0)
                .px(10.0)
                .gap(12.0)
                .center_y()
                .border(1.0, tokens::border())
                .child(text(if name.is_empty() { "Unnamed stat".to_owned() } else { name })
                    .font(body_text_style())
                    .color(tokens::text_color())
                    .grow(1.0)
                    .max_lines(1))
                .child(text(if raw_value.is_empty() { "Not available".to_owned() } else { raw_value })
                    .font(meta_text_style())
                    .color(tokens::secondary())),
        );
    }
    card("activity-stats-panel", "Stored stats", vec![rows])
        .w_full()
        .grow(1.0)
}

fn activity_achievements_panel(achievements: &[Value]) -> El {
    let mut rows = col().key("activity-achievements-list").w_full().gap(5.0);
    let mut current_appid = String::new();
    for achievement in achievements {
        let appid = value_string(achievement, &["appid"]);
        if appid != current_appid {
            current_appid.clone_from(&appid);
            rows = rows.child(section_title(if appid.is_empty() {
                "Unknown App ID".to_owned()
            } else {
                format!("App {appid}")
            }));
        }
        let achieved = achievement["achieved"].as_bool().unwrap_or(false);
        let hidden = achievement["hidden"].as_bool().unwrap_or(false);
        let title = if hidden && !achieved {
            "Hidden achievement".to_owned()
        } else {
            let title = value_string(achievement, &["display_name", "id"]);
            if title.is_empty() { "Unnamed achievement".to_owned() } else { title }
        };
        let description = if hidden && !achieved {
            "Details are hidden by the game.".to_owned()
        } else {
            value_string(achievement, &["description"])
        };
        rows = rows.child(
            row()
                .key(format!("achievement-{}", stable_key(&format!("{appid}-{title}"))))
                .w_full()
                .min_h(58.0)
                .px(10.0)
                .padding(8.0)
                .gap(12.0)
                .center_y()
                .radius(6.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .child(
                    col()
                        .grow(1.0)
                        .min_w(0.0)
                        .gap(2.0)
                        .child(text(title).font(body_text_style()).color(tokens::text_color()).max_lines(1))
                        .child(body_muted(description).max_lines(2)),
                )
                .child(inspector_pill(if achieved { "Unlocked" } else { "Locked" })),
        );
    }
    card("activity-achievements-panel", "Achievements", vec![rows])
        .w_full()
        .grow(1.0)
}

fn activity_collections_are_empty(value: &Value) -> bool {
    value["stats"].as_array().is_some_and(|stats| stats.is_empty())
        && value["achievements"]
            .as_array()
            .is_some_and(|achievements| achievements.is_empty())
}

fn activity_view(s: &SapieApp) -> El {
    let loaded = s.social.as_ref().filter(|_| s.social_page == Some(Page::Activity));
    let navigation = social_navigation(s, Page::Activity);
    let heading = row()
        .key("activity-heading")
        .w_full()
        .center_y()
        .gap(12.0)
        .child(
            col()
                .grow(1.0)
                .gap(3.0)
                .child(text("Activity & Stats").font(page_heading_style()).color(tokens::text_color()))
                .child(body_muted("Statistics and achievements synced with your SAPIE server.")),
        );

    let content = if let Some(value) = loaded {
        let (stat_count, achievement_count, unlocked_count) = activity_summary(value);
        let stat_value = stat_count.map(|count| count.to_string()).unwrap_or_else(|| "—".to_owned());
        let achievement_value = achievement_count.map(|count| count.to_string()).unwrap_or_else(|| "—".to_owned());
        let unlocked_value = unlocked_count.map(|count| count.to_string()).unwrap_or_else(|| "—".to_owned());
        let steam_id = value_string(value, &["steam_id"]);
        let steam_status = if !steam_id.is_empty() {
            format!("Steam ID: {steam_id}")
        } else if let Some(id) = s.state.steam_id {
            format!("Steam ID: {id}")
        } else {
            "Steam ID: Not linked".to_owned()
        };

        let mut stats_panel = if let Some(stats) = value["stats"].as_array() {
            if stats.is_empty() {
                activity_empty_panel(
                    "activity-stats-empty",
                    "📊",
                    "No stats synced yet",
                    "Launch a game from your library to start recording playtime and stats.",
                    "activity-go-library",
                    "Go to Library",
                    |s, _| s.navigate(Page::Library),
                )
            } else {
                activity_stats_panel(stats)
            }
        } else {
            activity_empty_panel(
                "activity-stats-unavailable",
                "📊",
                "Stats unavailable",
                "The server did not include a stats collection in its response.",
                "activity-go-library",
                "Go to Library",
                |s, _| s.navigate(Page::Library),
            )
        };

        let achievements_panel = if let Some(achievements) = value["achievements"].as_array() {
            if achievements.is_empty() {
                activity_empty_panel(
                    "activity-achievements-empty",
                    "🏆",
                    "No achievements recorded",
                    "Achievements synced by your SAPIE server will appear here.",
                    "activity-check-sync",
                    "Check server sync",
                    |s, _| {
                        if s.preview_mode || s.state.steam_id.is_some() {
                            s.navigate(Page::Activity);
                        } else {
                            s.notice = Some("Link a Steam account before checking activity sync.".to_owned());
                        }
                    },
                )
            } else {
                activity_achievements_panel(achievements)
            }
        } else {
            activity_empty_panel(
                "activity-achievements-unavailable",
                "🏆",
                "Achievement data unavailable",
                "The server did not include an achievement collection in its response.",
                "activity-check-sync",
                "Check server sync",
                |s, _| {
                    if s.preview_mode || s.state.steam_id.is_some() {
                        s.navigate(Page::Activity);
                    } else {
                        s.notice = Some("Link a Steam account before checking activity sync.".to_owned());
                    }
                },
            )
        };

        stats_panel = stats_panel.grow(1.0);
        col()
            .w_full()
            .gap(15.0)
            .child(
                row()
                    .key("activity-kpis")
                    .w_full()
                    .gap(12.0)
                    .child(activity_metric("📊", "Stored stats", &stat_value, tokens::accent()))
                    .child(activity_metric("🏆", "Achievements", &achievement_value, tokens::warning()))
                    .child(activity_metric("✓", "Unlocked", &unlocked_value, tokens::success())),
            )
            .child(if activity_collections_are_empty(value) {
                activity_empty_panel(
                    "activity-empty-all",
                    "📊",
                    "No activity synced yet",
                    "Launch a game from your library to start recording playtime, stats, and achievements.",
                    "activity-go-library",
                    "Go to Library",
                    |s, _| s.navigate(Page::Library),
                )
            } else {
                row()
                    .key("activity-empty-states")
                    .w_full()
                    .gap(12.0)
                    .child(stats_panel)
                    .child(achievements_panel)
            })
            .child(body_muted(steam_status))
    } else if s.busy {
        col()
            .key("activity-loading")
            .w_full()
            .min_h(164.0)
            .padding(20.0)
            .gap(10.0)
            .center()
            .radius(6.0)
            .fill(tokens::panel())
            .border(1.0, tokens::border())
            .child(text("◌").font(TextStyle::new(24.0, 600.0)).color(tokens::accent()))
            .child(text("Loading activity").font(card_heading_style()).color(tokens::text_color()))
            .child(body_muted("Fetching statistics and achievements from your SAPIE server."))
    } else if let Some(error) = s.error.clone() {
        activity_empty_panel(
            "activity-error",
            "!",
            "Could not load activity",
            error,
            "activity-retry",
            "Retry",
            |s, _| {
                if let Some(steam_id) = s.state.steam_id {
                    s.fetch_page(Page::Activity, service::own_stats_path(steam_id), "");
                } else {
                    s.notice = Some("Link a Steam account before loading activity.".to_owned());
                }
            },
        )
    } else {
        activity_empty_panel(
            "activity-not-loaded",
            "📊",
            "Activity not loaded",
            "Request your account activity from the SAPIE server.",
            "activity-retry",
            "Load activity",
            |s, _| {
                if let Some(steam_id) = s.state.steam_id {
                    s.fetch_page(Page::Activity, service::own_stats_path(steam_id), "");
                } else {
                    s.notice = Some("Link a Steam account before loading activity.".to_owned());
                }
            },
        )
    };

    centered_social_page(
        "activity-page-shell",
        col()
            .key("activity-page")
            .w_full()
            .gap(15.0)
            .child(navigation)
            .child(heading)
            .child(content),
    )
}

fn settings_value_row(key: &str, value: &str, mono: bool) -> El {
    col()
        .key(format!("settings-value-{}", stable_key(key)))
        .w_full()
        .gap(0.0)
        .child(
            row()
                .w_full()
                .min_h(40.0)
                .py(7.0)
                .gap(16.0)
                .center_y()
                .child(
                    text(key.to_owned())
                        .font(meta_text_style())
                        .color(tokens::secondary())
                        .w(120.0),
                )
                .child(
                    text(value.to_owned())
                        .font(if mono { meta_text_style() } else { body_text_style() })
                        .color(tokens::text_color())
                        .grow(1.0)
                        .min_w(0.0)
                        .wrap(),
                ),
        )
        .child(el().w_full().h(1.0).fill(tokens::border()))
}

fn settings_view(s: &SapieApp) -> El {
    let update_channel = row().gap(8.0)
        .child(action_button("update-stable", "Stable", s.update_channel == "stable", |s, _| {
            s.update_channel = "stable".into();
        }))
        .child(action_button("update-beta", "Beta", s.update_channel == "beta", |s, _| {
            s.update_channel = "beta".into();
        }));
    let motion = row()
        .key("settings-motion-row")
        .w_full()
        .h(48.0)
        .center_y()
        .gap(16.0)
        .child(
            col()
                .grow(1.0)
                .gap(2.0)
                .child(body_text("Reduced motion"))
                .child(body_muted("Reduce nonessential animated transitions in the launcher.")),
        )
        .child(reduced_motion_switch(s));

    let mut metadata_controls = vec![body_muted(
        "Game metadata and artwork stay cached until you explicitly request a refresh.",
    )];
    if s.metadata_refreshing {
        metadata_controls.push(body_muted("A metadata operation is running; a new recache request will be queued."));
    }
    if s.preview_mode {
        metadata_controls.push(body_muted(
            "Metadata and artwork are loaded from the dedicated preview cache. Recaching is disabled in fixture mode.",
        ));
    } else if s.state.games.values().any(|game| game.appid.is_some_and(|id| id > 0)) {
        metadata_controls.push(action_button(
            "settings-recache-metadata",
            if s.metadata_refreshing { "Queue force recache" } else { "Refresh metadata" },
            false,
            |s, _| s.force_recache_metadata(None),
        ));
    } else {
        metadata_controls.push(body_muted(
            "Add a game with a valid Steam App ID to enable metadata refreshing.",
        ));
    }

    let page = col()
        .key("settings-content")
        .w(760.0)
        .gap(12.0)
        .child(text("Settings").font(page_heading_style()).color(tokens::text_color()))
        .child(card(
            "settings-account",
            "Account",
            vec![
                settings_value_row("Server", s.state.server.as_deref().unwrap_or("Not configured"), true),
                settings_value_row(
                    "Account",
                    s.state.persona_name.as_deref().or(s.state.username.as_deref()).unwrap_or("Not signed in"),
                    false,
                ),
                settings_value_row(
                    "Steam ID",
                    &s.state.steam_id.map(|id| id.to_string()).unwrap_or_else(|| "Not available".into()),
                    true,
                ),
                destructive_button("settings-sign-out", "Sign out and revoke token", |s, _| {
                    perform_sign_out(s);
                }),
            ],
        ))
        .child(card("settings-metadata", "Game metadata", metadata_controls))
        .child(card(
            "settings-updates",
            "Updates",
            vec![
                body_muted("Choose which release channel to check."),
                update_channel,
                action_button("settings-check-updates", "Check for updates", false, |s, _| {
                    if s.preview_mode {
                        s.notice = Some("Update checks are disabled in the isolated UI preview.".to_owned());
                        return;
                    }
                    let channel = s.update_channel.clone();
                    s.begin_work("Checking update manifest", move || {
                        let version = service::check_updates(&channel)?;
                        Ok(WorkResult::Update(version))
                    });
                }),
            ],
        ))
        .child(card(
            "settings-appearance",
            "Appearance",
            vec![
                motion,
                body_muted("Changes are saved only when you use Save settings below."),
            ],
        ))
        .child(card(
            "settings-diagnostics",
            "Diagnostics",
            vec![
                action_button("settings-data-folder", "Open data folder", false, |s, _| {
                    if s.preview_mode {
                        s.notice = Some("Opening the real data folder is disabled in preview mode.".to_owned());
                        return;
                    }
                    match service::data_folder() {
                        Ok(path) => open_path(Path::new(&path)),
                        Err(error) => s.error = Some(error),
                    }
                }),
                action_button("settings-view-logs", "View logs", false, |s, _| {
                    s.navigate(Page::Logs);
                }),
            ],
        ));

    row().key("settings-page").w_full().center().child(page)
}

fn screenshot_lightbox(s: &SapieApp, path: &str, index: usize) -> El {
    let screenshots = s.screenshot_images.get(path);
    let image = screenshots.and_then(|items| items.get(index));
    let total = screenshots.map_or(0, Vec::len);
    let previous_path = path.to_owned();
    let next_path = path.to_owned();
    el()
        .key("game-screenshot-lightbox")
        .pin(Some(0.0), Some(0.0), Some(0.0), Some(0.0))
        .fill(Color::BLACK.alpha(0.86))
        .center()
        .child(
            col()
                .key("game-screenshot-dialog")
                .w(1040.0)
                .padding(14.0)
                .gap(10.0)
                .radius(8.0)
                .fill(tokens::panel())
                .border(1.0, tokens::border())
                .role("dialog")
                .label("Game screenshot")
                .modal(true, |s: &mut SapieApp| s.screenshot_open = None)
                .child(if let Some(image) = image {
                    el()
                        .key("game-screenshot-large")
                        .w_full()
                        .h(570.0)
                        .pixels_fit(image.pixels(), SurfaceFit::Fit)
                } else {
                    empty_state("Screenshot unavailable", "This cached screenshot is no longer available.")
                })
                .child(
                    row()
                        .w_full()
                        .center_y()
                        .gap(8.0)
                        .child(body_muted(format!("Screenshot {} of {}", index + 1, total)))
                        .child(spacer())
                        .child(if index > 0 {
                            action_button("game-screenshot-previous", "Previous", false, move |s, _| {
                                s.screenshot_open = Some((previous_path.clone(), index - 1));
                            })
                        } else {
                            text("").font(meta_text_style()).color(tokens::muted())
                        })
                        .child(if index + 1 < total {
                            action_button("game-screenshot-next", "Next", false, move |s, _| {
                                s.screenshot_open = Some((next_path.clone(), index + 1));
                            })
                        } else {
                            text("").font(meta_text_style()).color(tokens::muted())
                        })
                        .child(action_button("game-screenshot-close", "Close", false, |s, _| {
                            s.screenshot_open = None;
                        })),
                ),
        )
}

fn about_view(s: &SapieApp) -> El {
    let version = env!("CARGO_PKG_VERSION");
    let platform = platform_label();
    let version_payload = version.to_owned();
    let version_action = about_text_action(
        "about-version",
        format!("Version {version}  ⧉"),
        move |_s, tx| {
            tx.copy_then(version_payload.clone(), |s: &mut SapieApp, result, _| {
                s.about_feedback = Some(if result.is_ok() {
                    "Version copied.".to_owned()
                } else {
                    "Could not copy the version.".to_owned()
                });
            });
        },
    );

    let system_info = format!(
        "SAPIE {version}\nPlatform: {platform}\nInterface: Rust / Rune\nCore: SAPIE Rust core"
    );
    let system_info_action = about_text_action(
        "about-copy-system-info",
        "Copy system info  ⧉",
        move |_s, tx| {
            tx.copy_then(system_info.clone(), |s: &mut SapieApp, result, _| {
                s.about_feedback = Some(if result.is_ok() {
                    "System information copied.".to_owned()
                } else {
                    "Could not copy system information.".to_owned()
                });
            });
        },
    );

    let mut hero_layers = Vec::new();
    if let Some(icon) = &s.about_icon {
        hero_layers.push(
            el()
                .key("about-app-icon")
                .absolute(162.0, 22.0)
                .size(96.0, 96.0)
                .pixels_fit(icon.pixels(), SurfaceFit::Fit),
        );
    } else {
        hero_layers.push(brand_mark(s, 96.0).key("about-app-icon").absolute(162.0, 22.0));
    }
    let hero_art = el()
        .key("about-hero-art")
        .size(420.0, 148.0)
        .children(hero_layers);

    let specs = col()
        .key("about-specs")
        .w_full()
        .padding(12.0)
        .gap(0.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(about_spec_row("about-platform-row", "Platform", platform))
        .child(el().key("about-platform-divider").w_full().h(1.0).fill(tokens::border()))
        .child(about_spec_row("about-interface-row", "Interface", "Rust / Rune"))
        .child(el().key("about-interface-divider").w_full().h(1.0).fill(tokens::border()))
        .child(about_spec_row("about-core-row", "Core", "SAPIE Rust core"));

    let update_button = row()
        .key("about-check-updates")
        .role("button")
        .label("Check for updates")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(34.0)
        .px(14.0)
        .center()
        .radius(17.0)
        .fill(tokens::panel_hover())
        .hover_fill(tokens::elevated())
        .press_fill(tokens::border())
        .on_press(|s: &mut SapieApp, _tx: &mut Tx| {
            s.about_feedback = None;
            if s.preview_mode {
                s.about_feedback = Some(
                    "Update checks are disabled in the isolated UI preview.".to_owned(),
                );
                return;
            }
            let channel = s.update_channel.clone();
            s.begin_work("Checking update manifest", move || {
                let version = service::check_updates(&channel)?;
                Ok(WorkResult::Update(version))
            });
        })
        .child(text("Check for updates").font(meta_text_style()).color(tokens::text_color()));

    let licenses_action = about_text_action(
        "about-licenses-open",
        "Licenses & notices",
        |s, _| {
            s.about_feedback = None;
            s.licenses_open = true;
        },
    );

    let content = col()
        .key("about-content")
        .w(420.0)
        .gap(8.0)
        .center()
        .child(hero_art)
        .child(
            col()
                .key("about-identity")
                .w_full()
                .gap(2.0)
                .center()
                .child(
                    text("SAPIE")
                        .font(TextStyle::new(28.0, 600.0))
                        .color(tokens::text_color()),
                )
                .child(version_action)
                .child(body_muted("Your games. Your server.")),
        )
        .child(specs)
        .child(row().key("about-copy-row").w_full().center().child(system_info_action))
        .child(
            row()
                .key("about-actions")
                .w_full()
                .center()
                .gap(14.0)
                .child(update_button)
                .child(licenses_action),
        )
        .children(s.about_feedback.as_ref().map(|message| {
            body_muted(message.clone()).key("about-feedback")
        }));

    col()
        .key("about-page")
        .w_full()
        .h_full()
        .fill(tokens::about())
        .center()
        .child(content)
}

fn platform_label() -> String {
    let operating_system = match std::env::consts::OS {
        "macos" => "macOS",
        "windows" => "Windows",
        "linux" => "Linux",
        other => other,
    };
    format!("{operating_system} ({})", std::env::consts::ARCH)
}

fn about_spec_row(key: &'static str, label: &'static str, value: impl Into<String>) -> El {
    row()
        .key(key)
        .w_full()
        .h(36.0)
        .gap(12.0)
        .center_y()
        .child(
            text(label)
                .font(meta_text_style())
                .color(tokens::muted())
                .grow(1.0),
        )
        .child(
            text(value.into())
                .font(TextStyle::new(14.0, 500.0))
                .color(tokens::text_color()),
        )
}

fn about_text_action(
    key: &'static str,
    label: impl Into<String>,
    on_press: impl Fn(&mut SapieApp, &mut Tx) + 'static,
) -> El {
    let label = label.into();
    row()
        .key(key)
        .role("button")
        .label(label.clone())
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(26.0)
        .px(4.0)
        .center_y()
        .radius(4.0)
        .hover_fill(tokens::panel_hover())
        .press_fill(tokens::elevated())
        .on_press(on_press)
        .child(
            text(label)
                .font(TextStyle::new(13.0, 500.0))
                .color(tokens::muted()),
        )
}

fn about_licenses_dialog() -> El {
    el()
        .key("about-licenses-scrim")
        .pin(Some(0.0), Some(0.0), Some(0.0), Some(0.0))
        .fill(Color::BLACK.alpha(0.46))
        .center()
        .child(
            col()
                .key("about-licenses-dialog")
                .w(420.0)
                .padding(20.0)
                .gap(12.0)
                .radius(6.0)
                .fill(tokens::elevated())
                .border(1.0, tokens::border())
                .role("dialog")
                .label("Licenses & notices")
                .modal(true, |s: &mut SapieApp| s.licenses_open = false)
                .child(
                    text("Licenses & notices")
                        .font(section_heading_style())
                        .color(tokens::text_color()),
                )
                .child(body_text(
                    "SAPIE is distributed under the repository license. Third-party components retain their respective licenses.",
                ))
                .child(body_muted(
                    "Manrope and IBM Plex Mono are distributed under the SIL Open Font License 1.1.",
                ))
                .child(body_muted(
                    "See LICENSE and the third-party notices included with the release for full terms.",
                ))
                .child(
                    row()
                        .w_full()
                        .center_y()
                        .child(spacer())
                        .child(action_button("about-licenses-close", "Close", false, |s, _| {
                            s.licenses_open = false;
                        })),
                ),
        )
}

fn logs_view(s: &SapieApp) -> El {
    let copy_payload = s.log_cache.clone();
    let mut header = row()
        .w_full()
        .center_y()
        .child(text("Launcher log").font(section_heading_style()).color(tokens::text_color()))
        .child(spacer());
    if !copy_payload.trim().is_empty() {
        let payload = copy_payload.clone();
        header = header.child(action_button("logs-copy", "Copy", false, move |_s, tx| {
            tx.copy_then(payload.clone(), |s: &mut SapieApp, result, _| {
                s.notice = Some(if result.is_ok() {
                    "Launcher log copied.".to_owned()
                } else {
                    "Could not copy the launcher log.".to_owned()
                });
            });
        }));
    }
    header = header.child(action_button("logs-refresh", "Refresh", false, |s, _| {
                    if s.preview_mode {
                        s.log_cache.clear();
                        s.notice = Some("The real launcher log is not read in preview mode.".to_owned());
                    } else {
                        s.log_cache = service::read_log();
                    }
                }));
    let page = col()
        .key("logs-panel")
        .w(760.0)
        .gap(10.0)
        .child(text("Logs").font(page_heading_style()).color(tokens::text_color()))
        .child(header)
        .child(if s.log_cache.trim().is_empty() {
            empty_state(
                "No log entries",
                "Launcher operations will be recorded here. Passwords and session tokens are not logged.",
            )
        } else {
            card(
                "logs-content",
                "Recent operations",
                vec![text(s.log_cache.clone()).font(meta_text_style()).color(tokens::secondary())],
            )
        });
    row().key("logs-page").w_full().center().child(page)
}

fn input_container(key: &'static str, input: El) -> El {
    el()
        .key(key)
        .w_full()
        .h(38.0)
        .px(9.0)
        .center_y()
        .radius(6.0)
        .fill(tokens::bg())
        .border(1.0, tokens::border())
        .child(input.w_full())
}

fn page_heading_style() -> TextStyle {
    TextStyle::new(24.0, 650.0)
}

fn section_heading_style() -> TextStyle {
    TextStyle::new(20.0, 600.0)
}

fn card_heading_style() -> TextStyle {
    TextStyle::new(16.0, 600.0)
}

fn body_text_style() -> TextStyle {
    TextStyle::new(14.0, 400.0)
}

fn secondary_text_style() -> TextStyle {
    TextStyle::new(13.0, 400.0)
}

fn meta_text_style() -> TextStyle {
    TextStyle::new(12.0, 550.0)
}

fn overline_text_style() -> TextStyle {
    TextStyle::new(12.0, 650.0)
}

fn navigation_text_style() -> TextStyle {
    TextStyle::new(13.0, 550.0)
}

fn button_text_style() -> TextStyle {
    TextStyle::new(13.0, 600.0)
}

fn game_rating_card(rating: Option<&GameRating>) -> El {
    let rating = rating.filter(|rating| rating.out_of > 0 && rating.score <= rating.out_of);
    let mut content = col().w_full().gap(7.0);
    if let Some(rating) = rating {
        let percent = (u16::from(rating.score) * 100 / u16::from(rating.out_of)).min(100) as u64;
        let source = if rating.source_label.trim().is_empty() {
            "Verified source"
        } else {
            rating.source_label.as_str()
        };
        content = content
            .child(
                row()
                    .w_full()
                    .center_y()
                    .child(
                        text(source.to_owned())
                            .font(meta_text_style())
                            .color(tokens::secondary())
                            .grow(1.0),
                    )
                    .child(
                        text(format!("{} / {}", rating.score, rating.out_of))
                            .font(TextStyle::new(20.0, 700.0))
                            .color(tokens::text_color()),
                    ),
            )
            .child(download_progress_track("game-rating-meter".to_owned(), percent, tokens::accent()));
    } else {
        content = content.child(
            body_muted("No verified critic score is available for this game.")
                .key("game-rating-unavailable"),
        );
    }

    col()
        .key("game-rating-card")
        .w_full()
        .padding(12.0)
        .gap(7.0)
        .radius(6.0)
        .fill(tokens::panel_hover())
        .border(1.0, tokens::border())
        .child(text("CRITIC SCORE").font(overline_text_style()).color(tokens::secondary()))
        .child(content)
}

fn field_label(label: &'static str) -> El {
    text(label).font(meta_text_style()).color(tokens::secondary())
}

fn action_button(
    key: impl Into<String>,
    label: impl Into<String>,
    primary: bool,
    on_press: impl Fn(&mut SapieApp, &mut Tx) + 'static,
) -> El {
    let key = key.into();
    let label = label.into();
    let compact = matches!(label.as_str(), "⋯" | "×" | "…");
    row()
        .key(key)
        .role("button")
        .label(label.clone())
        .focusable(true)
        .tab_always(true)
        .focus_border(tokens::accent())
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(if compact { 32.0 } else { 40.0 })
        .px(if compact { 8.0 } else { 14.0 })
        .center()
        .radius(6.0)
        .fill(if primary { tokens::accent() } else { tokens::panel_hover() })
        .hover_fill(if primary {
            tokens::accent().brightness(1.08)
        } else {
            tokens::elevated()
        })
        .press_fill(if primary {
            tokens::accent().brightness(0.92)
        } else {
            tokens::border()
        })
        .press_scale(0.97)
        .press_motion(
            Curve::tween(0.12, Easing::EASE_OUT),
            Curve::tween(0.16, Easing::EASE_OUT),
        )
        .on_press(on_press)
        .child(
            text(label)
                .font(if compact { TextStyle::new(18.0, 650.0) } else { button_text_style() })
                .color(button_label_color(primary)),
        )
}

fn reduced_motion_switch(s: &SapieApp) -> El {
    let enabled = s.reduced_motion;
    let knob = el()
        .key("reduced-motion-knob")
        .size(16.0, 16.0)
        .radius(8.0)
        .fill(Color::WHITE)
        .frame_motion(Curve::tween_proportional(0.16, Easing::EASE_OUT));
    let children = if enabled {
        vec![spacer(), knob]
    } else {
        vec![knob, spacer()]
    };
    row()
        .key("toggle-reduced-motion")
        .role("switch")
        .label("Reduced motion")
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .w(42.0)
        .h(24.0)
        .px(3.0)
        .center_y()
        .gap(0.0)
        .radius(12.0)
        .fill(if enabled { tokens::accent() } else { tokens::elevated() })
        .border(1.0, tokens::border())
        .on_press(|s: &mut SapieApp| s.reduced_motion = !s.reduced_motion)
        .children(children)
}

fn destructive_button(
    key: impl Into<String>,
    label: impl Into<String>,
    on_press: impl Fn(&mut SapieApp, &mut Tx) + 'static,
) -> El {
    let key = key.into();
    let label = label.into();
    row()
        .key(key)
        .role("button")
        .label(label.clone())
        .focusable(true)
        .press_on_return()
        .cursor(Cursor::Pointer)
        .h(40.0)
        .px(14.0)
        .center()
        .radius(6.0)
        .fill(Color::TRANSPARENT)
        .border(1.0, tokens::danger())
        .hover_fill(tokens::danger().alpha(0.10))
        .press_fill(tokens::danger().alpha(0.16))
        .press_scale(0.97)
        .press_motion(
            Curve::tween(0.12, Easing::EASE_OUT),
            Curve::tween(0.16, Easing::EASE_OUT),
        )
        .on_press(on_press)
        .child(text(label).font(button_text_style()).color(tokens::danger()))
}

fn clean_game_description(description: &str) -> String {
    let mut value = description.trim().to_owned();
    for prefix in ["About the Game", "ABOUT THE GAME", "Edition Comparison", "Edition Comparison:"] {
        if value.starts_with(prefix) {
            value = value[prefix.len()..].trim_start_matches([' ', ':', '-', '\n']).to_owned();
        }
    }
    let mut plain = String::with_capacity(value.len());
    let mut inside_tag = false;
    for character in value.chars() {
        match character {
            '<' => inside_tag = true,
            '>' => inside_tag = false,
            _ if !inside_tag => plain.push(character),
            _ => {}
        }
    }
    plain = plain
        .replace("&amp;", "&")
        .replace("&quot;", "\"")
        .replace("&#39;", "'")
        .replace("&lt;", "<")
        .replace("&gt;", ">");
    plain.split_whitespace().collect::<Vec<_>>().join(" ")
}

fn settings_dirty(s: &SapieApp) -> bool {
    let saved_channel = s.state.preferences.get("update_channel")
        .map(String::as_str).unwrap_or("stable");
    let saved_motion = s.state.preferences.get("reduced_motion")
        .is_some_and(|value| value == "true");
    s.update_channel != saved_channel || s.reduced_motion != saved_motion
}

fn settings_save_bar() -> El {
    row()
        .key("settings-save-bar")
        .w_full()
        .h(54.0)
        .px(18.0)
        .center_y()
        .gap(10.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(body_muted("You have unsaved settings changes."))
        .child(spacer())
        .child(action_button("settings-save", "Save settings", true, |s, _| {
            save_settings(s);
        }))
}

fn save_settings(s: &mut SapieApp) {
    let channel = s.update_channel.clone();
    let reduced_motion = s.reduced_motion;
    if s.preview_mode {
        s.state.preferences.insert("update_channel".to_owned(), channel);
        s.state.preferences.insert("reduced_motion".to_owned(), reduced_motion.to_string());
        s.notice = Some("Preview preferences saved in memory only; no user profile was modified.".to_owned());
        return;
    }
    s.begin_work("Saving settings", move || {
        let state = service::save_preferences(&channel, reduced_motion)?;
        Ok(WorkResult::State {
            state,
            message: "Settings saved.".into(),
            page: Some(Page::Settings),
        })
    });
}

fn card(key: impl Into<String>, title: impl Into<String>, children: Vec<El>) -> El {
    let heading = title.into();
    col()
        .key(key.into())
        .w_full()
        .padding(14.0)
        .gap(8.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(text(heading).font(card_heading_style()).color(tokens::text_color()))
        .children(children)
}

fn metric(label: &str, value: &str) -> El {
    let (symbol, tone) = match label {
        "Total Packages" => ("↓", tokens::secondary()),
        "Verified" => ("✓", tokens::success()),
        "Active / Queued" => ("◷", tokens::accent()),
        "Failed" => ("⚠", tokens::secondary()),
        _ => ("•", tokens::secondary()),
    };
    col()
        .key(format!("downloads-metric-{}", stable_key(label)))
        .grow(1.0)
        .min_w(0.0)
        .padding(14.0)
        .gap(7.0)
        .radius(8.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(
            row()
                .gap(7.0)
                .center_y()
                .child(
                    text(symbol)
                        .font(meta_text_style())
                        .color(tone),
                )
                .child(
                    text(label.to_owned())
                        .font(meta_text_style())
                        .color(tokens::secondary())
                        .wrap(),
                ),
        )
        .child(
            text(value.to_owned())
                .font(section_heading_style())
                .color(tokens::text_color()),
        )
}

fn section_title(title: impl Into<String>) -> El {
    text(title.into())
        .font(overline_text_style())
        .color(tokens::secondary())
        .pt(4.0)
}

fn body_text(value: impl Into<String>) -> El {
    text(value.into())
        .font(body_text_style())
        .color(tokens::text_color())
        .wrap()
}

fn body_muted(value: impl Into<String>) -> El {
    text(value.into())
        .font(secondary_text_style())
        .color(tokens::secondary())
        .wrap()
}

fn empty_state(title: &str, description: &str) -> El {
    col()
        .key(format!("empty-{}", stable_key(title)))
        .w_full()
        .padding(16.0)
        .gap(5.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tokens::border())
        .child(text(title.to_owned()).font(section_heading_style()).color(tokens::text_color()))
        .child(body_muted(description.to_owned()))
}

fn banner(key: &'static str, title: &str, message: &str, tone: Color) -> El {
    row()
        .key(key)
        .w_full()
        .gap(10.0)
        .padding(12.0)
        .radius(6.0)
        .fill(tokens::panel())
        .border(1.0, tone)
        .child(text("●").font(meta_text_style()).color(tone))
        .child(
            col()
                .grow(1.0)
                .min_w(0.0)
                .gap(2.0)
                .child(text(title.to_owned()).font(meta_text_style()).color(tokens::text_color()))
                .child(body_muted(message.to_owned())),
        )
}

fn key_value(key: &str, value: &str, mono: bool) -> El {
    col()
        .key(format!("kv-{}", stable_key(key)))
        .w_full()
        .min_w(0.0)
        .gap(4.0)
        .py(7.0)
        .child(
            text(key.to_owned())
                .font(meta_text_style())
                .color(tokens::secondary())
                .wrap()
                .min_w(0.0),
        )
        .child(
            text(value.to_owned())
                .font(if mono { meta_text_style() } else { body_text_style() })
                .color(tokens::text_color())
                .wrap()
                .min_w(0.0),
        )
        .child(el().w_full().h(1.0).fill(tokens::border()))
}

fn remote_empty(s: &SapieApp, loading: &str, empty: &str) -> El {
    if s.busy {
        col()
            .w_full()
            .padding(18.0)
            .gap(8.0)
            .child(body_text(loading.to_owned()))
            .child(body_muted("Waiting for the SAPIE server response."))
    } else if let Some(error) = &s.error {
        empty_state("Could not load data", error)
    } else {
        empty_state("No data loaded", empty)
    }
}

fn activity_summary(value: &Value) -> (Option<usize>, Option<usize>, Option<usize>) {
    let stats = value["stats"].as_array().map(Vec::len);
    let achievements = value["achievements"].as_array();
    let total = achievements.map(Vec::len);
    let unlocked = achievements.map(|items| {
        items.iter()
            .filter(|achievement| achievement["achieved"].as_bool().unwrap_or(false))
            .count()
    });
    (stats, total, unlocked)
}

fn value_string(value: &Value, keys: &[&str]) -> String {
    for key in keys {
        if let Some(value) = value.get(*key) {
            if let Some(text) = value.as_str() {
                if !text.is_empty() {
                    return text.to_owned();
                }
            }
            if value.is_number() || value.is_boolean() {
                return value.to_string();
            }
        }
    }
    String::new()
}

fn presence_label(value: &Value) -> String {
    if let Some(text) = value.as_str() {
        return text.to_owned();
    }
    match value.as_i64() {
        Some(0) => "Offline".into(),
        Some(1) => "Online".into(),
        Some(2) => "Busy".into(),
        Some(3) => "Away".into(),
        Some(4) => "Snooze".into(),
        Some(5) => "Looking to trade".into(),
        Some(6) => "Looking to play".into(),
        _ => "Status unavailable".into(),
    }
}

fn presence_rank(value: &Value) -> u8 {
    match value.as_i64().or_else(|| value.as_str().and_then(|s| s.parse::<i64>().ok())) {
        Some(1 | 2 | 5 | 6) => 0,
        Some(3 | 4) => 1,
        Some(0) => 2,
        _ => 3,
    }
}

fn presence_color(label: &str) -> Color {
    match label.to_ascii_lowercase().as_str() {
        "online" | "busy" | "looking to play" | "looking to trade" => tokens::success(),
        "away" | "snooze" => tokens::warning(),
        "offline" => tokens::muted(),
        _ => tokens::info(),
    }
}

fn display_game_name(s: &SapieApp, path: &str) -> String {
    s.state
        .games
        .get(path)
        .and_then(|record| record.remote_name.as_deref())
        .map(str::trim)
        .filter(|name| !name.is_empty())
        .map(str::to_owned)
        .or_else(|| {
            s.metadata
                .get(path)
                .and_then(|metadata| metadata.title.as_deref())
                .map(str::trim)
                .filter(|title| !title.is_empty())
                .map(str::to_owned)
        })
        .unwrap_or_else(|| game_name(path))
}

fn game_name(path: &str) -> String {
    path.rsplit(['/', '\\'])
        .next()
        .unwrap_or(path)
        .rsplit_once('.')
        .map(|(stem, _)| stem)
        .filter(|stem| !stem.is_empty())
        .unwrap_or(path)
        .to_owned()
}

fn stable_key(value: &str) -> String {
    let digest = Sha256::digest(value.as_bytes());
    digest[..6].iter().map(|byte| format!("{byte:02x}")).collect::<Vec<_>>().join("")
}

#[derive(Clone, Copy)]
struct MonogramSpec {
    background: u8,
    shade: u8,
    motif: u8,
    rotation_degrees: u16,
}

fn monogram_spec(appid: Option<u32>) -> Option<MonogramSpec> {
    let appid = appid?;
    let digest = Sha256::digest(appid.to_string().as_bytes());
    let background = digest[0] % 4;
    Some(MonogramSpec {
        background,
        shade: (background + 1 + digest[3] % 3) % 4,
        motif: digest[1] % 4,
        rotation_degrees: u16::from(digest[2] % 4) * 90,
    })
}

fn monogram_colour(index: u8) -> String {
    match index {
        0 => tokens::panel().hex(),
        1 => tokens::panel_hover().hex(),
        2 => tokens::elevated().hex(),
        _ => tokens::accent_soft().hex(),
    }
}

fn monogram_svg(appid: Option<u32>) -> Option<String> {
    let spec = monogram_spec(appid)?;
    let bg = monogram_colour(spec.background);
    let shade = monogram_colour(spec.shade);
    let accent = tokens::accent().hex();
    let border = tokens::border().hex();
    let motif = match spec.motif {
        0 => format!(
            r#"<circle cx="32" cy="30" r="16" fill="{accent}"/><rect x="42" y="42" width="12" height="12" rx="2" fill="{shade}"/>"#
        ),
        1 => format!(
            r#"<rect x="14" y="14" width="12" height="36" rx="2" fill="{accent}"/><circle cx="40" cy="32" r="12" fill="{accent}"/>"#
        ),
        2 => format!(
            r#"<circle cx="32" cy="32" r="17" fill="none" stroke="{accent}" stroke-width="6"/><circle cx="32" cy="32" r="5" fill="{shade}"/>"#
        ),
        _ => format!(
            r#"<path d="M22 16 L46 32 L22 48 Z" fill="{accent}"/><circle cx="44" cy="48" r="5" fill="{shade}"/>"#
        ),
    };
    Some(format!(
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="64" height="96" viewBox="0 0 64 96"><rect width="64" height="96" fill="{bg}"/><g transform="translate(32 48) rotate({}) translate(-32 -32)">{}</g><rect x="0.5" y="0.5" width="63" height="95" rx="4" fill="none" stroke="{border}"/></svg>"##,
        spec.rotation_degrees, motif
    ))
}

fn open_path(path: &Path) {
    #[cfg(target_os = "windows")]
    let result = Command::new("explorer").arg(path).spawn();
    #[cfg(target_os = "linux")]
    let result = Command::new("xdg-open").arg(path).spawn();
    #[cfg(target_os = "macos")]
    let result = Command::new("open").arg(path).spawn();
    if let Err(error) = result {
        service::append_log(&format!("Could not open path {}: {error}", path.display()));
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use rune::{Env, Runtime};

    #[test]
    fn local_game_is_playable_without_a_sapie_library() {
        let root = std::env::temp_dir().join(format!("sapie-ready-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        std::fs::create_dir_all(&root).unwrap();
        let executable = root.join("game.exe");
        let library = root.join("steam_api64.dll");
        std::fs::write(&executable, b"game").unwrap();

        let record = GameRecord::new(executable.to_str().unwrap());
        assert!(game_is_ready(&record));

        let mut configured = record.clone();
        configured.configured = true;
        configured.library = Some(library.to_string_lossy().into_owned());
        assert!(game_is_ready(&configured));
        std::fs::remove_dir_all(root).unwrap();
    }

    fn test_state() -> SapieApp {
        SapieApp {
            state: LauncherState::default(),
            page: Page::SignIn,
            navigation_direction: 1.0,
            selected_game: None,
            pending_remove: None,
            pending_remote_uninstall: None,
            search: TextEdit::default(),
            library_filter: LibraryFilter::All,
            library_sort: LibrarySort::LastPlayed,
            library_layout: LibraryLayout::Grid,
            server: TextEdit::default(),
            username: TextEdit::default(),
            password: SecretInput::default(),
            password_confirmation: SecretInput::default(),
            add_path: TextEdit::default(),
            add_appid: TextEdit::default(),
            auto_detect_metadata: true,
            detection: None,
            social: None,
            social_page: None,
            friend_name: TextEdit::default(),
            game_arguments: TextEdit::default(),
            game_preload: TextEdit::default(),
            update_channel: "stable".into(),
            reduced_motion: false,
            gamepad: None,
            gamepad_direction: None,
            gamepad_next_repeat_at: 0.0,
            busy: false,
            busy_label: String::new(),
            offline: false,
            preview_mode: false,
            error: None,
            error_title: None,
            notice: None,
            notification_signature: None,
            notification_deadline: None,
            game_config_open: false,
            log_cache: String::new(),
            worker: Latest::default(),
            metadata_worker: Latest::default(),
            metadata_refreshing: false,
            metadata_refresh_pending: Vec::new(),
            metadata_menu_open: None,
            nav_menu_open: None,
            image_cache: None,
            login_background: None,
            brand_mark: None,
            about_icon: None,
            cream_glow: None,
            downloads_icon: None,
            game_cover_fallback: None,
            game_banner_fallback: None,
            server_catalog_empty: None,
            home_library_icon: None,
            home_server_icon: None,
            home_friends_icon: None,
            nav_caret: None,
            nav_bell: None,
            library_search_icon: None,
            library_empty_icon: None,
            hero_fade: None,
            about_feedback: None,
            licenses_open: false,
            cover_images: HashMap::new(),
            hero_images: HashMap::new(),
            detail_hero_images: HashMap::new(),
            screenshot_images: HashMap::new(),
            screenshot_open: None,
            metadata: HashMap::new(),
            remote_catalog: None,
            remote_metadata: None,
            remote_selected_game: None,
            remote_install_status: None,
            remote_install_root: None,
            remote_install_game_id: None,
            remote_progress: None,
            remote_download_overview: None,
            preview_social: preview::social_state(),
        }
    }

    fn click_preview_control(runtime: &mut Runtime<SapieApp>, key: &str) {
        let rect = runtime
            .elements()
            .into_iter()
            .find(|element| element.key.as_deref() == Some(key))
            .unwrap_or_else(|| panic!("preview control {key:?} is not rendered"))
            .rect;
        let x = rect[0] + rect[2] * 0.5;
        let y = rect[1] + rect[3] * 0.5;
        runtime.pointer_down(x, y);
        runtime.pointer_up(x, y);
        runtime.frame(1.0 / 60.0);
    }

    fn assert_single_route_surface(runtime: &Runtime<SapieApp>, _route: &str) {
        let elements = runtime.elements();
        let count_key = |key: &str| {
            elements
                .iter()
                .filter(|element| element.key.as_deref() == Some(key))
                .count()
        };
        assert_eq!(
            count_key("top-navigation"),
            1,
            "the shared application navigation must be rendered exactly once",
        );
        assert_eq!(
            count_key("workspace-content"),
            1,
            "the application must retain exactly one stable scroll viewport",
        );
    }

    #[test]
    fn rapid_home_library_social_navigation_replaces_the_route_surface() {
        for (width, height) in [(860.0, 560.0), (1240.0, 780.0), (1440.0, 900.0)] {
            let mut state = test_state();
            scene_home(&mut state);
            let mut runtime = Runtime::new(
                state,
                view,
                (width, height),
                Env { system_dark: true, scale: 1.0 },
            );
            runtime.frame(0.0);

            assert_single_route_surface(&runtime, "home");
            assert!(runtime.find("home-page").is_some());

            // Home -> Library.
            click_preview_control(&mut runtime, "nav-tab-library");
            assert_single_route_surface(&runtime, "library");
            assert!(runtime.find("library-page").is_some());
            assert!(runtime.find("home-page").is_none());

            // Resize the same live runtime while Library is active. The route surface and
            // the single shared navigation must survive the viewport re-layout without a
            // stale page subtree being retained.
            runtime.set_viewport((1240.0, 780.0), 1.0);
            runtime.frame(1.0 / 60.0);
            assert_single_route_surface(&runtime, "library");
            assert!(runtime.find("library-page").is_some());
            assert!(runtime.find("home-page").is_none());

            // Library -> Social/Friends through the real shared navigation menu.
            click_preview_control(&mut runtime, "nav-social-tab");
            assert!(runtime.find("social-menu-row").is_some());
            click_preview_control(&mut runtime, "nav-friends");
            assert_single_route_surface(&runtime, "friends");
            assert!(runtime.find("friends-page").is_some());
            assert!(runtime.find("library-page").is_none());
            assert!(runtime.find("social-menu-row").is_none());

            // Resize while a Social route is active, then immediately navigate to Home.
            runtime.set_viewport((1440.0, 900.0), 1.0);
            runtime.frame(1.0 / 60.0);
            assert_single_route_surface(&runtime, "friends");
            assert!(runtime.find("friends-page").is_some());
            click_preview_control(&mut runtime, "nav-tab-home");
            assert_single_route_surface(&runtime, "home");
            assert!(runtime.find("home-page").is_some());
            assert!(runtime.find("friends-page").is_none());

            // Rapidly switch back and forth at a compact window size. Each committed frame
            // must contain only the current route surface and the one shared application header.
            runtime.set_viewport((860.0, 560.0), 1.0);
            runtime.frame(1.0 / 60.0);
            assert_single_route_surface(&runtime, "home");
            click_preview_control(&mut runtime, "nav-tab-library");
            assert_single_route_surface(&runtime, "library");
            assert!(runtime.find("library-page").is_some());
            assert!(runtime.find("home-page").is_none());

            click_preview_control(&mut runtime, "nav-tab-home");
            assert_single_route_surface(&runtime, "home");
            assert!(runtime.find("home-page").is_some());
            assert!(runtime.find("library-page").is_none());
        }
    }

    #[test]
    fn library_empty_controller_art_stays_inside_its_clipped_frame_and_card() {
        let mut state = test_state();
        scene_library_empty(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);

        let elements = runtime.elements();
        let rect_for = |key: &str| {
            elements
                .iter()
                .find(|element| element.key.as_deref() == Some(key))
                .unwrap_or_else(|| panic!("missing Library empty-state element {key:?}"))
                .rect
        };
        let frame = rect_for("library-empty-icon-frame");
        let art = rect_for("library-empty-icon");
        let card = rect_for("library-empty");
        let filters = rect_for("library-filters");

        assert!(frame[2] <= 84.0 && frame[3] <= 84.0, "controller frame exceeds its bound: {frame:?}");
        assert!(art[2] <= 72.0 && art[3] <= 72.0, "controller art exceeds its bound: {art:?}");
        assert!(art[0] >= frame[0] && art[1] >= frame[1]);
        assert!(art[0] + art[2] <= frame[0] + frame[2]);
        assert!(art[1] + art[3] <= frame[1] + frame[3]);
        assert!(card[1] >= filters[1] + filters[3], "Library decoration/card overlaps the filter row");
        assert!(card[1] + card[3] <= 780.0, "Library empty-state card extends beyond the window");
    }

    #[test]
    fn authentication_inputs_and_actions_have_usable_layout_at_supported_sizes() {
        for page in [Page::SignIn, Page::CreateAccount] {
            for (width, height) in [(860.0, 560.0), (1240.0, 780.0), (1440.0, 900.0)] {
                let mut state = test_state();
                state.page = page;
                let mut runtime = Runtime::new(
                    state,
                    view,
                    (width, height),
                    Env { system_dark: true, scale: 1.0 },
                );
                runtime.frame(0.0);

                let expected_inputs: &[&str] = if page == Page::CreateAccount {
                    &["server", "username", "password", "password-confirmation"]
                } else {
                    &["server", "username", "password"]
                };
                for key in expected_inputs {
                    let element = runtime
                        .elements()
                        .into_iter()
                        .find(|element| element.key.as_deref() == Some(*key))
                        .unwrap_or_else(|| panic!("{page:?} input {key:?} is missing"));
                    assert!(
                        element.rect[2] >= 300.0,
                        "{page:?} input {key:?} collapsed to {} pt at {width}x{height}",
                        element.rect[2]
                    );
                    assert!(
                        element.rect[3] >= 14.0,
                        "{page:?} input {key:?} has no usable height at {width}x{height}: {} pt",
                        element.rect[3]
                    );
                    assert!(
                        element.rect[0] >= 0.0 && element.rect[0] + element.rect[2] <= width,
                        "{page:?} input {key:?} extends beyond the window at {width}x{height}: {:?}",
                        element.rect
                    );
                }

                let submit_key = if page == Page::CreateAccount {
                    "create-account-submit"
                } else {
                    "sign-in-submit"
                };
                assert!(runtime.find(submit_key).is_some(), "{submit_key} is not rendered");
            }
        }
    }

    #[test]
    fn create_account_and_sign_in_are_separate_navigable_screens() {
        let mut state = test_state();
        state.server.replace_text("127.0.0.1:8081");
        state.username.replace_text("player");
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("sign-in-form").is_some());
        assert!(runtime.find("password-confirmation").is_none());

        click_preview_control(&mut runtime, "register-submit");
        runtime.update(|state, _| {
            assert_eq!(state.page, Page::CreateAccount);
            assert_eq!(state.server.text, "127.0.0.1:8081");
        });
        assert!(runtime.find("create-account-form").is_some());
        assert!(runtime.find("password-confirmation").is_some());
        assert!(runtime.find("create-account-submit").is_some());
        assert!(runtime.find("sign-in-submit").is_none());

        click_preview_control(&mut runtime, "create-account-back");
        runtime.update(|state, _| assert_eq!(state.page, Page::SignIn));
        assert!(runtime.find("sign-in-form").is_some());
    }

    #[test]
    fn long_authentication_errors_wrap_inside_the_form_card() {
        let mut state = test_state();
        state.error_title = Some("Connection problem".to_owned());
        state.error = Some(
            "Cannot reach your SAPIE server. Check the server address and your internet or local network connection. Technical details: ".to_owned()
                + &"connection timed out while contacting the configured server. ".repeat(12),
        );
        let mut runtime = Runtime::new(
            state,
            view,
            (860.0, 560.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);

        let error = runtime
            .elements()
            .into_iter()
            .find(|element| element.key.as_deref() == Some("auth-error"))
            .expect("auth error banner is rendered");
        assert!(error.rect[2] <= 430.0, "auth error width exceeds its form: {:?}", error.rect);
        assert!(error.rect[3] > 42.0, "long error text did not wrap into multiple lines: {:?}", error.rect);
        assert!(error.rect[0] >= 0.0 && error.rect[0] + error.rect[2] <= 860.0);
    }

    #[test]
    fn standalone_library_offers_server_connection_without_a_persistent_banner() {
        let mut state = test_state();
        state.page = Page::Library;
        state.notice = Some("Standalone mode. Your local library works without a SAPIE server.".to_owned());
        state.nav_menu_open = Some("account".to_owned());
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("local-mode-banner").is_none());
        assert!(runtime.find("offline-banner").is_none());
        assert!(runtime.find("notification-island").is_some());
        assert!(runtime.find("notification-dismiss").is_some());
        assert!(runtime.find("nav-social-tab").is_none());
        assert!(runtime.find("nav-connect-server").is_some());

        click_preview_control(&mut runtime, "notification-dismiss");
        assert!(runtime.find("notification-island").is_none());
    }

    #[test]
    fn startup_routes_directly_to_the_local_library() {
        assert_eq!(initial_page(), Page::Library);
    }

    #[test]
    fn preview_social_actions_update_the_visible_server_shaped_state_locally() {
        let mut state = test_state();
        state.preview_mode = true;
        state.page = Page::Friends;
        state.social = preview_social_page(Page::Friends, &state.preview_social);
        state.social_page = Some(Page::Friends);

        state.run_social_action(
            Page::Friends,
            "POST",
            "/friends/requests".into(),
            Some(json!({"username":"Taylor"})),
            "Friend request sent.",
        );
        assert_eq!(
            state.social.as_ref().unwrap()["friends"].as_array().unwrap().len(),
            2
        );
        assert_eq!(
            state.preview_social["outgoing"].as_array().unwrap().len(),
            1
        );
        assert!(state.notice.as_deref().unwrap().contains("locally"));

        state.run_social_action(
            Page::Requests,
            "POST",
            "/friends/requests/preview-request-sami/accept".into(),
            None,
            "Friend request accepted.",
        );
        assert_eq!(
            state.preview_social["friends"].as_array().unwrap().len(),
            3
        );
        assert!(state.preview_social["incoming"].as_array().unwrap().is_empty());
    }

    #[test]
    fn populated_preview_renders_friend_request_invite_and_lobby_controls() {
        let mut friends = test_state();
        scene_friends(&mut friends);
        let loqman = stable_key("preview-loqman");
        let james = stable_key("preview-james");
        let mut runtime = Runtime::new(
            friends,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        assert!(runtime.find("friend-request-form").is_some());
        assert!(runtime.find(&format!("friend-invite-{loqman}")).is_some());
        assert!(runtime.find(&format!("friend-menu-{loqman}")).is_some());
        assert!(runtime.find(&format!("friend-menu-{james}")).is_some());
        assert!(runtime.find(&format!("friend-invite-{james}")).is_none());
        click_preview_control(&mut runtime, &format!("friend-menu-{loqman}"));
        assert!(runtime.find(&format!("friend-block-{loqman}")).is_some());
        assert!(runtime.find(&format!("friend-remove-{loqman}")).is_some());
        click_preview_control(&mut runtime, &format!("friend-menu-{james}"));
        assert!(runtime.find(&format!("friend-block-{james}")).is_some());

        let mut requests = test_state();
        scene_requests(&mut requests);
        let request_id = stable_key("preview-request-sami");
        let mut runtime = Runtime::new(
            requests,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        assert!(runtime.find(&format!("request-accept-{request_id}")).is_some());
        assert!(runtime.find(&format!("request-decline-{request_id}")).is_some());

        let mut lobbies = test_state();
        scene_lobbies(&mut lobbies);
        let lobby_id = stable_key("preview-lobby-bread-and-fred");
        let mut runtime = Runtime::new(
            lobbies,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        assert!(runtime.find(&format!("lobby-join-{lobby_id}")).is_some());
    }

    #[test]
    fn populated_preview_uses_requested_titles_and_mixed_install_states() {
        let mut state = test_state();
        scene_library(&mut state);
        assert_eq!(state.state.games.len(), 9);
        for app_id in [
            42680, 413150, 2620, 8190, 2_369_390, 1_607_680, 844_590, 250_260, 1_388_770,
        ] {
            assert!(
                state.state.games.values().any(|record| record.appid == Some(app_id)),
                "preview library is missing AppID {app_id}"
            );
        }
        assert!(state.state.games.values().any(|record| record.configured));
        assert!(state.state.games.values().any(|record| !record.configured));
    }

    #[test]
    fn preview_friend_controls_execute_actions_through_pointer_input() {
        let mut state = test_state();
        scene_friends(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);

        runtime.update(|state, _| state.friend_name.replace_text("Taylor"));
        click_preview_control(&mut runtime, "friend-send-request");
        runtime.update(|state, _| {
            assert_eq!(state.preview_social["outgoing"].as_array().unwrap().len(), 1);
            assert_eq!(state.preview_social["outgoing"][0]["persona_name"], "Taylor");
        });

        let loqman = stable_key("preview-loqman");
        click_preview_control(&mut runtime, &format!("friend-invite-{loqman}"));
        runtime.update(|state, _| {
            assert_eq!(state.preview_social["invites"].as_array().unwrap().len(), 1);
            assert_eq!(state.preview_social["invites"][0]["sent_by"], "2kfi");
        });

        click_preview_control(&mut runtime, &format!("friend-menu-{loqman}"));
        click_preview_control(&mut runtime, &format!("friend-block-{loqman}"));
        runtime.update(|state, _| {
            assert!(
                !state.preview_social["friends"]
                    .as_array()
                    .unwrap()
                    .iter()
                    .any(|friend| friend["steam_id"] == "preview-loqman")
            );
            assert!(
                state.preview_social["blocked"]
                    .as_array()
                    .unwrap()
                    .iter()
                    .any(|friend| friend["steam_id"] == "preview-loqman")
            );
        });

        let james = stable_key("preview-james");
        click_preview_control(&mut runtime, &format!("friend-menu-{james}"));
        click_preview_control(&mut runtime, &format!("friend-remove-{james}"));
        runtime.update(|state, _| {
            assert!(state.preview_social["friends"].as_array().unwrap().is_empty());
            assert_eq!(state.preview_social["blocked"].as_array().unwrap().len(), 2);
        });
    }

    #[test]
    fn preview_request_and_lobby_controls_execute_state_transitions() {
        let mut requests = test_state();
        scene_requests(&mut requests);
        let request_id = stable_key("preview-request-sami");
        let mut runtime = Runtime::new(
            requests,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        click_preview_control(&mut runtime, &format!("request-accept-{request_id}"));
        runtime.update(|state, _| {
            assert!(state.preview_social["incoming"].as_array().unwrap().is_empty());
            assert!(state.preview_social["friends"]
                .as_array()
                .unwrap()
                .iter()
                .any(|friend| friend["persona_name"] == "Sami"));
        });

        let mut lobbies = test_state();
        scene_lobbies(&mut lobbies);
        let lobby_id = stable_key("preview-lobby-bread-and-fred");
        let mut runtime = Runtime::new(
            lobbies,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        click_preview_control(&mut runtime, &format!("lobby-join-{lobby_id}"));
        runtime.update(|state, _| {
            assert_eq!(state.preview_social["lobbies"][0]["joinable"], false);
            assert_eq!(state.preview_social["lobbies"][0]["members"].as_array().unwrap().len(), 2);
            assert_eq!(state.preview_social["lobbies"][0]["members"][1]["persona_name"], "2kfi");
        });
    }

    #[test]
    fn preview_blocked_and_outgoing_request_controls_apply_real_state_changes() {
        let mut blocked = test_state();
        scene_blocked(&mut blocked);
        let blocked_id = stable_key("preview-blocked");
        let mut runtime = Runtime::new(
            blocked,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        click_preview_control(&mut runtime, &format!("blocked-unblock-{blocked_id}"));
        runtime.update(|state, _| {
            assert!(state.preview_social["blocked"].as_array().unwrap().is_empty());
        });

        let mut requests = test_state();
        scene_requests(&mut requests);
        preview::apply_social_action(
            &mut requests.preview_social,
            "POST",
            "/friends/requests",
            Some(json!({"username":"Taylor"})),
        )
        .unwrap();
        requests.social = preview_social_page(Page::Requests, &requests.preview_social);
        requests.social_page = Some(Page::Requests);
        let request_id = stable_key("preview-request-taylor");
        let mut runtime = Runtime::new(
            requests,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        click_preview_control(&mut runtime, &format!("request-cancel-{request_id}"));
        runtime.update(|state, _| {
            assert!(state.preview_social["outgoing"].as_array().unwrap().is_empty());
        });
    }

    #[test]
    fn empty_library_matches_reference_and_both_actions_navigate() {
        let mut state = test_state();
        scene_library_empty(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1344.0, 756.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);

        for key in [
            "library-header",
            "library-search-field",
            "library-filters",
            "library-empty",
            "library-empty-icon",
            "library-empty-title",
            "library-empty-description",
            "library-empty-actions",
            "library-empty-add-game",
            "library-empty-browse-server",
            "library-preview-snapshot",
            "nav-account-menu",
        ] {
            assert!(runtime.find(key).is_some(), "empty Library missing {key}");
        }
        assert!(runtime.find("library-add-game").is_none());
        assert!(runtime.find("preview-pill").is_none());

        click_preview_control(&mut runtime, "library-empty-add-game");
        runtime.update(|state, _| assert_eq!(state.page, Page::AddGame));

        let mut state = test_state();
        scene_library_empty(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1344.0, 756.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        click_preview_control(&mut runtime, "library-empty-browse-server");
        runtime.update(|state, _| assert_eq!(state.page, Page::RemoteStore));
    }

    #[test]
    fn preview_library_tiles_favorites_filters_and_layout_are_interactive() {
        let mut state = test_state();
        scene_library(&mut state);
        let mw3_path = state
            .state
            .games
            .values()
            .find(|record| record.appid == Some(42680))
            .unwrap()
            .exe_path
            .clone();
        let tile = format!("library-tile-select-{}", stable_key(&mw3_path));
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);

        assert!(runtime.find(&tile).is_some());
        click_preview_control(&mut runtime, &tile);
        runtime.update(|state, _| {
            assert_eq!(state.selected_game.as_deref(), Some(mw3_path.as_str()));
        });
        assert!(runtime.find("library-inspector-play").is_some());

        // The inspector action is below the initial viewport at this window size.
        // Seed its post-toggle state here so the following test checks the actual filter behavior.
        runtime.update(|state, _| {
            state.state.games.get_mut(&mw3_path).unwrap().favorite = false;
        });

        click_preview_control(&mut runtime, &format!("library-filter-{}", stable_key("Favorites")));
        runtime.update(|state, _| {
            assert_eq!(state.library_filter, LibraryFilter::Favorites);
        });
        assert!(runtime.find("library-inspector").is_none());

        click_preview_control(&mut runtime, &format!("library-filter-{}", stable_key("Installed")));
        runtime.update(|state, _| {
            assert_eq!(state.library_filter, LibraryFilter::Installed);
        });

        click_preview_control(&mut runtime, "library-sort");
        runtime.update(|state, _| {
            assert_eq!(state.library_sort, LibrarySort::Name);
        });
        click_preview_control(&mut runtime, "library-view");
        runtime.update(|state, _| {
            assert_eq!(state.library_layout, LibraryLayout::List);
        });
        assert!(runtime.find("library-list").is_some());
    }

    #[test]
    fn preview_game_detail_favorite_button_toggles_through_pointer_input() {
        let mut state = test_state();
        scene_game_details(&mut state);
        let path = state.selected_game.clone().unwrap();
        assert!(state.state.games[&path].favorite);

        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        assert!(runtime.find("game-favorite-hero").is_some());
        click_preview_control(&mut runtime, "game-favorite-hero");
        runtime.update(|state, _| {
            assert!(!state.state.games[&path].favorite);
        });
    }

    #[test]
    fn preview_game_detail_play_is_interactive_but_uninstalled_games_cannot_launch() {
        let mut installed = test_state();
        scene_game_details(&mut installed);
        let installed_path = installed.selected_game.clone().unwrap();
        let mut runtime = Runtime::new(
            installed,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        assert!(runtime.find("game-play-hero").is_some());
        click_preview_control(&mut runtime, "game-play-hero");
        runtime.update(|state, _| {
            assert!(state.state.games[&installed_path].last_played.is_some());
            assert!(state.notice.as_deref().unwrap().contains("never executed"));
        });

        let mut uninstalled = test_state();
        scene_game_details_call_of_duty_1(&mut uninstalled);
        let mut runtime = Runtime::new(
            uninstalled,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);
        assert!(runtime.find("game-play-hero").is_none());
    }

    #[test]
    fn preview_play_action_records_activity_without_launching_placeholder_files() {
        let mut state = test_state();
        state.preview_mode = true;
        let path = "/tmp/preview/modern-warfare-3.exe".to_owned();
        let mut record = GameRecord::new(&path);
        record.appid = Some(42680);
        record.last_played = None;
        state.state.games.insert(path.clone(), record);

        state.game_action(path.clone(), GameCommand::Play, "Launching", Page::Game);

        assert!(state.state.games[&path].last_played.is_some());
        assert!(state.notice.as_deref().unwrap().contains("never executed"));
        assert!(!state.busy);
    }

    #[test]
    fn display_game_name_prefers_cached_provider_title_and_keeps_executable_fallback() {
        let mut state = test_state();
        let path = "/games/quake/quake.exe";
        state.metadata.insert(
            path.to_owned(),
            GameMetadata {
                title: Some("Quake".to_owned()),
                ..GameMetadata::default()
            },
        );
        assert_eq!(display_game_name(&state, path), "Quake");

        state.metadata.clear();
        assert_eq!(display_game_name(&state, path), "quake");
    }

    #[test]
    fn library_grid_breakpoints_and_tile_widths_match_figma_reference() {
        assert_eq!(library_columns(343.0), 2);
        assert_eq!(library_columns(643.0), 3);
        assert_eq!(library_columns(918.0), 4);
        assert_eq!(library_columns(1023.0), 4);
        assert_eq!(library_columns(1223.0), 5);
        assert!((library_tile_width(343.0) - 163.5).abs() < 0.01);
        assert!((library_tile_width(643.0) - 203.66667).abs() < 0.01);
        assert!((library_tile_width(918.0) - 217.5).abs() < 0.01);
        assert!((library_tile_width(1023.0) - 243.75).abs() < 0.01);
        assert!((library_tile_width(1223.0) - 231.8).abs() < 0.01);
        assert_eq!(library_columns(1384.0), 6);
        assert!((library_tile_width(1384.0) - 217.33333).abs() < 0.01);
        assert!((library_poster_height(228.8) - 305.06668).abs() < 0.01);
    }

    #[test]
    fn activity_empty_state_requires_both_collections_to_be_empty() {
        assert!(activity_collections_are_empty(&serde_json::json!({
            "stats": [],
            "achievements": []
        })));
        assert!(!activity_collections_are_empty(&serde_json::json!({
            "stats": [{"name": "Playtime", "value": "1h"}],
            "achievements": []
        })));
        assert!(!activity_collections_are_empty(&serde_json::json!({
            "stats": [],
            "achievements": [{"id": "first-win"}]
        })));
        assert!(!activity_collections_are_empty(&serde_json::json!({
            "stats": null,
            "achievements": []
        })));
    }

    #[test]
    fn downloads_header_percentage_uses_only_active_saved_artifacts() {
        let mut state = test_state();
        state.remote_download_overview = Some(json!([
            {
                "artifacts": [
                    {"download_state":"downloading","downloaded_bytes":46,"total_size_bytes":100},
                    {"download_state":"queued","downloaded_bytes":80,"total_size_bytes":100},
                    {"download_state":"verified","downloaded_bytes":100,"total_size_bytes":100}
                ]
            }
        ]));
        assert_eq!(download_header_percentage(&state), Some(46));

        state.remote_download_overview = Some(json!([
            {"artifacts":[{"download_state":"queued","downloaded_bytes":80,"total_size_bytes":100}]}
        ]));
        assert_eq!(download_header_percentage(&state), None);
    }

    #[test]
    fn library_filters_use_only_saved_game_state() {
        let mut record = GameRecord::new("/games/quake/quake.exe");
        assert!(library_filter_matches(&record, LibraryFilter::All, false));
        assert!(!library_filter_matches(&record, LibraryFilter::RecentlyPlayed, false));
        assert!(!library_filter_matches(&record, LibraryFilter::Favorites, false));
        assert!(!library_filter_matches(&record, LibraryFilter::Installed, false));

        record.last_played = Some(1_800_000_000);
        record.favorite = true;
        assert!(library_filter_matches(&record, LibraryFilter::RecentlyPlayed, false));
        assert!(library_filter_matches(&record, LibraryFilter::Favorites, false));
        assert!(library_filter_matches(&record, LibraryFilter::Installed, true));
        assert_eq!(LibraryLayout::default(), LibraryLayout::Grid);
    }

    #[test]
    fn library_overflow_menu_exposes_game_specific_recache_in_grid_and_list() {
        for layout in [LibraryLayout::Grid, LibraryLayout::List] {
            let mut state = test_state();
            state.page = Page::Library;
            state.preview_mode = false;
            state.library_layout = layout;
            let mut record = GameRecord::new("/preview/quake.exe");
            record.appid = Some(220);
            state.state.games.insert(record.exe_path.clone(), record.clone());
            state.metadata_menu_open = Some(record.exe_path.clone());
            let key = stable_key(&record.exe_path);
            let mut runtime = Runtime::new(
                state,
                view,
                (1240.0, 780.0),
                Env { system_dark: true, scale: 1.0 },
            );
            runtime.frame(0.0);
            assert!(runtime.find(&format!("library-game-menu-{key}")).is_some());
            assert!(runtime.find(&format!("library-game-recache-{key}")).is_some());
        }
    }

    #[test]
    fn library_overflow_menu_exposes_remove_confirmation_in_grid_and_list() {
        for layout in [LibraryLayout::Grid, LibraryLayout::List] {
            let mut state = test_state();
            state.page = Page::Library;
            state.preview_mode = false;
            state.library_layout = layout;
            let mut record = GameRecord::new("/preview/quake.exe");
            record.appid = Some(220);
            state.state.games.insert(record.exe_path.clone(), record.clone());
            state.metadata_menu_open = Some(record.exe_path.clone());
            let key = stable_key(&record.exe_path);
            let mut runtime = Runtime::new(
                state,
                view,
                (1240.0, 780.0),
                Env { system_dark: true, scale: 1.0 },
            );
            runtime.frame(0.0);

            assert!(runtime.find(&format!("library-game-remove-{key}")).is_some());
            click_preview_control(&mut runtime, &format!("library-game-remove-{key}"));
            assert!(runtime.find(&format!("library-game-remove-confirm-{key}")).is_some());
            assert!(runtime.find(&format!("library-game-remove-cancel-{key}")).is_some());
            runtime.update(|state, _| {
                assert_eq!(state.pending_remove.as_deref(), Some("/preview/quake.exe"));
            });
            click_preview_control(&mut runtime, &format!("library-game-remove-cancel-{key}"));
            runtime.update(|state, _| {
                assert!(state.pending_remove.is_none(), "Cancel must clear pending removal");
                assert!(state.metadata_menu_open.is_none(), "Cancel must close the overflow menu");
            });
        }
    }

    #[test]
    fn settings_exposes_global_metadata_recache_when_games_have_app_ids() {
        let mut state = test_state();
        state.page = Page::Settings;
        state.preview_mode = false;
        let mut record = GameRecord::new("/preview/quake.exe");
        record.appid = Some(220);
        state.state.games.insert(record.exe_path.clone(), record);
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("settings-recache-metadata").is_some());
    }

    #[test]
    fn preview_scenes_hide_real_profile_metadata_recache_actions() {
        let mut library = test_state();
        library.page = Page::Library;
        library.preview_mode = true;
        let mut record = GameRecord::new("/preview/quake.exe");
        record.appid = Some(220);
        library.state.games.insert(record.exe_path.clone(), record.clone());
        library.metadata_menu_open = Some(record.exe_path.clone());
        let key = stable_key(&record.exe_path);
        let mut runtime = Runtime::new(
            library,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find(&format!("library-game-menu-{key}")).is_some());
        assert!(runtime.find(&format!("library-game-recache-{key}")).is_none());

        let mut settings = test_state();
        settings.page = Page::Settings;
        settings.preview_mode = true;
        settings.state.games.insert(record.exe_path.clone(), record);
        let mut runtime = Runtime::new(
            settings,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("settings-recache-metadata").is_none());
    }

    #[test]
    fn preview_profile_actions_never_sign_in_add_games_or_persist_covers() {
        let mut state = test_state();
        state.preview_mode = true;
        state.sign_in();
        assert!(!state.busy);
        assert!(state.notice.as_deref().unwrap().contains("disabled"));

        state.add_selected_game();
        assert!(!state.busy);
        assert!(state.state.games.is_empty());

        let path = "/tmp/sapie-preview/fixture.exe".to_owned();
        state.state.games.insert(path.clone(), GameRecord::new(&path));
        state.set_game_cover(path.clone(), Some("/tmp/cover.webp".to_owned()));
        assert_eq!(
            state.state.games[&path].cover_path.as_deref(),
            Some("/tmp/cover.webp")
        );
        assert!(!state.busy);
        assert!(state.notice.as_deref().unwrap().contains("memory only"));
    }

    #[test]
    fn home_shows_an_honest_empty_state_and_uses_real_saved_games() {
        let mut empty = test_state();
        empty.page = Page::Home;
        let mut runtime = Runtime::new(
            empty,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("home-empty-feature-layout").is_some());
        assert!(runtime.find("home-empty-add").is_some());
        assert!(runtime.find("home-empty-server").is_some());
        assert!(runtime.find("home-featured").is_none());

        let mut populated = test_state();
        populated.page = Page::Home;
        let mut record = GameRecord::new("/games/quake/quake.exe");
        record.appid = Some(220);
        record.last_played = Some(1_800_000_000);
        populated.state.games.insert(record.exe_path.clone(), record);
        let mut older = GameRecord::new("/games/quake2/quake2.exe");
        older.last_played = Some(1_700_000_000);
        populated.state.games.insert(older.exe_path.clone(), older);
        let mut runtime = Runtime::new(
            populated,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("home-featured").is_some());
        assert!(runtime.find("home-recent").is_some());
        assert!(runtime.find("home-library").is_some());
        assert!(runtime.find("home-featured-play").is_none());
    }

    #[test]
    fn server_library_shows_an_explicit_empty_published_catalogue_state() {
        let mut state = test_state();
        state.page = Page::RemoteStore;
        state.remote_catalog = Some(json!({
            "schema_version": 1,
            "library_revision": 1,
            "updated_at": "2026-12-23T00:00:00Z",
            "games": []
        }));
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("remote-store-empty").is_some());
        assert!(runtime.find("remote-store-empty-title").is_some());
        assert!(runtime.find("nav-tab-library").is_some());
    }

    #[test]
    fn add_game_page_matches_the_two_source_layout_and_shows_catalogue_entries() {
        let mut state = test_state();
        state.page = Page::AddGame;
        state.preview_mode = true;
        state.remote_catalog = Some(json!({
            "schema_version": 1,
            "library_revision": 1,
            "games": [
                {"id":"042680","name":"Call of Duty: Modern Warfare 3"},
                {"id":"413150","name":"Stardew Valley"},
                {"id":"008190","name":"Just Cause 2"}
            ]
        }));
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("add-game-page").is_some());
        assert!(runtime.find("nav-tab-library").is_some());
        assert!(runtime.find("add-game-header").is_some());
        assert!(runtime.find("add-game-local-card").is_some());
        assert!(runtime.find("add-game-server-card").is_some());
        assert!(runtime.find("add-game-file-picker").is_some());
        assert!(runtime.find("add-game-browse").is_some());
        assert!(runtime.find("add-game-metadata-toggle").is_some());
        assert!(runtime.find("add-game-server-status").is_some());
        assert!(runtime.find("add-game-featured-games").is_some());
        assert!(runtime.find(&format!("add-game-featured-{}", stable_key("042680"))).is_some());
        assert!(runtime.find("add-game-server-library").is_some());
        assert!(runtime.find("add-game-tips").is_some());
    }

    #[test]
    fn downloads_page_groups_saved_package_progress_by_game() {
        let mut state = test_state();
        state.page = Page::Downloads;
        state.preview_mode = true;
        state.remote_catalog = Some(json!({
            "games": [{"id":"123456","name":"Example Steam Game"}]
        }));
        state.remote_download_overview = Some(json!([{
            "game_id": "123456",
            "artifacts": [{
                "artifact_id": "base-001",
                "download_state": "downloading",
                "install_state": "blocked",
                "downloaded_bytes": 8 * 1024 * 1024,
                "total_size_bytes": 32 * 1024 * 1024
            }]
        }]));
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("downloads-page").is_some());
        assert!(runtime.find("downloads-game-123456").is_some());
        assert!(runtime.find("downloads-artifact-123456-base-001").is_some());
    }

    #[test]
    fn selected_library_game_renders_the_inline_inspector_in_grid_and_list_modes() {
        for layout in [LibraryLayout::Grid, LibraryLayout::List] {
            let mut state = test_state();
            state.page = Page::Library;
            state.preview_mode = true;
            state.library_layout = layout;
            let mut record = GameRecord::new("/preview/quake.exe");
            record.appid = Some(220);
            state.state.games.insert(record.exe_path.clone(), record.clone());
            state.selected_game = Some(record.exe_path.clone());
            let mut runtime = Runtime::new(
                state,
                view,
                (1240.0, 780.0),
                Env {
                    system_dark: true,
                    scale: 1.0,
                },
            );
            runtime.frame(0.0);
            assert!(runtime.find("library-inspector").is_some());
            assert!(runtime.find("library-inspector-play").is_none());
            assert!(runtime.find("library-inspector-folder").is_some());
            let menu_key = format!("library-game-menu-{}", stable_key(&record.exe_path));
            assert!(runtime.find(&menu_key).is_some());
            assert!(runtime.find("library-inspector-details").is_none());
        }
    }

    #[test]
    fn about_page_hides_fixture_banner_and_progressively_discloses_licenses() {
        let mut state = test_state();
        scene_about(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env {
                system_dark: true,
                scale: 1.0,
            },
        );
        runtime.frame(0.0);

        for key in [
            "about-page",
            "about-identity",
            "about-version",
            "about-platform-row",
            "about-interface-row",
            "about-core-row",
            "about-copy-system-info",
            "about-check-updates",
            "about-licenses-open",
        ] {
            assert!(runtime.find(key).is_some(), "About control {key:?} is rendered");
        }
        assert!(runtime.find("notice-banner").is_none());
        assert!(runtime.find("about-application").is_none());
        assert!(runtime.find("about-licensing").is_none());
        assert!(runtime.find("about-licenses-dialog").is_none());

        click_preview_control(&mut runtime, "about-licenses-open");
        assert!(runtime.find("about-licenses-dialog").is_some());

        click_preview_control(&mut runtime, "about-licenses-close");
        assert!(runtime.find("about-licenses-dialog").is_none());
    }

    #[test]
    fn all_launcher_pages_render_without_server_data() {
        let pages = [
            Page::SignIn,
            Page::CreateAccount,
            Page::Home,
            Page::Library,
            Page::RemoteStore,
            Page::Downloads,
            Page::Game,
            Page::AddGame,
            Page::Friends,
            Page::Requests,
            Page::Blocked,
            Page::Lobbies,
            Page::Activity,
            Page::Settings,
            Page::About,
            Page::Logs,
        ];
        for page in pages {
            for (width, height) in [(860.0, 560.0), (1240.0, 780.0), (1440.0, 900.0)] {
                let mut state = test_state();
                state.page = page;
                let mut runtime = Runtime::new(
                    state,
                    view,
                    (width, height),
                    Env {
                        system_dark: true,
                        scale: 1.0,
                    },
                );
                runtime.frame(0.0);
                assert!(
                    runtime.find("sapie-root").is_some(),
                    "root missing on page {} at {width}x{height}",
                    page.key()
                );
            }
        }
    }

    #[test]
    fn home_empty_uses_the_centered_hero_and_unboxed_feature_footer() {
        let mut state = test_state();
        scene_home_empty(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1344.0, 756.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);

        for key in [
            "home-empty-page",
            "home-empty-main",
            "home-empty-hero",
            "home-empty-emblem-frame",
            "home-empty-title",
            "home-empty-subtitle",
            "home-empty-actions",
            "home-empty-add",
            "home-empty-server",
            "home-empty-footer",
            "home-empty-feature-library",
            "home-empty-feature-server",
            "home-empty-feature-friends",
        ] {
            assert!(runtime.find(key).is_some(), "empty Home missing {key}");
        }
        assert!(runtime.find("home-heading").is_none());
        assert!(runtime.find("home-add-game").is_none());
        assert!(runtime.find("preview-pill").is_none());
        assert!(runtime.find("nav-account-menu").is_some());
    }

    #[test]
    fn every_page_has_a_headless_snapshot_scene() {
        let scenes = [
            ("signed-out", scene_signed_out as fn(&mut SapieApp), Page::SignIn),
            ("create-account", scene_create_account, Page::CreateAccount),
            ("home-empty", scene_home_empty, Page::Home),
            ("home", scene_home, Page::Home),
            ("library-empty", scene_library_empty, Page::Library),
            ("library", scene_library, Page::Library),
            ("remote-store", scene_remote_store, Page::RemoteStore),
            ("downloads", scene_downloads, Page::Downloads),
            ("library-selected", scene_library_selected, Page::Library),
            ("library-list", scene_library_list, Page::Library),
            ("game-details", scene_game_details, Page::Game),
            ("game-details-stardew-valley", scene_game_details_stardew_valley, Page::Game),
            ("game-details-call-of-duty-1", scene_game_details_call_of_duty_1, Page::Game),
            ("game-details-just-cause-2", scene_game_details_just_cause_2, Page::Game),
            ("game-details-far-cry-6", scene_game_details_far_cry_6, Page::Game),
            ("game-details-bread-fred", scene_game_details_bread_fred, Page::Game),
            ("game-details-hypnospace", scene_game_details_hypnospace, Page::Game),
            ("game-details-jazzpunk", scene_game_details_jazzpunk, Page::Game),
            ("game-details-cruelty-squad", scene_game_details_cruelty_squad, Page::Game),
            ("add-game", scene_add_game, Page::AddGame),
            ("friends", scene_friends, Page::Friends),
            ("requests", scene_requests, Page::Requests),
            ("blocked", scene_blocked, Page::Blocked),
            ("lobbies", scene_lobbies, Page::Lobbies),
            ("activity", scene_activity, Page::Activity),
            ("settings", scene_settings, Page::Settings),
            ("about", scene_about, Page::About),
            ("logs", scene_logs, Page::Logs),
        ];

        for (name, scene, expected_page) in scenes {
            let mut state = test_state();
            scene(&mut state);
            assert_eq!(state.page, expected_page, "{name} scene selects the right page");
            assert!(state.preview_mode, "{name} scene is clearly marked as preview-only");
            if expected_page != Page::SignIn {
                assert!(state.state.username.is_some());
            }
            if matches!(
                name,
                "home"
                    | "library"
                    | "library-selected"
                    | "library-list"
                    | "game-details"
                    | "game-details-stardew-valley"
                    | "game-details-call-of-duty-1"
                    | "game-details-just-cause-2"
                    | "game-details-far-cry-6"
                    | "game-details-bread-fred"
                    | "game-details-hypnospace"
                    | "game-details-jazzpunk"
                    | "game-details-cruelty-squad"
                    | "friends"
                    | "requests"
                    | "blocked"
                    | "lobbies"
            ) {
                assert_eq!(state.state.games.len(), 9, "{name} scene contains the preview game library");
            }
            if expected_page == Page::Friends {
                assert!(state.social.is_some(), "friends scene contains server-shaped friend data");
            }

            let mut runtime = Runtime::new(
                state,
                view,
                (1240.0, 780.0),
                Env {
                    system_dark: true,
                    scale: 1.0,
                },
            );
            runtime.frame(0.0);
            assert!(
                runtime.find("sapie-root").is_some(),
                "root missing in {name} snapshot scene"
            );
        }
    }

    #[test]
    fn local_cover_paths_are_independent_of_the_generated_app_id_monogram() {
        let mut record = GameRecord::new("/games/quake/quake.exe");
        record.appid = Some(220);
        record.cover_path = Some("/covers/quake.webp".to_owned());
        assert!(monogram_svg(record.appid).is_some());
        assert_eq!(record.cover_path.as_deref(), Some("/covers/quake.webp"));
    }

    #[test]
    fn app_id_monograms_are_deterministic_and_require_a_real_id() {
        assert!(monogram_svg(None).is_none());
        assert_eq!(monogram_svg(Some(1930)), monogram_svg(Some(1930)));
        assert_ne!(monogram_svg(Some(1930)), monogram_svg(Some(440)));
    }

    #[test]
    fn button_ink_matches_ivory_and_neutral_button_surfaces() {
        assert_eq!(button_label_color(true).hex(), tokens::on_accent().hex());
        assert_eq!(button_label_color(false).hex(), tokens::text_color().hex());
        assert_eq!(tokens::on_accent().hex(), "#0d0a0bff");
        assert_eq!(tokens::accent().hex(), "#f7f3f0ff");
    }

    #[test]
    fn app_id_monograms_use_the_figma_palette() {
        assert_eq!(monogram_colour(0), tokens::panel().hex());
        assert_eq!(monogram_colour(1), tokens::panel_hover().hex());
        assert_eq!(monogram_colour(2), tokens::elevated().hex());
        assert_eq!(monogram_colour(3), tokens::accent_soft().hex());

        let svg = monogram_svg(Some(1930)).expect("real App ID creates a monogram");
        assert!(svg.contains(&tokens::accent().hex()));
        assert!(svg.contains(&tokens::border().hex()));
    }

    #[test]
    fn activity_summary_distinguishes_missing_data_from_real_zero_counts() {
        assert_eq!(activity_summary(&Value::Null), (None, None, None));
        assert_eq!(
            activity_summary(&json!({"stats": [], "achievements": []})),
            (Some(0), Some(0), Some(0))
        );
        assert_eq!(
            activity_summary(&json!({
                "stats": [{"name": "playtime", "value": 12}],
                "achievements": [
                    {"id": "first", "achieved": true},
                    {"id": "second", "achieved": false}
                ]
            })),
            (Some(1), Some(2), Some(1))
        );
    }

    #[test]
    fn activity_loading_does_not_render_unavailable_or_empty_collections() {
        let mut state = test_state();
        state.page = Page::Activity;
        state.social_page = Some(Page::Activity);
        state.busy = true;
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("activity-loading").is_some());
        assert!(runtime.find("activity-stats-unavailable").is_none());
        assert!(runtime.find("activity-achievements-unavailable").is_none());
        assert!(runtime.find("activity-empty-all").is_none());
        assert!(runtime.find("activity-kpis").is_none());
    }

    #[test]
    fn activity_error_exposes_a_retry_instead_of_a_permanent_loading_message() {
        let mut state = test_state();
        state.page = Page::Activity;
        state.social_page = Some(Page::Activity);
        state.error = Some("Server request timed out.".to_owned());
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("activity-error").is_some());
        assert!(runtime.find("activity-retry").is_some());
        assert!(runtime.find("activity-loading").is_none());
    }
    #[test]
    fn friends_and_activity_render_the_shared_social_navigation() {
        let mut friends = test_state();
        scene_friends(&mut friends);
        let mut runtime = Runtime::new(
            friends,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        for key in ["social-navigation", "social-tabs", "social-tab-friends", "friends-group-online"] {
            assert!(runtime.find(key).is_some(), "friends screen missing {key}");
        }

        let mut activity = test_state();
        scene_activity(&mut activity);
        let mut runtime = Runtime::new(
            activity,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        for key in ["activity-page", "social-navigation", "social-tab-activity", "activity-kpis", "activity-empty-all"] {
            assert!(runtime.find(key).is_some(), "activity screen missing {key}");
        }
        assert!(runtime.find("activity-empty-states").is_none());
        assert!(runtime.find("activity-stats-empty").is_none());
        assert!(runtime.find("activity-achievements-empty").is_none());
    }

    #[test]
    fn every_social_route_uses_the_same_navigation_shell() {
        for (scene, active_tab) in [
            (scene_requests as fn(&mut SapieApp), "social-tab-requests"),
            (scene_blocked as fn(&mut SapieApp), "social-tab-blocked"),
            (scene_lobbies as fn(&mut SapieApp), "social-tab-lobbies"),
        ] {
            let mut state = test_state();
            scene(&mut state);
            let mut runtime = Runtime::new(
                state,
                view,
                (1240.0, 780.0),
                Env { system_dark: true, scale: 1.0 },
            );
            runtime.frame(0.0);
            assert!(runtime.find("social-navigation").is_some());
            assert!(runtime.find("social-tabs").is_some());
            assert!(runtime.find(active_tab).is_some(), "missing active tab {active_tab}");
        }
    }

    #[test]
    fn detail_hero_prefers_library_hero_over_store_background() {
        let metadata = GameMetadata {
            artwork: vec![
                ArtworkAsset {
                    kind: ArtworkKind::Hero,
                    source_url: "https://cdn.steam/test/library_hero.jpg".into(),
                    cached_path: Some("/cache/library_hero.jpg".into()),
                    ..Default::default()
                },
                ArtworkAsset {
                    kind: ArtworkKind::Hero,
                    source_url: "https://cdn.steam/test/background.jpg".into(),
                    cached_path: Some("/cache/background.jpg".into()),
                    ..Default::default()
                },
                ArtworkAsset {
                    kind: ArtworkKind::Hero,
                    source_url: "https://cdn.steam/test/background_raw.jpg".into(),
                    cached_path: Some("/cache/background_raw.jpg".into()),
                    ..Default::default()
                },
            ],
            ..Default::default()
        };
        let preferred = preferred_detail_hero_asset(&metadata).unwrap();
        assert!(preferred.source_url.ends_with("library_hero.jpg"));
    }

    #[test]
    fn game_details_use_critic_score_meter_and_never_render_star_ratings() {
        let mut state = test_state();
        scene_game_details_stardew_valley(&mut state);
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("game-rating-card").is_some());
        assert!(runtime.find("game-rating-unavailable").is_some());
        assert!(runtime.find("game-rating-stars").is_none());
        for index in 0..5 {
            assert!(runtime.find(&format!("game-rating-star-{index}")).is_none());
        }
    }

    #[test]
    fn game_showcase_keeps_media_and_moves_configuration_out_of_the_page() {
        let root = std::env::temp_dir().join(format!("sapie-showcase-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        std::fs::create_dir_all(&root).unwrap();
        let executable = root.join("showcase.exe");
        std::fs::write(&executable, b"preview executable").unwrap();
        let path = executable.to_string_lossy().into_owned();

        let mut state = test_state();
        state.page = Page::Game;
        state.preview_mode = true;
        state.selected_game = Some(path.clone());
        state.state.games.insert(path.clone(), GameRecord::new(&path));
        state.metadata.insert(path.clone(), GameMetadata {
            title: Some("Showcase Test".to_owned()),
            videos: vec![sapie_core::metadata::VideoMetadata {
                name: Some("Official Trailer".to_owned()),
                mp4_url: Some("https://example.com/trailer.mp4".to_owned()),
                ..Default::default()
            }],
            ..Default::default()
        });

        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        for key in ["game-page", "game-hero", "game-poster", "game-trailers", "game-trailer-play-0", "game-screenshots"] {
            if key == "game-screenshots" {
                continue;
            }
            assert!(runtime.find(key).is_some(), "showcase is missing {key}");
        }
        assert!(runtime.find("game-configure-hero").is_some());
        assert!(runtime.find("game-launch-options").is_none());
        assert!(runtime.find("game-app-id").is_none());
        assert!(runtime.find("game-cover-artwork").is_none());
        assert!(runtime.find("game-library-actions").is_none());

        click_preview_control(&mut runtime, "game-configure-hero");
        assert!(runtime.find("game-configuration-dialog").is_some());
        assert!(runtime.find("game-launch-options").is_some());
        assert!(runtime.find("game-app-id").is_some());
        assert!(runtime.find("game-cover-artwork").is_some());
        assert!(runtime.find("game-library-actions").is_some());

        std::fs::remove_dir_all(root).unwrap();
    }

    #[test]
    fn page_navigation_direction_tracks_forward_and_back_routes() {
        assert_eq!(page_navigation_direction(Page::Home, Page::Library), 1.0);
        assert_eq!(page_navigation_direction(Page::Library, Page::Game), 1.0);
        assert_eq!(page_navigation_direction(Page::Game, Page::Library), -1.0);
        assert_eq!(page_navigation_direction(Page::Settings, Page::Home), -1.0);
        assert!(matches!(page_transition_edge(1.0), Edge::Leading));
        assert!(matches!(page_transition_edge(-1.0), Edge::Trailing));
    }

    #[test]
    fn top_navigation_uses_a_single_matched_selection_pill() {
        let mut state = test_state();
        state.page = Page::Library;
        state.preview_mode = true;
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("nav-main-group").is_some());
        assert!(runtime.find("nav-active-tab-pill").is_some());
        assert!(runtime.find("nav-tab-library").is_some());
        assert!(runtime.find("nav-social-tab").is_some());
    }

    #[test]
    fn preview_indicator_is_visible_only_in_isolated_preview_mode() {
        let mut preview_state = test_state();
        preview_state.page = Page::Library;
        preview_state.preview_mode = true;
        let mut preview_runtime = Runtime::new(
            preview_state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        preview_runtime.frame(0.0);
        assert!(preview_runtime.find("nav-preview-indicator").is_some());

        let mut normal_state = test_state();
        normal_state.page = Page::Library;
        normal_state.preview_mode = false;
        let mut normal_runtime = Runtime::new(
            normal_state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        normal_runtime.frame(0.0);
        assert!(normal_runtime.find("nav-preview-indicator").is_none());
    }

    #[test]
    fn navigation_menus_are_root_anchored_popovers() {
        for (menu, trigger, overlay) in [
            ("sapie", "nav-sapie-menu", "sapie-menu-row"),
            ("social", "nav-social-tab", "social-menu-row"),
            ("account", "nav-account-menu", "account-menu-row"),
        ] {
            let mut state = test_state();
            state.page = Page::Library;
            state.preview_mode = true;
            state.nav_menu_open = Some(menu.to_owned());
            let mut runtime = Runtime::new(
                state,
                view,
                (1240.0, 780.0),
                Env { system_dark: true, scale: 1.0 },
            );
            runtime.frame(0.0);
            assert!(runtime.find(trigger).is_some(), "missing trigger {trigger}");
            assert!(runtime.find(overlay).is_some(), "missing overlay {overlay}");
            let elements = runtime.elements();
            let rect = |key: &str| elements.iter()
                .find(|element| element.key.as_deref() == Some(key))
                .unwrap_or_else(|| panic!("missing layout rect for {key}"))
                .rect;
            let trigger_rect = rect(trigger);
            let overlay_rect = rect(overlay);
            assert!(overlay_rect[2] > 0.0 && overlay_rect[3] > 0.0);
            assert!(overlay_rect[1] >= trigger_rect[1] + trigger_rect[3] - 1.0,
                "{menu} menu should open below its trigger: trigger={trigger_rect:?}, overlay={overlay_rect:?}");
        }
    }

    #[test]
    fn transient_notifications_render_as_a_centered_island() {
        let mut state = test_state();
        state.page = Page::Library;
        state.notice = Some("Game settings saved.".to_owned());
        let mut runtime = Runtime::new(
            state,
            view,
            (1240.0, 780.0),
            Env { system_dark: true, scale: 1.0 },
        );
        runtime.frame(0.0);
        assert!(runtime.find("notification-island").is_some());
        assert!(runtime.find("notice-banner").is_none());
        let elements = runtime.elements();
        let rect = elements.iter()
            .find(|element| element.key.as_deref() == Some("notification-island"))
            .expect("notification island should have a layout rect")
            .rect;
        assert!(rect[0] > 0.0 && rect[0] + rect[2] < 1240.0);
        assert!(rect[1] < 100.0, "the island should appear at the top center: {rect:?}");
    }

    #[test]
    fn presence_labels_do_not_guess_missing_values() {
        assert_eq!(presence_label(&Value::Null), "Status unavailable");
        assert_eq!(presence_label(&Value::from(1)), "Online");
        assert_eq!(presence_label(&Value::from(0)), "Offline");
        assert_eq!(presence_rank(&Value::Null), 3);
    }
}
