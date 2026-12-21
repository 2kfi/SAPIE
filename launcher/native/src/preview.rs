//! Deterministic, populated UI-preview data plus an opt-in live metadata prefetch.
//!
//! CI metadata and artwork caches live only in the OS data directory selected by the caller.
//! Placeholder game files are created under the system temporary directory for UI snapshots.
//! Neither the cache nor preview fixtures are written into a developer's normal profile.

use sapie_core::metadata;
use sapie_core::state::{GameRecord, LauncherState};
use serde_json::{json, Value};
use std::fs;
use std::path::{Path, PathBuf};

#[derive(Clone, Copy)]
struct PreviewGame {
    title: &'static str,
    app_id: u32,
    favorite: bool,
    installed: bool,
    last_played: u64,
}

// A deliberately mixed collection: familiar titles, different eras, niche indies and
// both configured and not-yet-installed records.
const PREVIEW_GAMES: [PreviewGame; 9] = [
    PreviewGame {
        title: "Call of Duty Modern Warfare 3 (2011)",
        app_id: 42680,
        favorite: true,
        installed: true,
        last_played: 1_797_700_000,
    },
    PreviewGame {
        title: "Stardew Valley",
        app_id: 413150,
        favorite: true,
        installed: true,
        last_played: 1_797_200_000,
    },
    PreviewGame {
        title: "Call of Duty (2003)",
        app_id: 2620,
        favorite: false,
        installed: false,
        last_played: 1_796_000_000,
    },
    PreviewGame {
        title: "Just Cause 2",
        app_id: 8190,
        favorite: false,
        installed: true,
        last_played: 1_795_000_000,
    },
    PreviewGame {
        title: "Far Cry 6",
        app_id: 2_369_390,
        favorite: false,
        installed: false,
        last_played: 1_794_500_000,
    },
    PreviewGame {
        title: "Bread & Fred",
        app_id: 1_607_680,
        favorite: false,
        installed: true,
        last_played: 1_794_000_000,
    },
    PreviewGame {
        title: "Hypnospace Outlaw",
        app_id: 844_590,
        favorite: false,
        installed: true,
        last_played: 1_793_500_000,
    },
    PreviewGame {
        title: "Jazzpunk: Director's Cut",
        app_id: 250_260,
        favorite: false,
        installed: false,
        last_played: 1_793_000_000,
    },
    PreviewGame {
        title: "Cruelty Squad",
        app_id: 1_388_770,
        favorite: false,
        installed: true,
        last_played: 1_792_500_000,
    },
];

/// Explicit preview-only cache directory. Snapshot mode never guesses a user profile path.
pub fn metadata_cache_dir() -> Option<PathBuf> {
    let path = PathBuf::from(std::env::var_os("SAPIE_PREVIEW_DATA_DIR")?);
    (!path.as_os_str().is_empty() && path.is_absolute()).then_some(path)
}

/// Build the same repeatable account and game records for native snapshots and CI prefetch.
pub fn seed_state() -> Result<LauncherState, String> {
    let fixtures = std::env::temp_dir().join(format!(
        "sapie-preview-fixtures-{}",
        std::process::id()
    ));
    seed_state_at(&fixtures)
}

fn seed_state_at(data_dir: &Path) -> Result<LauncherState, String> {
    let mut state = LauncherState {
        username: Some("2kfi".to_owned()),
        persona_name: Some("2kfi".to_owned()),
        ..LauncherState::default()
    };

    let fixtures = data_dir.join("preview-fixtures").join("games");
    for game in PREVIEW_GAMES {
        let directory = fixtures.join(game.app_id.to_string());
        fs::create_dir_all(&directory)
            .map_err(|error| format!("Could not create preview fixture directory: {error}"))?;

        let executable = directory.join(format!("{}.exe", safe_filename(game.title)));
        let installed_library = directory.join("steam_api64.dll");
        let original_library = directory.join("steam_api64.dll.sapie-original.bak");

        let executable = executable.to_string_lossy().into_owned();
        let mut record = GameRecord::new(&executable);
        record.appid = Some(game.app_id);
        record.favorite = game.favorite;
        record.last_played = Some(game.last_played);

        if game.installed {
            // These files exist only so the normal library/details UI can render installed-state
            // branches. They are explicitly non-executable placeholders, not game binaries.
            fs::write(&executable, b"SAPIE preview placeholder; never execute")
                .map_err(|error| format!("Could not create preview executable placeholder: {error}"))?;
            fs::write(&installed_library, b"SAPIE preview library placeholder; never load")
                .map_err(|error| format!("Could not create preview library placeholder: {error}"))?;
            fs::write(&original_library, b"SAPIE preview backup placeholder")
                .map_err(|error| format!("Could not create preview backup placeholder: {error}"))?;

            record.arch = "x64".to_owned();
            record.era = "modern".to_owned();
            record.interfaces = vec!["SteamUser019".to_owned(), "SteamClient017".to_owned()];
            record.original_library = Some(original_library.to_string_lossy().into_owned());
            record.library = Some(installed_library.to_string_lossy().into_owned());
            record.configured = true;
        }

        state.games.insert(executable, record);
    }

    Ok(state)
}

