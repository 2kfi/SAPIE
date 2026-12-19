use crate::service::{self, GameCommand};
use crate::tokens::{
    accent, accent_soft, bg, border, danger, elevated, info, muted, panel, panel_hover,
    secondary, sidebar, success, text_color, warning,
};
use eframe::egui::{self, Align, Color32, FontData, FontFamily, FontId, Layout, RichText, Stroke, Vec2};
use sapie_core::platform::{Platform, SystemPlatform};
use sapie_core::state::{GameRecord, LauncherState};
use serde_json::{json, Value};
use std::fs::File;
use std::path::Path;
use std::sync::mpsc::{self, Receiver, Sender, TryRecvError};
use std::thread;
use std::time::Duration;
use sha2::{Digest, Sha256};

const SIDEBAR_WIDTH: f32 = 176.0;
const CARD_MIN_WIDTH: f32 = 184.0;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Page {
    SignIn,
    Library,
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

impl Page {
    fn title(self) -> &'static str {
        match self {
            Self::SignIn => "Sign in",
            Self::Library => "Library",
            Self::Game => "Game details",
            Self::AddGame => "Add a game",
            Self::Friends => "Friends",
            Self::Requests => "Friend requests",
            Self::Blocked => "Blocked accounts",
            Self::Lobbies => "Lobbies",
            Self::Activity => "Activity",
            Self::Settings => "Settings",
            Self::About => "About SAPIE",
            Self::Logs => "Logs",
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
    Remote {
        page: Page,
        value: Value,
        message: String,
    },
    Detection(Value),
    Update(Option<String>),
}

pub struct SapieApp {
    state: LauncherState,
    page: Page,
    selected_game: Option<String>,
    pending_remove: Option<String>,
    search: String,
    server: String,
    username: String,
    password: String,
    add_path: String,
    add_appid: String,
    detection: Option<Value>,
    social: Option<Value>,
    social_page: Option<Page>,
    friend_name: String,
    game_arguments: String,
    game_preload: String,
    update_channel: String,
    reduced_motion: bool,
    busy: bool,
    busy_label: String,
    offline: bool,
    error: Option<String>,
    notice: Option<String>,
    log_cache: String,
    sender: Sender<Result<WorkResult, String>>,
    receiver: Receiver<Result<WorkResult, String>>,
    _instance_lock: File,
}

impl SapieApp {
    pub fn new(cc: &eframe::CreationContext<'_>, instance_lock: File) -> Self {
        configure_fonts(&cc.egui_ctx);
        configure_style(&cc.egui_ctx);

        let (sender, receiver) = mpsc::channel();
        let (state, initial_error) = match service::load_state() {
            Ok(state) => (state, None),
            Err(error) => (LauncherState::default(), Some(error)),
        };
        let platform = SystemPlatform;
        let has_token = platform
            .keychain()
            .get()
            .ok()
            .flatten()
            .is_some_and(|token| !token.is_empty());
        let authenticated = has_token && state.username.is_some();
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
        cc.egui_ctx.global_style_mut(|style| {
            style.animation_time = if reduced_motion { 0.0 } else { 0.12 };
        });

        Self {
            server: state.server.clone().unwrap_or_default(),
            username: state.username.clone().unwrap_or_default(),
            state,
            page: if authenticated { Page::Library } else { Page::SignIn },
            selected_game: None,
            pending_remove: None,
            search: String::new(),
            password: String::new(),
            add_path: String::new(),
            add_appid: String::new(),
            detection: None,
            social: None,
            social_page: None,
            friend_name: String::new(),
            game_arguments: String::new(),
            game_preload: String::new(),
            update_channel,
            reduced_motion,
            busy: false,
            busy_label: String::new(),
            offline: false,
            error: initial_error,
            notice: None,
            log_cache: service::read_log(),
            sender,
            receiver,
            _instance_lock: instance_lock,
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
        self.notice = None;
        let sender = self.sender.clone();
        let label = label.to_owned();
        service::append_log(&format!("Started: {label}"));
        thread::spawn(move || {
            let _ = sender.send(work());
        });
    }

    fn poll_work(&mut self, ctx: &egui::Context) {
        loop {
            match self.receiver.try_recv() {
                Ok(result) => {
                    self.busy = false;
                    match result {
                        Ok(WorkResult::State { state, message, page }) => {
                            self.state = state;
                            self.server = self.state.server.clone().unwrap_or_default();
                            self.username = self.state.username.clone().unwrap_or_default();
                            if let Some(page) = page {
                                self.page = page;
                            }
                            self.offline = false;
                            self.notice = Some(message.clone());
                            service::append_log(&message);
                        }
                        Ok(WorkResult::Remote { page, value, message }) => {
                            self.social = Some(value);
                            self.social_page = Some(page);
                            self.page = page;
                            self.offline = false;
                            self.notice = if message.is_empty() { None } else { Some(message.clone()) };
                            if !message.is_empty() {
                                service::append_log(&message);
                            }
                        }
                        Ok(WorkResult::Detection(value)) => {
                            self.detection = Some(value);
                            self.notice = Some("Executable inspection completed.".to_owned());
                        }
                        Ok(WorkResult::Update(version)) => {
                            self.notice = Some(match version {
                                Some(version) if !version.is_empty() => {
                                    format!("Update available: {version}. Review the release before installing.")
                                }
                                _ => "No newer version was reported by the update service.".to_owned(),
                            });
                        }
                        Err(error) => {
                            let lower = error.to_ascii_lowercase();
                            self.offline = lower.contains("could not reach")
                                || lower.contains("did not answer")
                                || lower.contains("connection")
                                || lower.contains("unreachable");
                            self.error = Some(error.clone());
                            service::append_log(&format!("Operation failed: {error}"));
                        }
                    }
                }
                Err(TryRecvError::Empty) => break,
                Err(TryRecvError::Disconnected) => {
                    self.busy = false;
                    self.error = Some("The background operation channel closed unexpectedly.".into());
                    break;
                }
            }
        }
        if self.busy {
            ctx.request_repaint_after(Duration::from_millis(120));
        }
    }

    fn navigate(&mut self, page: Page) {
        self.error = None;
        self.notice = None;
        self.page = page;
        if let Some(steam_id) = self.state.steam_id {
            if let Some(path) = page.api_path(steam_id) {
                self.social = None;
                self.social_page = Some(page);
                self.fetch_page(page, path, "");
            }
        }
        if page == Page::Game {
            self.load_selected_game_options();
        }
        if page == Page::Logs {
            self.log_cache = service::read_log();
        }
    }

    fn fetch_page(&mut self, page: Page, path: String, message: &str) {
        let success = message.to_owned();
        self.begin_work("Contacting your SAPIE server", move || {
            let value = service::api_fetch(&path)?;
            Ok(WorkResult::Remote { page, value, message: success })
        });
    }

    fn run_social_action(&mut self, page: Page, method: &'static str, path: String, body: Option<Value>, success: &'static str) {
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
            Ok(WorkResult::Remote { page, value, message: success.to_owned() })
        });
    }

    fn game_action(&mut self, path: String, command: GameCommand, label: &'static str) {
        self.begin_work(label, move || {
            let (state, message) = service::game_command(&path, command)?;
            Ok(WorkResult::State { state, message, page: Some(Page::Game) })
        });
    }

    fn inspect_selected_executable(&mut self) {
        let path = self.add_path.trim().to_owned();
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

    fn load_selected_game_options(&mut self) {
        let Some(path) = self.selected_game.as_ref() else {
            return;
        };
        let Some(record) = self.state.games.get(path) else {
            return;
        };
        self.game_arguments = record.launch_args.join("\n");
        self.game_preload = record.ld_preload.clone().unwrap_or_default();
    }

    fn selected_record(&self) -> Option<GameRecord> {
        self.selected_game
            .as_ref()
            .and_then(|path| self.state.games.get(path))
            .cloned()
    }

    fn draw_sidebar(&mut self, ui: &mut egui::Ui) {
        ui.add_space(8.0);
        ui.horizontal(|ui| {
            ui.add_space(8.0);
            mark(ui, 28.0, sidebar());
            ui.add_space(4.0);
            ui.vertical(|ui| {
                ui.label(RichText::new("SAPIE").strong().size(17.0).color(text_color()));
                ui.label(RichText::new("Your games. Your server.").size(11.0).color(secondary()));
            });
        });
        ui.add_space(16.0);
        ui.separator();

        if self.state.username.is_some() {
            nav_group(ui, "LIBRARY");
            self.nav_button(ui, Page::Library, "▦", "All games");
            self.nav_button(ui, Page::AddGame, "+", "Add a game");

            ui.add_space(12.0);
            nav_group(ui, "SAPIE");
            self.nav_button(ui, Page::Friends, "○", "Friends");
            self.nav_button(ui, Page::Requests, "↗", "Requests");
            self.nav_button(ui, Page::Blocked, "⊘", "Blocked");
            self.nav_button(ui, Page::Lobbies, "◫", "Lobbies");
            self.nav_button(ui, Page::Activity, "⌁", "Activity");

            ui.add_space(12.0);
            nav_group(ui, "SYSTEM");
            self.nav_button(ui, Page::Settings, "⚙", "Settings");
            self.nav_button(ui, Page::Logs, "≡", "Logs");
            self.nav_button(ui, Page::About, "i", "About");
        } else {
            nav_group(ui, "ACCOUNT");
            self.nav_button(ui, Page::SignIn, "↪", "Sign in");
            self.nav_button(ui, Page::About, "i", "About");
        }

        ui.add_space(12.0);
        ui.separator();
        ui.add_space(8.0);
        if self.state.username.is_some() {
            ui.horizontal(|ui| {
                ui.add_space(8.0);
                status_dot(ui, if self.offline { warning() } else { info() });
                ui.vertical(|ui| {
                    ui.label(RichText::new(self.state.persona_name.as_deref().unwrap_or("Signed in")).size(12.0).color(text_color()));
                    ui.label(RichText::new(if self.offline { "Server offline" } else { "Session stored" }).size(10.0).color(secondary()));
                });
            });
        }
    }

    fn nav_button(&mut self, ui: &mut egui::Ui, page: Page, icon: &str, label: &str) {
        let selected = self.page == page;
        let fill = if selected { accent_soft() } else { Color32::TRANSPARENT };
        let foreground = if selected { accent() } else { secondary() };
        let response = ui.add_sized(
            [ui.available_width(), 32.0],
            egui::Button::new(
                RichText::new(format!("{icon}   {label}"))
                    .size(12.5)
                    .color(if selected { text_color() } else { foreground }),
            )
            .fill(fill)
            .stroke(Stroke::NONE),
        );
        if response.clicked() {
            self.navigate(page);
        }
    }

    fn draw_toolbar(&mut self, ui: &mut egui::Ui) {
        ui.horizontal_centered(|ui| {
            ui.label(RichText::new(self.page.title()).size(20.0).strong().color(text_color()));
            ui.add_space(12.0);
            if self.busy {
                ui.spinner();
                ui.label(RichText::new(&self.busy_label).size(11.0).color(secondary()));
            } else if self.offline {
                status_dot(ui, warning());
                ui.label(RichText::new("Offline").size(11.0).color(warning()));
            }
            ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                if self.state.username.is_some() {
                    let name = self.state.persona_name.as_deref().unwrap_or("Account");
                    ui.label(RichText::new(name).size(11.0).color(secondary()));
                    ui.label(RichText::new("●").size(8.0).color(success()));
                } else {
                    ui.label(RichText::new("Not signed in").size(11.0).color(secondary()));
                }
            });
        });
    }

    fn draw_content(&mut self, ui: &mut egui::Ui, ctx: &egui::Context) {
        if self.offline && self.page != Page::SignIn {
            inline_banner(ui, warning(), "Server offline", "Server-backed features are unavailable. Your local library remains available.");
            ui.add_space(8.0);
        }
        if let Some(error) = self.error.clone() {
            inline_banner(ui, danger(), "Operation failed", &error);
            ui.add_space(8.0);
        }
        if let Some(notice) = self.notice.clone() {
            inline_banner(ui, success(), "Status", &notice);
            ui.add_space(8.0);
        }

        match self.page {
            Page::SignIn => self.draw_sign_in(ui),
            Page::Library => self.draw_library(ui),
            Page::Game => self.draw_game(ui),
            Page::AddGame => self.draw_add_game(ui),
            Page::Friends => self.draw_friends(ui),
            Page::Requests => self.draw_requests(ui),
            Page::Blocked => self.draw_blocked(ui),
            Page::Lobbies => self.draw_lobbies(ui),
            Page::Activity => self.draw_activity(ui),
            Page::Settings => self.draw_settings(ui),
            Page::About => self.draw_about(ui),
            Page::Logs => self.draw_logs(ui, ctx),
        }
    }

    fn draw_sign_in(&mut self, ui: &mut egui::Ui) {
        egui::ScrollArea::vertical().show(ui, |ui| {
            ui.add_space(24.0);
            ui.label(RichText::new("Connect your server").size(22.0).strong().color(text_color()));
            ui.add_space(4.0);
            ui.label(RichText::new("Sign in to manage your library and use SAPIE's social features.").size(13.0).color(secondary()));
            ui.add_space(20.0);
            egui::Frame::new()
                .fill(panel())
                .stroke(Stroke::new(1.0, border()))
                .corner_radius(egui::CornerRadius::same(6))
                .inner_margin(egui::Margin::same(16))
                .show(ui, |ui| {
                    ui.set_max_width(460.0);
                    ui.label("Server address");
                    ui.add(egui::TextEdit::singleline(&mut self.server).hint_text("192.168.1.10:8081").desired_width(400.0));
                    ui.add_space(12.0);
                    ui.label("Username");
                    ui.add(egui::TextEdit::singleline(&mut self.username).desired_width(400.0));
                    ui.add_space(12.0);
                    ui.label("Password");
                    ui.add(egui::TextEdit::singleline(&mut self.password).password(true).desired_width(400.0).hint_text("Not saved"));
                    ui.add_space(16.0);
                    ui.horizontal(|ui| {
                        let button = ui.add_enabled(!self.busy, egui::Button::new(RichText::new("Sign in").color(bg())).fill(accent()).min_size(Vec2::new(112.0, 38.0)));
                        if button.clicked() {
                            let server = self.server.clone();
                            let username = self.username.clone();
                            let password = std::mem::take(&mut self.password);
                            self.begin_work("Signing in to your server", move || {
                                let state = service::sign_in(&server, &username, &password)?;
                                Ok(WorkResult::State { state, message: "Signed in. The session token is held in the operating system credential store.".into(), page: Some(Page::Library) })
                            });
                        }
                        ui.label(RichText::new("Your password is used for login only. The session token is stored in the OS keychain.").size(11.0).color(secondary()));
                    });
                });
        });
    }

    fn draw_library(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            ui.label(RichText::new("Your games").size(20.0).strong().color(text_color()));
            ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                if ui.add_enabled(!self.busy, egui::Button::new("+ Add game")).clicked() {
                    self.detection = None;
                    self.add_path.clear();
                    self.add_appid.clear();
                    self.navigate(Page::AddGame);
                }
                ui.add_sized([220.0, 30.0], egui::TextEdit::singleline(&mut self.search).hint_text("Search library"));
            });
        });
        ui.add_space(8.0);

        let mut games: Vec<GameRecord> = self.state.games.values().cloned().collect();
        games.sort_by(|a, b| {
            b.favorite.cmp(&a.favorite)
                .then_with(|| b.last_played.cmp(&a.last_played))
                .then_with(|| game_name(&a.exe_path).to_lowercase().cmp(&game_name(&b.exe_path).to_lowercase()))
        });
        let query = self.search.trim().to_lowercase();
        games.retain(|game| query.is_empty()
            || game_name(&game.exe_path).to_lowercase().contains(&query)
            || game.exe_path.to_lowercase().contains(&query)
            || game.appid.is_some_and(|id| id.to_string().contains(&query)));

        if games.is_empty() {
            empty_state(
                ui,
                if self.state.games.is_empty() { "No games in your library" } else { "No matching games" },
                if self.state.games.is_empty() { "Add an executable you already own. SAPIE will inspect it before installing its library." } else { "Change the search text to see other games." },
            );
            return;
        }

        let available = ui.available_width().max(CARD_MIN_WIDTH);
        let columns = ((available + 14.0) / (CARD_MIN_WIDTH + 14.0)).floor().max(1.0) as usize;
        let card_width = ((available - (columns.saturating_sub(1) as f32 * 14.0)) / columns as f32).max(CARD_MIN_WIDTH);
        for chunk in games.chunks(columns) {
            ui.horizontal_top(|ui| {
                for record in chunk {
                    self.draw_game_card(ui, record, card_width);
                }
            });
            ui.add_space(12.0);
        }
    }

    fn draw_game_card(&mut self, ui: &mut egui::Ui, record: &GameRecord, width: f32) {
        let path = record.exe_path.clone();
        let selected = self.selected_game.as_deref() == Some(path.as_str());
        let installed = record.library.as_deref().is_some_and(|value| Path::new(value).is_file());
        let frame = egui::Frame::new()
            .fill(if selected { accent_soft() } else { panel() })
            .stroke(Stroke::new(1.0, if selected { accent() } else { border() }))
            .corner_radius(egui::CornerRadius::same(6))
            .inner_margin(egui::Margin::same(12));
        frame.show(ui, |ui| {
            ui.set_min_width(width - 24.0);
            ui.set_max_width(width - 24.0);
            let cover_width = ui.available_width().max(1.0);
            let cover_height = cover_width * 1.5;
            let (rect, response) = ui.allocate_exact_size(
                Vec2::new(cover_width, cover_height),
                egui::Sense::click(),
            );
            draw_monogram(ui, rect, record);
            response.widget_info(|| egui::WidgetInfo::labeled(
                egui::Role::Button,
                true,
                format!("Open details for {}", game_name(&record.exe_path)),
            ));
            if response.clicked() {
                self.selected_game = Some(path.clone());
                self.navigate(Page::Game);
            }
            ui.add_space(8.0);
            ui.label(RichText::new(game_name(&record.exe_path)).size(13.0).strong().color(text_color()));
            ui.label(RichText::new(format!("App ID  {}", record.appid.map(|id| id.to_string()).unwrap_or_else(|| "not set".into()))).font(FontId::monospace(11.0)).color(secondary()));
            ui.horizontal(|ui| {
                status_dot(ui, if installed { success() } else { warning() });
                ui.label(RichText::new(if installed { "SAPIE installed" } else if record.configured { "Library missing" } else { "Not installed" }).size(11.0).color(secondary()));
            });
            ui.horizontal(|ui| {
                if ui.add_enabled(!self.busy && record.configured && installed, egui::Button::new("Play").fill(accent()).min_size([62.0, 32.0].into())).clicked() {
                    self.game_action(path.clone(), GameCommand::Play, "Launching game");
                }
                if ui.add_enabled(!self.busy, egui::Button::new("Details").min_size([70.0, 32.0].into())).clicked() {
                    self.selected_game = Some(path.clone());
                    self.navigate(Page::Game);
                }
            });
        });
    }

    fn draw_game(&mut self, ui: &mut egui::Ui) {
        let Some(record) = self.selected_record() else {
            empty_state(ui, "Choose a game", "Select a game from the library to view its details and available actions.");
            if ui.button("Back to library").clicked() {
                self.navigate(Page::Library);
            }
            return;
        };
        let path = record.exe_path.clone();
        let exists = Path::new(&path).is_file();
        let installed = record.library.as_deref().is_some_and(|value| Path::new(value).is_file());
        let backup_exists = record.original_library.as_deref().is_some_and(|value| Path::new(value).is_file());

        egui::ScrollArea::vertical().show(ui, |ui| {
            ui.horizontal(|ui| {
                ui.vertical(|ui| {
                    ui.label(RichText::new(game_name(&record.exe_path)).size(22.0).strong().color(text_color()));
                    ui.label(RichText::new(&record.exe_path).font(FontId::monospace(10.5)).color(secondary()));
                });
                ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                    if ui.add_enabled(!self.busy && exists && record.configured && installed, egui::Button::new("Play").fill(accent()).min_size([104.0, 38.0].into())).clicked() {
                        self.game_action(path.clone(), GameCommand::Play, "Launching game");
                    }
                });
            });
            ui.add_space(16.0);
            if !exists {
                inline_banner(ui, danger(), "Game executable missing", "The saved executable path no longer exists. Remove this record or locate the game again.");
                ui.add_space(12.0);
            }
            if !installed && record.configured {
                inline_banner(ui, warning(), "SAPIE library missing", "The saved library file is missing. Repair the installation or restore the original backup.");
                ui.add_space(12.0);
            }

            section(ui, "Installation");
            key_value(ui, "Architecture", &record.arch, false);
            key_value(ui, "Interface era", &record.era, false);
            key_value(ui, "App ID", &record.appid.map(|id| id.to_string()).unwrap_or_else(|| "Not set".into()), true);
            key_value(ui, "SAPIE library", record.library.as_deref().unwrap_or("Not installed"), true);
            key_value(ui, "Original backup", record.original_library.as_deref().unwrap_or("Not recorded"), true);
            key_value(ui, "Backup present", if backup_exists { "Yes" } else { "No" }, false);
            key_value(ui, "Executable", if exists { "Present" } else { "Missing" }, false);
            ui.add_space(16.0);

            section(ui, "Detected interfaces");
            if record.interfaces.is_empty() {
                ui.label(RichText::new("No interface data was saved for this record.").size(12.0).color(secondary()));
            } else {
                ui.horizontal_wrapped(|ui| {
                    for interface in &record.interfaces {
                        ui.label(RichText::new(interface).font(FontId::monospace(10.5)).color(secondary()));
                    }
                });
            }
            ui.add_space(16.0);

            section(ui, "Launch options");
            ui.label(RichText::new("One argument per line").size(11.0).color(secondary()));
            ui.add(egui::TextEdit::multiline(&mut self.game_arguments).desired_rows(3).desired_width(560.0));
            ui.add_space(8.0);
            ui.label("Linux LD_PRELOAD override");
            ui.add(egui::TextEdit::singleline(&mut self.game_preload).desired_width(560.0).hint_text("Leave empty for the default"));
            if ui.add_enabled(!self.busy, egui::Button::new("Save launch options")).clicked() {
                let args = self.game_arguments.lines().map(str::trim).filter(|line| !line.is_empty()).map(str::to_owned).collect();
                self.game_action(path.clone(), GameCommand::SaveOptions { arguments: args, preload: Some(self.game_preload.clone()) }, "Saving launch options");
            }
            ui.add_space(16.0);

            section(ui, "Library actions");
            ui.horizontal_wrapped(|ui| {
                if ui.add_enabled(!self.busy && record.configured && self.state.server.is_some(), egui::Button::new("Repair library")).clicked() {
                    self.game_action(path.clone(), GameCommand::Repair, "Repairing SAPIE library");
                }
                if ui.add_enabled(!self.busy && backup_exists, egui::Button::new("Restore original")).clicked() {
                    self.game_action(path.clone(), GameCommand::Restore, "Restoring original library");
                }
                if ui.add_enabled(!self.busy, egui::Button::new("Open game folder")).clicked() {
                    open_path(Path::new(&path).parent().unwrap_or(Path::new(".")));
                }
                if ui.add_enabled(!self.busy, egui::Button::new(if record.favorite { "Remove favorite" } else { "Add favorite" })).clicked() {
                    self.game_action(path.clone(), GameCommand::Favorite(!record.favorite), "Updating favorite");
                }
                if ui.add_enabled(!self.busy, egui::Button::new(RichText::new("Remove from library").color(danger()))).clicked() {
                    self.pending_remove = Some(path.clone());
                }
            });
            if self.pending_remove.as_deref() == Some(path.as_str()) {
                ui.add_space(8.0);
                ui.horizontal(|ui| {
                    ui.label(RichText::new("Remove the SAPIE library and restore the backup when available?").color(warning()).size(11.0));
                    if ui.button("Confirm remove").clicked() {
                        self.pending_remove = None;
                        self.game_action(path.clone(), GameCommand::Remove, "Removing game");
                    }
                    if ui.button("Cancel").clicked() {
                        self.pending_remove = None;
                    }
                });
            }
        });
    }

    fn draw_add_game(&mut self, ui: &mut egui::Ui) {
        egui::ScrollArea::vertical().show(ui, |ui| {
            ui.add_space(4.0);
            ui.label(RichText::new("Add a game you already own").size(21.0).strong().color(text_color()));
            ui.label(RichText::new("Choose the executable. SAPIE inspects the original Steam library before making changes.").size(12.0).color(secondary()));
            ui.add_space(16.0);
            section(ui, "Executable");
            ui.horizontal(|ui| {
                ui.add_sized([440.0, 32.0], egui::TextEdit::singleline(&mut self.add_path).hint_text("Path to game executable"));
                if ui.add_enabled(!self.busy, egui::Button::new("Browse…")).clicked() {
                    if let Some(path) = rfd::FileDialog::new().set_title("Choose game executable").pick_file() {
                        self.add_path = path.display().to_string();
                        self.detection = None;
                    }
                }
            });
            ui.horizontal(|ui| {
                if ui.add_enabled(!self.busy && !self.add_path.trim().is_empty(), egui::Button::new("Inspect executable")).clicked() {
                    self.inspect_selected_executable();
                }
                if ui.add_enabled(!self.busy && self.detection.is_some(), egui::Button::new("Clear inspection")).clicked() {
                    self.detection = None;
                }
            });
            if let Some(detected) = self.detection.clone() {
                ui.add_space(16.0);
                section(ui, "Inspection result");
                key_value(ui, "Architecture", detected["arch"].as_str().unwrap_or("unknown"), false);
                key_value(ui, "Interface era", detected["era"].as_str().unwrap_or("unknown"), false);
                key_value(ui, "Original library", detected["original_library"].as_str().unwrap_or("Not detected"), true);
                if let Some(runtime_warning) = detected["warning"].as_str() {
                    inline_banner(ui, warning(), "Runtime note", runtime_warning);
                }
                let interfaces = detected["interfaces"].as_array().cloned().unwrap_or_default();
                key_value(ui, "Interfaces found", &interfaces.len().to_string(), false);
                egui::Frame::new().fill(panel()).corner_radius(egui::CornerRadius::same(6)).inner_margin(egui::Margin::same(12)).show(ui, |ui| {
                    for interface in interfaces {
                        if let Some(interface) = interface.as_str() {
                            ui.label(RichText::new(interface).font(FontId::monospace(10.5)).color(secondary()));
                        }
                    }
                });
                ui.add_space(12.0);
                section(ui, "Steam App ID");
                ui.add_sized([180.0, 32.0], egui::TextEdit::singleline(&mut self.add_appid).hint_text("Required numeric ID"));
                ui.label(RichText::new("Use the game's actual Steam App ID. SAPIE will not guess an ID for an unknown executable.").size(11.0).color(secondary()));
                ui.add_space(16.0);
                let appid = self.add_appid.trim().parse::<u32>().ok().filter(|value| *value > 0);
                if ui.add_enabled(!self.busy && appid.is_some() && self.state.username.is_some(), egui::Button::new("Add to library").fill(accent()).min_size([142.0, 38.0].into())).clicked() {
                    let path = self.add_path.clone();
                    let appid = appid.unwrap_or_default();
                    self.begin_work("Installing SAPIE library and configuring game", move || {
                        let state = service::add_game(&path, appid)?;
                        Ok(WorkResult::State { state, message: "Game added. The original library is backed up and the SAPIE configuration is saved.".into(), page: Some(Page::Library) })
                    });
                }
                if self.state.username.is_none() {
                    ui.label(RichText::new("Sign in before adding a game.").color(warning()).size(11.0));
                }
            } else {
                empty_state(ui, "No executable inspected", "Choose a game executable, then inspect it to see the detected architecture and Steam interfaces.");
            }
        });
    }

    fn draw_friends(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            ui.label(RichText::new("Friends").size(20.0).strong().color(text_color()));
            ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                if ui.add_enabled(!self.busy && !self.friend_name.trim().is_empty(), egui::Button::new("Send request").fill(accent())).clicked() {
                    let username = std::mem::take(&mut self.friend_name);
                    self.run_social_action(Page::Friends, "POST", "/friends/requests".into(), Some(service::request_body_username(&username)), "Friend request sent.");
                }
                ui.add_sized([200.0, 30.0], egui::TextEdit::singleline(&mut self.friend_name).hint_text("Username to add"));
            });
        });
        ui.add_space(8.0);
        let Some(value) = self.social.as_ref().filter(|_| self.social_page == Some(Page::Friends)) else {
            self.remote_loading_or_empty(ui, "Loading friends", "The server has not returned a friend list.");
            return;
        };
        let friends = value["friends"].as_array().cloned().unwrap_or_default();
        if friends.is_empty() {
            empty_state(ui, "No friends yet", "Send a friend request by entering their SAPIE username above.");
            return;
        }
        let mut rows = friends;
        rows.sort_by_key(|friend| presence_rank(&friend["persona_state"]));
        for friend in rows {
            let id = value_string(&friend, &["steam_id", "id"]);
            let name = value_string(&friend, &["persona_name", "username", "steam_id"]);
            let presence = presence_label(&friend["persona_state"]);
            let appid = value_string(&friend, &["appid"]);
            let rich_presence = value_string(&friend, &["rich_presence"]);
            let connect_str = value_string(&friend, &["connect_str"]);
            egui::Frame::new().fill(panel()).stroke(Stroke::new(1.0, border())).corner_radius(egui::CornerRadius::same(6)).inner_margin(egui::Margin::same(12)).show(ui, |ui| {
                ui.horizontal(|ui| {
                    status_dot(ui, presence_color(&presence));
                    ui.vertical(|ui| {
                        ui.label(RichText::new(name).size(13.0).strong().color(text_color()));
                        ui.label(RichText::new(presence).size(10.5).color(secondary()));
                    });
                    ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                        if !appid.is_empty() && appid != "0" {
                            ui.label(RichText::new(format!("App {appid}")).font(FontId::monospace(11.0)).color(secondary()));
                        }
                        if !rich_presence.is_empty() {
                            ui.label(RichText::new(rich_presence).size(10.5).color(secondary()));
                        }
                        if !id.is_empty() && !connect_str.is_empty()
                            && ui.add_enabled(!self.busy, egui::Button::new("Invite")).clicked()
                        {
                            self.run_social_action(
                                Page::Friends,
                                "POST",
                                format!("/friends/{id}/invite"),
                                Some(serde_json::json!({"connect_str": connect_str})),
                                "Lobby invite sent.",
                            );
                        }
                        if !id.is_empty() && ui.add_enabled(!self.busy, egui::Button::new(RichText::new("Block").color(warning()))).clicked() {
                            self.run_social_action(Page::Friends, "POST", format!("/friends/{id}/block"), None, "Account blocked.");
                        }
                        if !id.is_empty() && ui.add_enabled(!self.busy, egui::Button::new(RichText::new("Remove").color(danger()))).clicked() {
                            self.run_social_action(Page::Friends, "DELETE", format!("/friends/{id}"), None, "Friend removed.");
                        }
                    });
                });
                if !connect_str.is_empty() {
                    ui.label(RichText::new(format!("Connect address available: {connect_str}")).font(FontId::monospace(11.0)).color(secondary()));
                }
            });
            ui.add_space(4.0);
        }
    }

    fn draw_requests(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("Friend requests").size(20.0).strong().color(text_color()));
        ui.add_space(8.0);
        let Some(value) = self.social.as_ref().filter(|_| self.social_page == Some(Page::Requests)) else {
            self.remote_loading_or_empty(ui, "Loading requests", "The server has not returned friend requests.");
            return;
        };
        let incoming = value["incoming"].as_array().cloned().unwrap_or_default();
        let outgoing = value["outgoing"].as_array().cloned().unwrap_or_default();
        if incoming.is_empty() && outgoing.is_empty() {
            empty_state(ui, "No pending requests", "Incoming and outgoing friend requests will appear here.");
            return;
        }
        if !incoming.is_empty() {
            section(ui, "Incoming");
            for request in incoming {
                let id = value_string(&request, &["id"]);
                let name = value_string(&request, &["persona_name", "username", "from_steam_id"]);
                let message = value_string(&request, &["message"]);
                self.draw_request_row(ui, &id, &name, &message, true);
            }
        }
        if !outgoing.is_empty() {
            section(ui, "Outgoing");
            for request in outgoing {
                let id = value_string(&request, &["id"]);
                let name = value_string(&request, &["persona_name", "username", "to_steam_id"]);
                let message = value_string(&request, &["message"]);
                self.draw_request_row(ui, &id, &name, &message, false);
            }
        }
    }

    fn draw_request_row(&mut self, ui: &mut egui::Ui, id: &str, name: &str, message: &str, incoming: bool) {
        egui::Frame::new().fill(panel()).stroke(Stroke::new(1.0, border())).corner_radius(egui::CornerRadius::same(6)).inner_margin(egui::Margin::same(12)).show(ui, |ui| {
            ui.horizontal(|ui| {
                ui.vertical(|ui| {
                    ui.label(RichText::new(name).strong().color(text_color()).size(13.0));
                    ui.label(RichText::new(if message.is_empty() { if incoming { "Incoming request" } else { "Outgoing request" } } else { message }).color(secondary()).size(10.5));
                });
                ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                    if !id.is_empty() && incoming {
                        if ui.add_enabled(!self.busy, egui::Button::new("Accept").fill(accent())).clicked() {
                            self.run_social_action(Page::Requests, "POST", format!("/friends/requests/{id}/accept"), None, "Friend request accepted.");
                        }
                        if ui.add_enabled(!self.busy, egui::Button::new("Decline")).clicked() {
                            self.run_social_action(Page::Requests, "POST", format!("/friends/requests/{id}/decline"), None, "Friend request declined.");
                        }
                    } else if !id.is_empty() && ui.add_enabled(!self.busy, egui::Button::new("Cancel")).clicked() {
                        self.run_social_action(Page::Requests, "DELETE", format!("/friends/requests/{id}"), None, "Friend request cancelled.");
                    }
                });
            });
        });
        ui.add_space(4.0);
    }

    fn draw_blocked(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("Blocked accounts").size(20.0).strong().color(text_color()));
        ui.add_space(8.0);
        let Some(value) = self.social.as_ref().filter(|_| self.social_page == Some(Page::Blocked)) else {
            self.remote_loading_or_empty(ui, "Loading blocked accounts", "The server has not returned the blocked list.");
            return;
        };
        let blocked = value["blocked"].as_array().cloned().unwrap_or_default();
        if blocked.is_empty() {
            empty_state(ui, "No blocked accounts", "Accounts you block on this server will appear here.");
            return;
        }
        for account in blocked {
            let id = value_string(&account, &["steam_id", "id"]);
            let name = value_string(&account, &["persona_name", "username", "steam_id"]);
            egui::Frame::new().fill(panel()).stroke(Stroke::new(1.0, border())).corner_radius(egui::CornerRadius::same(6)).inner_margin(egui::Margin::same(12)).show(ui, |ui| {
                ui.horizontal(|ui| {
                    ui.label(RichText::new(name).size(13.0).color(text_color()));
                    ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                        if !id.is_empty() && ui.add_enabled(!self.busy, egui::Button::new("Unblock")).clicked() {
                            self.run_social_action(Page::Blocked, "DELETE", format!("/friends/{id}/block"), None, "Account unblocked.");
                        }
                    });
                });
            });
            ui.add_space(4.0);
        }
    }

    fn draw_lobbies(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("Lobbies").size(20.0).strong().color(text_color()));
        ui.add_space(8.0);
        let Some(value) = self.social.as_ref().filter(|_| self.social_page == Some(Page::Lobbies)) else {
            self.remote_loading_or_empty(ui, "Loading lobbies", "The server has not returned lobby data.");
            return;
        };
        let lobbies = value["lobbies"].as_array().cloned().unwrap_or_default();
        if lobbies.is_empty() {
            empty_state(ui, "No lobbies available", "The server did not return any lobbies. Only existing server lobbies appear here.");
            return;
        }
        for lobby in lobbies {
            let id = value_string(&lobby, &["lobby_id", "id"]);
            let owner = value_string(&lobby, &["owner", "persona_name"]);
            let appid = value_string(&lobby, &["appid"]);
            let limit = value_string(&lobby, &["member_limit"]);
            let members = lobby["members"].as_array().map(|items| items.len().to_string()).unwrap_or_else(|| "Unknown".into());
            let joinable = lobby["joinable"].as_bool().unwrap_or(false);
            let private = lobby["type"].as_i64().is_some_and(|kind| kind != 0);
            egui::Frame::new().fill(panel()).stroke(Stroke::new(1.0, border())).corner_radius(egui::CornerRadius::same(6)).inner_margin(egui::Margin::same(12)).show(ui, |ui| {
                ui.horizontal(|ui| {
                    ui.vertical(|ui| {
                        ui.label(RichText::new(format!("Lobby {id}")).size(13.0).strong().color(text_color()));
                        ui.label(RichText::new(format!("Owner {owner}  ·  App {appid}")).font(FontId::monospace(10.5)).color(secondary()));
                        ui.label(RichText::new(format!("{members} / {limit} members  ·  {}", if private { "Private" } else { "Public" })).size(10.5).color(secondary()));
                    });
                    ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                        if joinable && !id.is_empty() {
                            if ui.add_enabled(!self.busy, egui::Button::new("Join").fill(accent())).clicked() {
                                self.run_social_action(Page::Lobbies, "POST", format!("/lobbies/{id}/join"), None, "Join request sent to the server.");
                            }
                        } else {
                            ui.label(RichText::new("Not joinable").size(11.0).color(secondary()));
                        }
                    });
                });
            });
            ui.add_space(4.0);
        }
    }

    fn draw_activity(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("Account activity").size(20.0).strong().color(text_color()));
        ui.add_space(4.0);
        ui.label(RichText::new("Statistics and achievements stored by your SAPIE server.").size(11.0).color(secondary()));
        ui.add_space(8.0);
        let Some(value) = self.social.as_ref().filter(|_| self.social_page == Some(Page::Activity)).cloned() else {
            self.remote_loading_or_empty(ui, "Loading account activity", "The server has not returned account statistics.");
            return;
        };

        let (stat_count, achievement_count, unlocked_count) = activity_summary(&value);
        let steam_id = value_string(&value, &["steam_id"]);
        if !steam_id.is_empty() {
            ui.label(RichText::new(format!("Steam ID  {steam_id}")).font(FontId::monospace(11.0)).color(secondary()));
            ui.add_space(8.0);
        }
        ui.horizontal(|ui| {
            metric_tile(ui, "Stored stats", &stat_count.to_string());
            metric_tile(ui, "Achievements", &achievement_count.to_string());
            metric_tile(ui, "Unlocked", &unlocked_count.to_string());
        });
        ui.add_space(16.0);

        let stats = value["stats"].as_array().cloned().unwrap_or_default();
        section(ui, "Stored stats");
        if stats.is_empty() {
            ui.label(RichText::new("No stat records have been stored for this account.").size(12.0).color(secondary()));
        } else {
            egui::Frame::new()
                .fill(panel())
                .stroke(Stroke::new(1.0, border()))
                .corner_radius(egui::CornerRadius::same(6))
                .inner_margin(egui::Margin::same(12))
                .show(ui, |ui| {
                    egui::Grid::new("activity-stat-grid")
                        .num_columns(2)
                        .spacing(Vec2::new(18.0, 8.0))
                        .striped(true)
                        .show(ui, |ui| {
                            ui.label(RichText::new("STAT").size(10.0).strong().color(secondary()));
                            ui.label(RichText::new("VALUE (BASE64)").size(10.0).strong().color(secondary()));
                            ui.end_row();
                            for stat in &stats {
                                let name = value_string(stat, &["name"]);
                                let raw_value = value_string(stat, &["value"]);
                                ui.label(RichText::new(if name.is_empty() { "Unnamed stat" } else { &name }).size(11.0).color(text_color()));
                                ui.label(RichText::new(if raw_value.is_empty() { "—" } else { &raw_value }).font(FontId::monospace(10.5)).color(secondary()));
                                ui.end_row();
                            }
                        });
                });
        }

        ui.add_space(16.0);
        section(ui, "Achievements");
        let mut achievements = value["achievements"].as_array().cloned().unwrap_or_default();
        achievements.sort_by(|left, right| {
            value_string(left, &["appid"])
                .cmp(&value_string(right, &["appid"]))
                .then_with(|| value_string(left, &["display_name", "id"]).cmp(&value_string(right, &["display_name", "id"])))
        });
        if achievements.is_empty() {
            empty_state(ui, "No achievements recorded", "The server has not stored any achievements for this account.");
            return;
        }

        let mut current_appid = String::new();
        for achievement in achievements {
            let appid = value_string(&achievement, &["appid"]);
            if appid != current_appid {
                current_appid.clone_from(&appid);
                let app_section = if appid.is_empty() {
                    "Unknown App ID".to_owned()
                } else {
                    format!("App {appid}")
                };
                section(ui, &app_section);
            }

            let achieved = achievement["achieved"].as_bool().unwrap_or(false);
            let hidden = achievement["hidden"].as_bool().unwrap_or(false);
            let title = if hidden && !achieved {
                "Hidden achievement".to_owned()
            } else {
                let display_name = value_string(&achievement, &["display_name", "id"]);
                if display_name.is_empty() { "Unnamed achievement".to_owned() } else { display_name }
            };
            let description = if hidden && !achieved {
                "Details are hidden by the game.".to_owned()
            } else {
                value_string(&achievement, &["description"])
            };

            egui::Frame::new()
                .fill(panel())
                .stroke(Stroke::new(1.0, border()))
                .corner_radius(egui::CornerRadius::same(6))
                .inner_margin(egui::Margin::same(10))
                .show(ui, |ui| {
                    ui.horizontal(|ui| {
                        status_dot(ui, if achieved { success() } else { muted() });
                        ui.vertical(|ui| {
                            ui.label(RichText::new(title).size(12.0).strong().color(text_color()));
                            if !description.is_empty() {
                                ui.label(RichText::new(description).size(11.0).color(secondary()));
                            }
                        });
                        ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                            ui.label(RichText::new(if achieved { "Unlocked" } else { "Locked" }).size(11.0).color(if achieved { success() } else { secondary() }));
                        });
                    });
                });
            ui.add_space(4.0);
        }
    }

    fn draw_settings(&mut self, ui: &mut egui::Ui) {
        egui::ScrollArea::vertical().show(ui, |ui| {
            ui.label(RichText::new("Settings").size(20.0).strong().color(text_color()));
            ui.add_space(8.0);
            section(ui, "Account");
            key_value(ui, "Server", self.state.server.as_deref().unwrap_or("Not configured"), true);
            key_value(ui, "Account", self.state.persona_name.as_deref().or(self.state.username.as_deref()).unwrap_or("Not signed in"), false);
            key_value(ui, "Steam ID", &self.state.steam_id.map(|id| id.to_string()).unwrap_or_else(|| "Not available".into()), true);
            if ui.add_enabled(!self.busy && self.state.username.is_some(), egui::Button::new(RichText::new("Sign out and revoke token").color(danger()))).clicked() {
                self.begin_work("Signing out", move || {
                    let (state, message) = service::sign_out()?;
                    Ok(WorkResult::State { state, message, page: Some(Page::SignIn) })
                });
            }

            ui.add_space(16.0);
            section(ui, "Updates");
            ui.horizontal(|ui| {
                ui.label("Channel");
                egui::ComboBox::from_id_salt("update-channel")
                    .selected_text(&self.update_channel)
                    .show_ui(ui, |ui| {
                        ui.selectable_value(&mut self.update_channel, "stable".into(), "Stable");
                        ui.selectable_value(&mut self.update_channel, "beta".into(), "Beta");
                    });
                if ui.add_enabled(!self.busy, egui::Button::new("Check for updates")).clicked() {
                    let channel = self.update_channel.clone();
                    self.begin_work("Checking update manifest", move || {
                        let version = service::check_updates(&channel)?;
                        Ok(WorkResult::Update(version))
                    });
                }
            });
            ui.add_space(12.0);
            section(ui, "Appearance");
            if ui.checkbox(&mut self.reduced_motion, "Reduced motion").changed() {
                let reduced_motion = self.reduced_motion;
                ui.ctx().global_style_mut(|style| {
                    style.animation_time = if reduced_motion { 0.0 } else { 0.12 };
                });
            }
            ui.label(RichText::new("Disables egui's animated transitions. The launcher does not use looping decorative motion.").size(11.0).color(secondary()));
            if ui.add_enabled(!self.busy, egui::Button::new("Save settings")).clicked() {
                let channel = self.update_channel.clone();
                let motion = self.reduced_motion;
                self.begin_work("Saving settings", move || {
                    let state = service::save_preferences(&channel, motion)?;
                    Ok(WorkResult::State { state, message: "Settings saved.".into(), page: Some(Page::Settings) })
                });
            }
            ui.add_space(16.0);
            section(ui, "Diagnostics");
            ui.horizontal_wrapped(|ui| {
                if ui.button("Open data folder").clicked() {
                    match service::data_folder() {
                        Ok(path) => open_path(Path::new(&path)),
                        Err(error) => self.error = Some(error),
                    }
                }
                if ui.button("View logs").clicked() {
                    self.navigate(Page::Logs);
                }
                if ui.button("Copy diagnostics").clicked() {
                    let state = json!({
                        "version": env!("CARGO_PKG_VERSION"),
                        "os": std::env::consts::OS,
                        "arch": std::env::consts::ARCH,
                        "server": self.state.server,
                        "account": self.state.username,
                        "games": self.state.games.len(),
                        "offline": self.offline
                    });
                    ui.ctx().copy_text(serde_json::to_string_pretty(&state).unwrap_or_default());
                    self.notice = Some("Diagnostics copied. No password or session token is included.".into());
                }
            });
        });
    }

    fn draw_about(&mut self, ui: &mut egui::Ui) {
        ui.add_space(8.0);
        ui.horizontal(|ui| {
            mark(ui, 48.0, bg());
            ui.vertical(|ui| {
                ui.label(RichText::new("SAPIE").size(24.0).strong().color(text_color()));
                ui.label(RichText::new("Your games. Your server.").size(12.0).color(secondary()));
                ui.label(RichText::new("Old Steam games, no Steam client.").size(11.0).color(secondary()));
            });
        });
        ui.add_space(16.0);
        section(ui, "Application");
        key_value(ui, "Version", env!("CARGO_PKG_VERSION"), true);
        key_value(ui, "Operating system", std::env::consts::OS, false);
        key_value(ui, "Architecture", std::env::consts::ARCH, false);
        key_value(ui, "GUI", "Rust / egui / eframe", false);
        key_value(ui, "Core", "SAPIE Rust core", false);
        ui.add_space(16.0);
        section(ui, "Licensing");
        ui.label(RichText::new("SAPIE is distributed under the repository license. Third-party components retain their respective licenses. See the repository LICENSE and notices for details.").size(12.0).color(secondary()));
    }

    fn draw_logs(&mut self, ui: &mut egui::Ui, ctx: &egui::Context) {
        ui.horizontal(|ui| {
            ui.label(RichText::new("Launcher log").size(20.0).strong().color(text_color()));
            ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                if ui.button("Copy log").clicked() {
                    ctx.copy_text(self.log_cache.clone());
                    self.notice = Some("Log copied.".into());
                }
                if ui.button("Refresh").clicked() {
                    self.log_cache = service::read_log();
                }
            });
        });
        ui.add_space(8.0);
        if self.log_cache.trim().is_empty() {
            empty_state(ui, "No log entries", "Launcher operations will be recorded here. Passwords and session tokens are not logged.");
        } else {
            egui::Frame::new().fill(panel()).stroke(Stroke::new(1.0, border())).corner_radius(egui::CornerRadius::same(6)).inner_margin(egui::Margin::same(12)).show(ui, |ui| {
                egui::ScrollArea::vertical().max_height(ui.available_height().max(300.0)).show(ui, |ui| {
                    ui.label(RichText::new(&self.log_cache).font(FontId::monospace(10.5)).color(secondary()));
                });
            });
        }
    }

    fn remote_loading_or_empty(&mut self, ui: &mut egui::Ui, loading: &str, empty: &str) {
        if self.busy {
            ui.add_space(20.0);
            ui.horizontal(|ui| {
                ui.spinner();
                ui.label(RichText::new(loading).color(secondary()).size(12.0));
            });
        } else if let Some(error) = &self.error {
            inline_banner(ui, danger(), "Could not load data", error);
        } else {
            empty_state(ui, "No data loaded", empty);
            if ui.button("Retry").clicked() {
                if let Some(id) = self.state.steam_id {
                    if let Some(path) = self.page.api_path(id) {
                        self.fetch_page(self.page, path, "");
                    }
                }
            }
        }
    }
}

