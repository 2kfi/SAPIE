#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod app;
mod service;
mod preview;
mod tokens;

use fs2::FileExt;
use sapie_core::platform::{Platform, SystemPlatform};
use std::fs::{File, OpenOptions};
use std::path::PathBuf;

fn acquire_instance_lock() -> Result<File, String> {
    let platform = SystemPlatform;
    let data_dir = platform.paths().data_dir().map_err(|error| error.to_string())?;
    let lock_path: PathBuf = data_dir.join("launcher-instance.lock");
    let file = OpenOptions::new()
        .create(true)
        .read(true)
        .write(true)
        .truncate(false)
        .open(lock_path)
        .map_err(|error| format!("Could not open the launcher lock: {error}"))?;
    file.try_lock_exclusive()
        .map_err(|_| "SAPIE is already running for this user.".to_owned())?;
    Ok(file)
}

fn main() {
    if std::env::args().any(|argument| argument == "--prefetch-preview-metadata") {
        match preview::prefetch_live_metadata() {
            Ok(count) => {
                println!("Preview metadata prefetch completed for {count} games.");
            }
            Err(error) => {
                eprintln!("Preview metadata prefetch failed: {error}");
                std::process::exit(1);
            }
        }
        return;
    }

    // Snapshot scenes run against disposable fixtures and must not create or hold the
    // normal per-user launcher lock file.
    let preview_mode = std::env::args().any(|argument| argument == "--scene");
    let _instance_lock = if preview_mode {
        None
    } else {
        match acquire_instance_lock() {
            Ok(lock) => Some(lock),
            Err(message) => {
                eprintln!("{message}");
                return;
            }
        }
    };

    // A stable desktop ID lets Wayland compositors match this window to the installed
    // io.github.2kfi.sapie.desktop entry and resolve its application icon.
    rune::set_app_id("io.github.2kfi.sapie");
    #[cfg(target_os = "linux")]
    rune::set_app_icon(include_bytes!("../assets/sapie-app.png").to_vec())
        .expect("failed to set SAPIE Linux window icon");
    #[cfg(target_os = "windows")]
    rune::set_app_icon_resource(1);

    rune::run(app::spec());
}