fn safe_filename(value: &str) -> String {
    value
        .chars()
        .map(|character| {
            if character.is_ascii_alphanumeric()
                || matches!(character, ' ' | '&' | '(' | ')' | '-' | '_' | '.')
            {
                character
            } else {
                '_'
            }
        })
        .collect()
}

/// Contact the same Steam Storefront and Wikidata providers used by the launcher and warm
/// the normal per-user metadata/artwork cache. This command is intended for disposable CI data.
pub fn prefetch_live_metadata() -> Result<usize, String> {
    let data_dir = metadata_cache_dir().ok_or_else(|| {
        "Set SAPIE_PREVIEW_DATA_DIR to an absolute disposable directory before prefetching preview metadata."
            .to_owned()
    })?;
    fs::create_dir_all(&data_dir)
        .map_err(|error| format!("Could not create the isolated preview metadata directory: {error}"))?;

    let mut with_titles = 0usize;
    let mut results = Vec::with_capacity(PREVIEW_GAMES.len());
    for game in PREVIEW_GAMES {
        let app_id = game.app_id;
        let (metadata, errors) = metadata::refresh_metadata(&data_dir, app_id);
        let title = metadata
            .as_ref()
            .and_then(|value| value.title.as_deref())
            .filter(|value| !value.trim().is_empty())
            .map(str::to_owned);
        let sources = metadata
            .as_ref()
            .map(|value| {
                value
                    .sources
                    .iter()
                    .map(|source| source.provider_id.clone())
                    .collect::<Vec<_>>()
            })
            .unwrap_or_default();
        let artwork_count = metadata
            .as_ref()
            .map_or(0, |value| value.artwork.len());
        let cached_artwork_count = metadata.as_ref().map_or(0, |value| {
            value
                .artwork
                .iter()
                .filter(|asset| {
                    asset
                        .cached_path
                        .as_deref()
                        .is_some_and(|path| Path::new(path).is_file())
                })
                .count()
        });
        let artwork_details = metadata.as_ref().map_or_else(Vec::new, |value| {
            value
                .artwork
                .iter()
                .map(|asset| {
                    let cached_path = asset
                        .cached_path
                        .as_deref()
                        .filter(|path| Path::new(path).is_file());
                    json!({
                        "kind": format!("{:?}", asset.kind).to_ascii_lowercase(),
                        "source_url": asset.source_url,
                        "cached": cached_path.is_some(),
                        "cached_file": cached_path
                            .and_then(|path| Path::new(path).file_name())
                            .and_then(|name| name.to_str())
                    })
                })
                .collect::<Vec<_>>()
        });
        let provider_errors = errors
            .iter()
            .map(|error| {
                json!({
                    "provider": error.provider_id,
                    "message": error.message
                })
            })
            .collect::<Vec<_>>();

        if let Some(title) = title.as_deref() {
            with_titles += 1;
            println!("Live metadata: {} ({app_id}) -> {title}", game.title);
        } else {
            println!(
                "Live metadata: {} ({app_id}) -> no title returned; executable fallback remains visible",
                game.title
            );
        }
        for error in &errors {
            println!("Provider {} for {app_id}: {}", error.provider_id, error.message);
        }

        results.push(json!({
            "seeded_title": game.title,
            "steam_app_id": app_id,
            "provider_title": title,
            "provider_sources": sources,
            "artwork_assets": artwork_count,
            "cached_artwork_files": cached_artwork_count,
            "artwork_details": artwork_details,
            "provider_errors": provider_errors
        }));
    }

    let minimum_titles = (PREVIEW_GAMES.len() * 2).div_ceil(3);
    let report_path = data_dir.join("sapie-preview-metadata-report.json");
    let report = json!({
        "schema_version": 1,
        "metadata_providers": ["steam-storefront", "wikidata"],
        "requested_games": PREVIEW_GAMES.len(),
        "games_with_provider_titles": with_titles,
        "minimum_expected_titles": minimum_titles,
        "games": results
    });
    let report_bytes = serde_json::to_vec_pretty(&report)
        .map_err(|error| format!("Could not serialize preview metadata report: {error}"))?;
    fs::write(&report_path, report_bytes)
        .map_err(|error| format!("Could not write preview metadata report: {error}"))?;

    println!(
        "Live preview metadata: {with_titles}/{} games returned a title from the public providers.",
        PREVIEW_GAMES.len()
    );
    println!("Live preview metadata report: {}", report_path.display());
    if with_titles < minimum_titles {
        return Err(format!(
            "Only {with_titles}/{} preview games returned metadata; expected at least {minimum_titles} live provider results.",
            PREVIEW_GAMES.len()
        ));
    }
    Ok(with_titles)
}