impl eframe::App for SapieApp {
    fn ui(&mut self, ui: &mut egui::Ui, _frame: &mut eframe::Frame) {
        let ctx = ui.ctx().clone();
        self.poll_work(&ctx);

        // egui 0.38 composes panels inside the root Ui.
        egui::Panel::left("sapie-sidebar")
            .resizable(false)
            .exact_size(SIDEBAR_WIDTH)
            .frame(egui::Frame::new().fill(sidebar()).inner_margin(egui::Margin::same(8)))
            .show(ui, |ui| self.draw_sidebar(ui));

        egui::Panel::top("sapie-toolbar")
            .resizable(false)
            .exact_size(48.0)
            .frame(egui::Frame::new().fill(panel()).stroke(Stroke::new(1.0, border())).inner_margin(egui::Margin::symmetric(16, 4)))
            .show(ui, |ui| self.draw_toolbar(ui));

        egui::CentralPanel::default()
            .frame(egui::Frame::new().fill(bg()).inner_margin(egui::Margin::same(16)))
            .show(ui, |ui| self.draw_content(ui, &ctx));
    }
}

fn configure_fonts(ctx: &egui::Context) {
    let mut fonts = egui::FontDefinitions::default();
    fonts.font_data.insert(
        "Manrope".into(),
        FontData::from_static(include_bytes!("../assets/fonts/Manrope.ttf")).into(),
    );
    fonts.font_data.insert(
        "IBM Plex Mono".into(),
        FontData::from_static(include_bytes!("../assets/fonts/IBMPlexMono-Regular.ttf")).into(),
    );
    fonts.families.entry(FontFamily::Proportional).or_default().insert(0, "Manrope".into());
    fonts.families.entry(FontFamily::Monospace).or_default().insert(0, "IBM Plex Mono".into());
    ctx.set_fonts(fonts);
}

