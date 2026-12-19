#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod app;
mod service;
mod tokens;

use eframe::egui;
use fs2::FileExt;
use sapie_core::platform::{Paths, Platform, SystemPlatform};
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

fn main() -> eframe::Result {
    let instance_lock = match acquire_instance_lock() {
        Ok(lock) => lock,
        Err(message) => {
            eprintln!("{message}");
            return Ok(());
        }
    };

    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("SAPIE")
            .with_inner_size([1240.0, 780.0])
            .with_min_inner_size([860.0, 560.0]),
        ..Default::default()
    };

    eframe::run_native(
        "SAPIE",
        options,
        Box::new(move |creation_context| {
            Ok(Box::new(app::SapieApp::new(creation_context, instance_lock)))
        }),
    )
}