/// Seed response-shaped social data. Presence values match the server contract (1 = online,
/// 0 = offline); the app's preview action adapter mutates this data without making network calls.
pub fn social_state() -> Value {
    json!({
        "friends": [
            {
                "steam_id": "preview-loqman",
                "persona_name": "Loqman",
                "persona_state": 1,
                "appid": 1607680,
                "rich_presence": "Playing Bread & Fred",
                "connect_str": "preview://lobby/bread-and-fred"
            },
            {
                "steam_id": "preview-james",
                "persona_name": "James",
                "persona_state": 0,
                "appid": null,
                "rich_presence": "",
                "connect_str": ""
            }
        ],
        "incoming": [
            {
                "id": "preview-request-sami",
                "persona_name": "Sami",
                "message": "Hey, let's play sometime."
            }
        ],
        "outgoing": [],
        "blocked": [
            {
                "steam_id": "preview-blocked",
                "persona_name": "Offline Test Account",
                "persona_state": 0
            }
        ],
        "lobbies": [
            {
                "lobby_id": "preview-lobby-bread-and-fred",
                "owner": "Loqman",
                "appid": 1607680,
                "member_limit": 4,
                "members": [
                    {"steam_id": "preview-loqman", "persona_name": "Loqman"}
                ],
                "type": 0,
                "joinable": true
            }
        ],
        "invites": []
    })
}