fn configure_style(ctx: &egui::Context) {
    let mut style = (*ctx.global_style()).clone();
    style.visuals = egui::Visuals::dark();
    style.visuals.panel_fill = bg();
    style.visuals.window_fill = panel();
    style.visuals.extreme_bg_color = sidebar();
    style.visuals.faint_bg_color = panel_hover();
    style.visuals.override_text_color = Some(text_color());
    style.visuals.selection.bg_fill = accent_soft();
    style.visuals.selection.stroke = Stroke::new(1.0, accent());
    style.visuals.widgets.noninteractive.bg_fill = panel();
    style.visuals.widgets.noninteractive.fg_stroke = Stroke::new(1.0, secondary());
    style.visuals.widgets.inactive.bg_fill = panel();
    style.visuals.widgets.inactive.weak_bg_fill = panel();
    style.visuals.widgets.inactive.fg_stroke = Stroke::new(1.0, secondary());
    style.visuals.widgets.hovered.bg_fill = panel_hover();
    style.visuals.widgets.hovered.fg_stroke = Stroke::new(1.0, text_color());
    style.visuals.widgets.active.bg_fill = accent_soft();
    style.visuals.widgets.active.fg_stroke = Stroke::new(1.0, text_color());
    style.spacing.item_spacing = Vec2::new(12.0, 8.0);
    style.spacing.button_padding = Vec2::new(12.0, 8.0);
    ctx.set_global_style(style);
}