/// Apply friend/lobby actions to the preview's in-memory server response model.
/// This exercises the same UI action paths while making it impossible to contact a real server.
pub fn apply_social_action(
    social: &mut Value,
    method: &str,
    path: &str,
    body: Option<Value>,
) -> Result<(), String> {
    let parts: Vec<&str> = path.split('/').filter(|part| !part.is_empty()).collect();

    if method == "POST" && path == "/friends/requests" {
        let username = body
            .as_ref()
            .and_then(|value| value.get("username"))
            .and_then(Value::as_str)
            .map(str::trim)
            .filter(|value| !value.is_empty())
            .ok_or_else(|| "Enter a username before sending a friend request.".to_owned())?;
        let normalized = username.to_ascii_lowercase();
        let outgoing = social["outgoing"]
            .as_array_mut()
            .ok_or_else(|| "Preview request state is invalid.".to_owned())?;
        if outgoing.iter().any(|request| {
            request["persona_name"]
                .as_str()
                .is_some_and(|name| name.eq_ignore_ascii_case(username))
        }) {
            return Err(format!("A preview request to {username} already exists."));
        }
        outgoing.push(json!({
            "id": format!("preview-request-{}", safe_filename(&normalized)),
            "persona_name": username,
            "message": "Preview request — local simulation"
        }));
        return Ok(());
    }

    if parts.len() >= 2 && parts[0] == "friends" {
        let id = parts[1];
        match (method, parts.get(2).copied()) {
            ("POST", Some("block")) => {
                let friend = take_by_id(social, "friends", id, "steam_id")
                    .ok_or_else(|| "That preview friend no longer exists.".to_owned())?;
                social["blocked"]
                    .as_array_mut()
                    .ok_or_else(|| "Preview blocked-account state is invalid.".to_owned())?
                    .push(friend);
                return Ok(());
            }
            ("DELETE", Some("block")) => {
                take_by_id(social, "blocked", id, "steam_id")
                    .ok_or_else(|| "That preview blocked account no longer exists.".to_owned())?;
                return Ok(());
            }
            ("DELETE", None) => {
                take_by_id(social, "friends", id, "steam_id")
                    .ok_or_else(|| "That preview friend no longer exists.".to_owned())?;
                return Ok(());
            }
            ("POST", Some("invite")) => {
                social["invites"]
                    .as_array_mut()
                    .ok_or_else(|| "Preview invite state is invalid.".to_owned())?
                    .push(json!({
                        "friend_id": id,
                        "connect_str": body
                            .as_ref()
                            .and_then(|value| value.get("connect_str"))
                            .and_then(Value::as_str)
                            .unwrap_or_default(),
                        "sent_by": "2kfi"
                    }));
                return Ok(());
            }
            _ => {}
        }
    }

    if parts.len() >= 3 && parts[0] == "friends" && parts[1] == "requests" {
        let id = parts[2];
        match (method, parts.get(3).copied()) {
            ("POST", Some("accept")) => {
                let request = take_by_id(social, "incoming", id, "id")
                    .ok_or_else(|| "That incoming preview request no longer exists.".to_owned())?;
                let name = request["persona_name"].as_str().unwrap_or("Preview friend");
                social["friends"]
                    .as_array_mut()
                    .ok_or_else(|| "Preview friend state is invalid.".to_owned())?
                    .push(json!({
                        "steam_id": id,
                        "persona_name": name,
                        "persona_state": 0,
                        "appid": null,
                        "rich_presence": "",
                        "connect_str": ""
                    }));
                return Ok(());
            }
            ("POST", Some("decline")) => {
                take_by_id(social, "incoming", id, "id")
                    .ok_or_else(|| "That incoming preview request no longer exists.".to_owned())?;
                return Ok(());
            }
            ("DELETE", None) => {
                take_by_id(social, "outgoing", id, "id")
                    .ok_or_else(|| "That outgoing preview request no longer exists.".to_owned())?;
                return Ok(());
            }
            _ => {}
        }
    }

    if method == "POST" && parts.len() == 3 && parts[0] == "lobbies" && parts[2] == "join" {
        let lobby_id = parts[1];
        let lobby = social["lobbies"]
            .as_array_mut()
            .and_then(|lobbies| {
                lobbies
                    .iter_mut()
                    .find(|lobby| lobby["lobby_id"].as_str() == Some(lobby_id))
            })
            .ok_or_else(|| "That preview lobby no longer exists.".to_owned())?;
        if !lobby["joinable"].as_bool().unwrap_or(false) {
            return Err("That preview lobby is no longer joinable.".to_owned());
        }
        lobby["joinable"] = Value::Bool(false);
        if let Some(members) = lobby["members"].as_array_mut() {
            members.push(json!({"steam_id":"preview-2kfi","persona_name":"2kfi"}));
        }
        return Ok(());
    }

    Err(format!("Unsupported preview action: {method} {path}"))
}