fn nav_group(ui: &mut egui::Ui, label: &str) {
    ui.add_space(8.0);
    ui.horizontal(|ui| {
        ui.add_space(8.0);
        ui.label(RichText::new(label).size(10.0).strong().color(secondary()));
    });
    ui.add_space(4.0);
}

fn mark(ui: &mut egui::Ui, size: f32, surface: Color32) {
    // Provisional G1 candidate A, reproduced from design/icons/mark-directions/candidate-a-nested.svg.
    let (bounds, _) = ui.allocate_exact_size(Vec2::splat(size), egui::Sense::hover());
    let scale = size / 64.0;
    let point = |x: f32, y: f32| {
        egui::pos2(bounds.left() + x * scale, bounds.top() + y * scale)
    };
    let field = egui::Rect::from_min_max(point(4.0, 4.0), point(60.0, 60.0));
    ui.painter().rect_filled(
        field,
        egui::CornerRadius::same((13.0 * scale).round() as u8),
        accent(),
    );

    // The dark bowl and stem are cut-outs; the nested play triangle is the field colour.
    ui.painter().circle_filled(point(32.0, 26.0), 11.0 * scale, surface);
    ui.painter().add(egui::Shape::convex_polygon(
        vec![point(27.0, 31.0), point(37.0, 31.0), point(40.0, 48.0), point(24.0, 48.0)],
        surface,
        Stroke::NONE,
    ));
    ui.painter().add(egui::Shape::convex_polygon(
        vec![point(27.0, 19.0), point(27.0, 33.0), point(40.0, 26.0)],
        accent(),
        Stroke::NONE,
    ));
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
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

fn monogram_colour(index: u8) -> Color32 {
    match index {
        0 => bg(),
        1 => panel(),
        2 => elevated(),
        _ => accent_soft(),
    }
}

fn monogram_point(square: egui::Rect, x: f32, y: f32, degrees: u16) -> egui::Pos2 {
    let scale = square.width() / 64.0;
    let dx = (x - 32.0) * scale;
    let dy = (y - 32.0) * scale;
    let radians = f32::from(degrees).to_radians();
    let (sin, cos) = radians.sin_cos();
    egui::pos2(
        square.center().x + dx * cos - dy * sin,
        square.center().y + dx * sin + dy * cos,
    )
}

fn draw_monogram(ui: &mut egui::Ui, rect: egui::Rect, record: &GameRecord) {
    let Some(spec) = monogram_spec(record.appid) else {
        ui.painter().rect_filled(rect, egui::CornerRadius::same(4), panel());
        ui.painter().rect_stroke(
            rect,
            egui::CornerRadius::same(4),
            Stroke::new(1.0, border()),
            egui::StrokeKind::Inside,
        );
        return;
    };

    let background = monogram_colour(spec.background);
    let shade = monogram_colour(spec.shade);
    ui.painter().rect_filled(rect, egui::CornerRadius::same(4), background);

    // The canonical generator emits a square tile. Keep it undistorted inside the 2:3 cover.
    let side = rect.width().min(rect.height());
    let square = egui::Rect::from_center_size(rect.center(), Vec2::splat(side));
    let point = |x, y| monogram_point(square, x, y, spec.rotation_degrees);
    let painter = ui.painter();

    match spec.motif {
        0 => {
            painter.circle_filled(point(32.0, 30.0), 16.0 * side / 64.0, accent());
            let corners = vec![
                point(42.0, 42.0),
                point(54.0, 42.0),
                point(54.0, 54.0),
                point(42.0, 54.0),
            ];
            painter.add(egui::Shape::convex_polygon(corners, shade, Stroke::NONE));
        }
        1 => {
            let bar = vec![
                point(14.0, 14.0),
                point(26.0, 14.0),
                point(26.0, 50.0),
                point(14.0, 50.0),
            ];
            painter.add(egui::Shape::convex_polygon(bar, accent(), Stroke::NONE));
            painter.circle_filled(point(40.0, 32.0), 12.0 * side / 64.0, accent());
        }
        2 => {
            painter.circle_stroke(
                point(32.0, 32.0),
                17.0 * side / 64.0,
                Stroke::new(6.0 * side / 64.0, accent()),
            );
            painter.circle_filled(point(32.0, 32.0), 5.0 * side / 64.0, shade);
        }
        _ => {
            let triangle = vec![point(22.0, 16.0), point(46.0, 32.0), point(22.0, 48.0)];
            painter.add(egui::Shape::convex_polygon(triangle, accent(), Stroke::NONE));
            painter.circle_filled(point(44.0, 48.0), 5.0 * side / 64.0, shade);
        }
    }

    painter.rect_stroke(
        rect,
        egui::CornerRadius::same(4),
        Stroke::new(1.0, border()),
        egui::StrokeKind::Inside,
    );
}

fn game_name(path: &str) -> String {
    Path::new(path)
        .file_stem()
        .and_then(|name| name.to_str())
        .filter(|name| !name.is_empty())
        .unwrap_or(path)
        .to_owned()
}

fn section(ui: &mut egui::Ui, title: &str) {
    ui.add_space(4.0);
    ui.label(RichText::new(title.to_uppercase()).size(10.0).strong().color(accent()));
    ui.add_space(4.0);
}

fn key_value(ui: &mut egui::Ui, key: &str, value: &str, mono: bool) {
    ui.horizontal(|ui| {
        ui.set_min_width(590.0);
        ui.label(RichText::new(key).size(11.5).color(secondary()));
        ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
            let text = RichText::new(value).size(11.0).color(text_color());
            ui.label(if mono { text.font(FontId::monospace(10.5)) } else { text });
        });
    });
    ui.add(egui::Separator::default().spacing(3.0));
}

fn empty_state(ui: &mut egui::Ui, title: &str, description: &str) {
    ui.add_space(32.0);
    egui::Frame::new()
        .fill(panel())
        .stroke(Stroke::new(1.0, border()))
        .corner_radius(egui::CornerRadius::same(6))
        .inner_margin(egui::Margin::same(16))
        .show(ui, |ui| {
            ui.set_max_width(580.0);
            ui.label(RichText::new(title).size(15.0).strong().color(text_color()));
            ui.add_space(4.0);
            ui.label(RichText::new(description).size(12.0).color(secondary()));
        });
}

fn inline_banner(ui: &mut egui::Ui, tone: Color32, title: &str, message: &str) {
    egui::Frame::new()
        .fill(panel())
        .stroke(Stroke::new(1.0, tone))
        .corner_radius(egui::CornerRadius::same(6))
        .inner_margin(egui::Margin::same(12))
        .show(ui, |ui| {
            ui.horizontal(|ui| {
                ui.colored_label(tone, "●");
                ui.vertical(|ui| {
                    ui.label(RichText::new(title).strong().size(12.0).color(text_color()));
                    ui.label(RichText::new(message).size(11.0).color(secondary()));
                });
            });
        });
}

fn status_dot(ui: &mut egui::Ui, color: Color32) {
    let (rect, _) = ui.allocate_exact_size(Vec2::splat(8.0), egui::Sense::hover());
    ui.painter().circle_filled(rect.center(), 3.0, color);
}