fn take_by_id(social: &mut Value, collection: &str, id: &str, field: &str) -> Option<Value> {
    let values = social.get_mut(collection)?.as_array_mut()?;
    let position = values.iter().position(|item| item[field].as_str() == Some(id))?;
    Some(values.remove(position))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn temp_data_dir(name: &str) -> PathBuf {
        std::env::temp_dir().join(format!(
            "sapie-preview-{}-{name}",
            std::process::id()
        ))
    }

    #[test]
    fn seeded_library_contains_all_requested_titles_and_real_app_ids() {
        let root = temp_data_dir("library");
        let _ = fs::remove_dir_all(&root);
        let state = seed_state_at(&root).unwrap();
        let app_ids: Vec<u32> = state
            .games
            .values()
            .filter_map(|record| record.appid)
            .collect();
        for app_id in [
            42680, 413150, 2620, 8190, 2_369_390, 1_607_680, 844_590, 250_260, 1_388_770,
        ] {
            assert!(app_ids.contains(&app_id), "missing AppID {app_id}");
        }
        assert_eq!(state.games.len(), PREVIEW_GAMES.len());
        assert_eq!(state.username.as_deref(), Some("2kfi"));
        assert_eq!(state.persona_name.as_deref(), Some("2kfi"));
        assert!(state.games.values().any(|record| Path::new(&record.exe_path).is_file()));
        assert!(state.games.values().any(|record| !Path::new(&record.exe_path).is_file()));
        assert!(state.games.values().any(|record| {
            record.configured
                && record.library.as_deref().is_some_and(|path| Path::new(path).is_file())
        }));
        assert!(state.games.values().any(|record| !record.configured && record.library.is_none()));
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn friend_preview_uses_real_online_and_offline_presence_values() {
        let social = social_state();
        let friends = social["friends"].as_array().unwrap();
        assert_eq!(friends.len(), 2);
        assert_eq!(friends[0]["persona_name"], "Loqman");
        assert_eq!(friends[0]["persona_state"], 1);
        assert_eq!(friends[1]["persona_name"], "James");
        assert_eq!(friends[1]["persona_state"], 0);
    }

    #[test]
    fn preview_friend_request_and_acceptance_mutate_the_response_state() {
        let mut social = social_state();
        apply_social_action(
            &mut social,
            "POST",
            "/friends/requests",
            Some(json!({"username":"Taylor"})),
        )
        .unwrap();
        assert_eq!(social["outgoing"].as_array().unwrap().len(), 1);

        apply_social_action(
            &mut social,
            "POST",
            "/friends/requests/preview-request-sami/accept",
            None,
        )
        .unwrap();
        assert!(social["incoming"].as_array().unwrap().is_empty());
        assert_eq!(social["friends"].as_array().unwrap().len(), 3);
    }

    #[test]
    fn preview_invites_and_lobby_join_update_real_action_state() {
        let mut social = social_state();
        apply_social_action(
            &mut social,
            "POST",
            "/friends/preview-loqman/invite",
            Some(json!({"connect_str":"preview://lobby/bread-and-fred"})),
        )
        .unwrap();
        assert_eq!(social["invites"].as_array().unwrap().len(), 1);
        assert_eq!(social["invites"][0]["sent_by"], "2kfi");

        apply_social_action(
            &mut social,
            "POST",
            "/lobbies/preview-lobby-bread-and-fred/join",
            None,
        )
        .unwrap();
        assert_eq!(social["lobbies"][0]["joinable"], false);
        assert_eq!(social["lobbies"][0]["members"].as_array().unwrap().len(), 2);
        assert_eq!(social["lobbies"][0]["members"][1]["persona_name"], "2kfi");
    }

    #[test]
    fn preview_friend_removal_and_outgoing_cancellation_are_applied() {
        let mut social = social_state();
        apply_social_action(
            &mut social,
            "POST",
            "/friends/requests",
            Some(json!({"username":"James"})),
        )
        .unwrap();
        apply_social_action(
            &mut social,
            "DELETE",
            "/friends/requests/preview-request-james",
            None,
        )
        .unwrap();
        assert!(social["outgoing"].as_array().unwrap().is_empty());

        apply_social_action(
            &mut social,
            "DELETE",
            "/friends/preview-james",
            None,
        )
        .unwrap();
        assert_eq!(social["friends"].as_array().unwrap().len(), 1);
    }

    #[test]
    fn preview_block_and_unblock_move_accounts_between_collections() {
        let mut social = social_state();
        apply_social_action(&mut social, "POST", "/friends/preview-loqman/block", None).unwrap();
        assert_eq!(social["friends"].as_array().unwrap().len(), 1);
        assert_eq!(social["blocked"].as_array().unwrap().len(), 2);

        apply_social_action(&mut social, "DELETE", "/friends/preview-loqman/block", None).unwrap();
        assert_eq!(social["blocked"].as_array().unwrap().len(), 1);
    }
}