fn activity_summary(value: &Value) -> (usize, usize, usize) {
    let stats = value["stats"].as_array().map_or(0, Vec::len);
    let achievements = value["achievements"].as_array().map_or(&[][..], Vec::as_slice);
    let total = achievements.len();
    let unlocked = achievements
        .iter()
        .filter(|achievement| achievement["achieved"].as_bool().unwrap_or(false))
        .count();
    (stats, total, unlocked)
}

fn metric_tile(ui: &mut egui::Ui, label: &str, value: &str) {
    egui::Frame::new()
        .fill(panel())
        .stroke(Stroke::new(1.0, border()))
        .corner_radius(egui::CornerRadius::same(6))
        .inner_margin(egui::Margin::same(12))
        .show(ui, |ui| {
            ui.set_min_width(118.0);
            ui.label(RichText::new(value).size(20.0).strong().color(text_color()));
            ui.label(RichText::new(label).size(11.0).color(secondary()));
        });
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

fn presence_color(label: &str) -> Color32 {
    match label.to_ascii_lowercase().as_str() {
        "online" | "busy" | "looking to play" | "looking to trade" => success(),
        "away" | "snooze" => warning(),
        "offline" => muted(),
        _ => info(),
    }
}

fn open_path(path: &Path) {
    #[cfg(target_os = "windows")]
    let result = std::process::Command::new("explorer").arg(path).spawn();
    #[cfg(target_os = "linux")]
    let result = std::process::Command::new("xdg-open").arg(path).spawn();
    #[cfg(target_os = "macos")]
    let result = std::process::Command::new("open").arg(path).spawn();
    if let Err(error) = result {
        service::append_log(&format!("Could not open path {}: {error}", path.display()));
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn activity_summary_counts_only_returned_records() {
        let value = json!({
            "stats": [{"name": "wins", "value": "AQAAAA=="}],
            "achievements": [
                {"appid": 440, "id": "first", "achieved": true},
                {"appid": 440, "id": "second", "achieved": false},
                {"appid": 570, "id": "third", "achieved": true}
            ]
        });
        assert_eq!(activity_summary(&value), (1, 3, 2));
        assert_eq!(activity_summary(&Value::Null), (0, 0, 0));
    }

    #[test]
    fn monogram_matches_the_canonical_sha256_appid_recipe() {
        assert_eq!(
            monogram_spec(Some(440010)),
            Some(MonogramSpec {
                background: 2,
                shade: 3,
                motif: 0,
                rotation_degrees: 0,
            })
        );
        assert_eq!(monogram_spec(None), None);
        assert_ne!(monogram_spec(Some(440010)), monogram_spec(Some(440020)));
    }

    #[test]
    fn presence_labels_are_not_inferred_from_missing_data() {
        assert_eq!(presence_label(&Value::Null), "Status unavailable");
        assert_eq!(presence_label(&json!(0)), "Offline");
        assert_eq!(presence_label(&json!(1)), "Online");
    }

    #[test]
    fn stats_page_uses_only_the_authenticated_account_path() {
        assert_eq!(
            Page::Activity.api_path(76561197960265729).as_deref(),
            Some("/users/76561197960265729/stats")
        );
    }

    #[test]
    fn social_pages_map_to_documented_authenticated_routes() {
        assert_eq!(Page::Friends.api_path(42).as_deref(), Some("/friends"));
        assert_eq!(Page::Requests.api_path(42).as_deref(), Some("/friends/requests"));
        assert_eq!(Page::Blocked.api_path(42).as_deref(), Some("/friends/blocked"));
        assert_eq!(Page::Lobbies.api_path(42).as_deref(), Some("/lobbies"));
        assert_eq!(Page::Library.api_path(42), None);
    }

    #[test]
    fn all_launcher_screens_render_without_live_server_data() {
        let (sender, receiver) = mpsc::channel();
        let mut app = SapieApp {
            state: LauncherState::default(),
            page: Page::Library,
            selected_game: None,
            pending_remove: None,
            search: String::new(),
            server: String::new(),
            username: String::new(),
            password: String::new(),
            add_path: String::new(),
            add_appid: String::new(),
            detection: None,
            social: None,
            social_page: None,
            friend_name: String::new(),
            game_arguments: String::new(),
            game_preload: String::new(),
            update_channel: "stable".into(),
            reduced_motion: false,
            busy: false,
            busy_label: String::new(),
            offline: false,
            error: None,
            notice: None,
            log_cache: String::new(),
            sender,
            receiver,
            _instance_lock: std::fs::File::open(std::env::current_exe().unwrap()).unwrap(),
        };
        let context = egui::Context::default();
        let pages = [
            Page::SignIn,
            Page::Library,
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
            app.page = page;
            app.social = None;
            app.social_page = None;
            let mut output = context.run_ui(Default::default(), |ui| {
                let ctx = ui.ctx().clone();
                egui::Panel::left("test-sidebar")
                    .show(ui, |ui| app.draw_sidebar(ui));
                egui::Panel::top("test-toolbar")
                    .show(ui, |ui| app.draw_toolbar(ui));
                egui::CentralPanel::default()
                    .show(ui, |ui| app.draw_content(ui, &ctx));
            });
            // No GPU texture backend is attached to this headless widget test.
            output.textures_delta.clear();
        }
    }
}
