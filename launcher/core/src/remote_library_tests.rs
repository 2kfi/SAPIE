use super::*;

fn empty_dependency() -> DependencyExpression {
    DependencyExpression {
        all: Some(Vec::new()),
        ..DependencyExpression::default()
    }
}

fn base_artifact(id: &str, required: bool, dependency: DependencyExpression) -> Artifact {
    Artifact {
        id: id.to_owned(),
        file: format!("{id}.tar.gz"),
        kind: if required { "base_package" } else { "addon" }.to_owned(),
        required_for_game_install: required,
        archive: ArchiveDescriptor {
            format: "tar.gz".into(),
            size_bytes: 10,
            sha256: "a".repeat(64),
            max_size_bytes: Some(MAX_BASE_ARCHIVE_BYTES),
        },
        download: DownloadDefinition {
            priority: 100,
            depends_on: Vec::<DownloadDependency>::new(),
        },
        install: InstallDefinition {
            method: "extract".into(),
            destination: Some(Destination {
                root: "game".into(),
                path: ".".into(),
            }),
            steps: Vec::new(),
            depends_on: dependency,
            write_manifest: format!("manifests/{id}.files.json"),
            overwrite: false,
        },
    }
}

fn metadata_with_required(artifacts: Vec<Artifact>, required: Vec<String>) -> GameMetadata {
    GameMetadata {
        schema_version: SCHEMA_VERSION,
        game_id: "123456".into(),
        game: GameIdentity {
            friendly_name: "Example".into(),
            is_steam_game: false,
            ..GameIdentity::default()
        },
        metadata_sources: Vec::new(),
        compatibility_profiles: Vec::new(),
        metadata_art: MetadataArt::default(),
        installation: Installation {
            game_root: "${GAME_ROOT}".into(),
            required_artifacts: required,
            artifacts,
        },
        execution_policy: serde_json::json!({
            "max_base_artifact_size_bytes": MAX_BASE_ARCHIVE_BYTES,
            "download_dependencies_gate_download_only": true,
            "download_artifacts_without_dependencies_concurrently": true,
            "verify_sha256_before_install": true,
            "parallel_install_requires_disjoint_write_manifests": true,
            "unknown_write_manifests_must_install_serially": true,
            "reject_absolute_archive_paths": true,
            "reject_parent_directory_traversal": true,
            "reject_paths_resolving_outside_install_root": true,
            "reject_dependency_cycles": true
        }),
    }
}

#[test]
fn catalog_preserves_game_ids_as_strings_and_rejects_duplicates() {
    let catalog = LibraryCatalog {
        schema_version: 1,
        library_revision: 1,
        updated_at: "2026-12-20T12:00:00Z".into(),
        games: vec![CatalogGame {
            id: "000042".into(),
            name: "Leading zero game".into(),
            metadata: "000042/metadata.json".into(),
            poster: Some("000042/metadata_art/poster.webp".into()),
        }],
    };
    assert!(validate_catalog(&catalog).is_ok());
    assert_eq!(catalog.games[0].id, "000042");
    let mut duplicate = catalog.clone();
    duplicate.games.push(duplicate.games[0].clone());
    assert!(validate_catalog(&duplicate).is_err());
}

#[test]
fn safe_relative_paths_reject_traversal_and_platform_path_tricks() {
    for value in [
        "../outside",
        "/absolute",
        "C:\\outside",
        "folder\\file",
        "a/../../b",
        "CON",
        "con.txt",
        "NUL",
        "COM1",
        "LPT9",
        "CONIN$",
        "name.",
        "name ",
        "bad<name",
        "folder/aux.log",
        "",
    ] {
        assert!(
            safe_relative(value).is_err(),
            "{value:?} should be rejected"
        );
    }
    assert!(safe_relative("data/bin/game.exe").is_ok());
    assert!(clean_destination(".").unwrap().as_os_str().is_empty());
}

#[test]
fn optional_artifact_failure_does_not_change_required_game_status() {
    let metadata = metadata_with_required(
        vec![
            base_artifact("base", true, empty_dependency()),
            base_artifact("optional-addon", false, empty_dependency()),
        ],
        vec!["base".into()],
    );
    let mut state = PersistedRemoteState {
        schema_version: 1,
        games: BTreeMap::new(),
    };
    let game = state.games.entry("123456".into()).or_default();
    game.artifacts.entry("base".into()).or_default().install = InstallState::Installed;
    game.artifacts
        .entry("optional-addon".into())
        .or_default()
        .install = InstallState::Failed;
    assert_eq!(game_status(&metadata, &state), "installed");
}

#[test]
fn game_status_tracks_required_artifacts_only() {
    let metadata = metadata_with_required(
        vec![
            base_artifact("base-001", true, empty_dependency()),
            base_artifact("base-002", true, empty_dependency()),
            base_artifact("addon", false, empty_dependency()),
        ],
        vec!["base-001".into(), "base-002".into()],
    );
    let mut state = PersistedRemoteState {
        schema_version: 1,
        games: BTreeMap::new(),
    };
    {
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("base-001".into()).or_default().install = InstallState::Installed;
        game.artifacts.entry("addon".into()).or_default().install = InstallState::Failed;
    }
    assert_eq!(game_status(&metadata, &state), "partially_installed");
    {
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("base-002".into()).or_default().install = InstallState::Installed;
    }
    assert_eq!(game_status(&metadata, &state), "installed");
}

#[test]
fn all_any_dependency_evaluation_uses_persisted_artifact_and_game_states() {
    let metadata = metadata_with_required(
        vec![
            base_artifact("base", true, empty_dependency()),
            base_artifact("addon-a", false, empty_dependency()),
            base_artifact("addon-b", false, empty_dependency()),
        ],
        vec!["base".into()],
    );
    let artifact_condition = DependencyExpression {
        predicate_type: Some("artifact".into()),
        artifact_id: Some("addon-a".into()),
        status: Some("installed".into()),
        ..DependencyExpression::default()
    };
    let game_condition = DependencyExpression {
        predicate_type: Some("game".into()),
        game_id: Some("123456".into()),
        status: Some("installed".into()),
        ..DependencyExpression::default()
    };
    let expression = DependencyExpression {
        all: Some(vec![
            game_condition,
            DependencyExpression {
                any: Some(vec![
                    artifact_condition.clone(),
                    DependencyExpression {
                        predicate_type: Some("artifact".into()),
                        artifact_id: Some("addon-b".into()),
                        status: Some("installed".into()),
                        ..DependencyExpression::default()
                    },
                ]),
                ..DependencyExpression::default()
            },
        ]),
        ..DependencyExpression::default()
    };
    let mut state = PersistedRemoteState {
        schema_version: 1,
        games: BTreeMap::new(),
    };
    {
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("base".into()).or_default().install = InstallState::Installed;
        game.artifacts.entry("addon-b".into()).or_default().install = InstallState::Installed;
    }
    assert!(evaluate_dependency(
        &expression,
        "123456",
        &metadata,
        &state
    ));
    {
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("addon-b".into()).or_default().install = InstallState::Failed;
    }
    assert!(!evaluate_dependency(
        &expression,
        "123456",
        &metadata,
        &state
    ));
}

#[test]
fn multi_step_manifest_paths_map_to_the_declared_destinations() {
    let install = InstallDefinition {
        method: "steps".into(),
        destination: None,
        steps: vec![
            InstallStep {
                method: "extract".into(),
                source: "payload/root".into(),
                destination: Destination {
                    root: "game".into(),
                    path: ".".into(),
                },
            },
            InstallStep {
                method: "extract".into(),
                source: "payload/maps".into(),
                destination: Destination {
                    root: "game".into(),
                    path: "zone/maps".into(),
                },
            },
        ],
        depends_on: empty_dependency(),
        write_manifest: "manifests/patch.files.json".into(),
        overwrite: true,
    };
    assert_eq!(
        installation_output_paths(Path::new("payload/root/game.exe"), &install).unwrap(),
        vec![PathBuf::from("game.exe")]
    );
    assert_eq!(
        installation_output_paths(Path::new("payload/maps/map.bin"), &install).unwrap(),
        vec![PathBuf::from("zone/maps/map.bin")]
    );
    assert!(installation_output_paths(Path::new("../escape.bin"), &install).is_err());
    assert!(
        installation_output_paths(Path::new("unmapped/file.bin"), &install)
            .unwrap()
            .is_empty()
    );
}

#[test]
fn optional_install_entrypoint_rejects_required_base_artifacts() {
    let required = base_artifact("base-001", true, empty_dependency());
    let optional = base_artifact("addon-001", false, empty_dependency());

    assert!(ensure_optional_artifact(&required).is_err());
    assert!(ensure_optional_artifact(&optional).is_ok());
}

#[test]
fn multi_step_install_can_copy_one_archive_member_to_multiple_destinations() {
    let temporary = tempfile::tempdir().unwrap();
    let archive_path = temporary.path().join("patch.tar.gz");
    let contents: &[u8] = b"shared patch payload";
    write_test_tar_gz(&archive_path, &[("payload/root/shared.bin", contents)]);

    let mut artifact = base_artifact("patch-001", false, empty_dependency());
    artifact.install = InstallDefinition {
        method: "steps".into(),
        destination: None,
        steps: vec![
            InstallStep {
                method: "extract".into(),
                source: "payload/root".into(),
                destination: Destination {
                    root: "game".into(),
                    path: ".".into(),
                },
            },
            InstallStep {
                method: "extract".into(),
                source: "payload/root".into(),
                destination: Destination {
                    root: "game".into(),
                    path: "zone/maps".into(),
                },
            },
        ],
        depends_on: empty_dependency(),
        write_manifest: "manifests/patch-001.files.json".into(),
        overwrite: true,
    };

    let manifest = manifest_from_verified_archive(&archive_path, &artifact).unwrap();
    assert_eq!(manifest.files.len(), 2);
    assert_eq!(
        manifest.files[0].archive_path,
        Some("payload/root/shared.bin".into())
    );
    assert_eq!(
        manifest.files[1].archive_path,
        Some("payload/root/shared.bin".into())
    );
    validate_file_manifest(&manifest, &artifact).unwrap();

    let install_root = temporary.path().join("game");
    let data_dir = temporary.path().join("data");
    fs::create_dir_all(&install_root).unwrap();
    let staging = extract_archive(
        &archive_path,
        &manifest,
        &artifact,
        &install_root,
        &data_dir,
    )
    .unwrap();

    assert_eq!(
        fs::read(staging.join("files/shared.bin")).unwrap(),
        contents
    );
    assert_eq!(
        fs::read(staging.join("files/zone/maps/shared.bin")).unwrap(),
        contents
    );
}

#[test]
fn atomic_install_copy_works_between_independent_directories() {
    let temp = std::env::temp_dir().join(format!("sapie-atomic-copy-{}", unique_stamp()));
    let source_dir = temp.join("source-volume");
    let destination_dir = temp.join("destination-volume");
    fs::create_dir_all(&source_dir).unwrap();
    fs::create_dir_all(&destination_dir).unwrap();
    let source = source_dir.join("game.bin");
    let destination = destination_dir.join("install/game.bin");
    fs::write(&source, b"verified game file").unwrap();

    copy_file_atomic(&source, &destination).unwrap();
    assert_eq!(fs::read(&destination).unwrap(), b"verified game file");
    assert!(copy_file_atomic(&source, &destination).is_err());

    let _ = fs::remove_dir_all(temp);
}

#[test]
fn interrupted_uncommitted_install_rolls_back_files_and_marks_failed() {
    let temp = std::env::temp_dir().join(format!("sapie-remote-rollback-{}", unique_stamp()));
    let data_dir = temp.join("data");
    let install_root = temp.join("game");
    let stage = remote_root(&data_dir).join("staging").join("base-rollback");
    let target = install_root.join("bin/game.exe");
    let backup = stage.join("backup/bin/game.exe");
    fs::create_dir_all(target.parent().unwrap()).unwrap();
    fs::create_dir_all(backup.parent().unwrap()).unwrap();
    fs::create_dir_all(stage.join("files")).unwrap();
    fs::write(&target, b"new").unwrap();
    fs::write(&backup, b"old").unwrap();
    let journal = InstallJournal {
        game_id: "123456".into(),
        artifact_id: "base".into(),
        install_root: install_root.to_string_lossy().into_owned(),
        staging_root: stage.to_string_lossy().into_owned(),
        committed: false,
        files: vec![JournalFile {
            path: "bin/game.exe".into(),
            had_existing: true,
            backup: backup.to_string_lossy().into_owned(),
        }],
    };
    let journal_path = transactions_dir(&data_dir).join("123456-base.json");
    atomic_write(&journal_path, &serde_json::to_vec(&journal).unwrap()).unwrap();
    let mut state = PersistedRemoteState {
        schema_version: 1,
        games: BTreeMap::new(),
    };
    state.games.entry("123456".into()).or_default().install_root = Some(
        install_root
            .canonicalize()
            .unwrap()
            .to_string_lossy()
            .into_owned(),
    );
    artifact_state_mut(&mut state, "123456", "base").install = InstallState::Installing;
    recover_install_journals(&data_dir, &mut state).unwrap();
    assert_eq!(fs::read(&target).unwrap(), b"old");
    assert_eq!(
        state.games["123456"].artifacts["base"].install,
        InstallState::Failed
    );
    assert!(!journal_path.exists());
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn recovery_rejects_journal_game_roots_and_backups_outside_their_saved_directories() {
    for tamper_game_root in [true, false] {
        let temp = std::env::temp_dir().join(format!(
            "sapie-journal-boundary-{}-{}",
            unique_stamp(),
            tamper_game_root
        ));
        let data_dir = temp.join("data");
        let install_root = temp.join("game");
        let outside_root = temp.join("outside");
        let stage = remote_root(&data_dir).join("staging").join("base-boundary");
        fs::create_dir_all(install_root.join("bin")).unwrap();
        fs::create_dir_all(&outside_root).unwrap();
        fs::create_dir_all(stage.join("backup")).unwrap();
        let in_root_target = install_root.join("bin/game.exe");
        let outside_target = outside_root.join("game.exe");
        fs::write(&in_root_target, b"new").unwrap();
        fs::write(&outside_target, b"outside-original").unwrap();
        let outside_backup = outside_root.join("backup.bin");
        fs::write(&outside_backup, b"outside-backup").unwrap();

        let saved_root = install_root.canonicalize().unwrap();
        let journal_root = if tamper_game_root {
            outside_root.canonicalize().unwrap()
        } else {
            saved_root.clone()
        };
        let backup = if tamper_game_root {
            stage.join("backup/bin/game.exe")
        } else {
            outside_backup.clone()
        };
        let journal = InstallJournal {
            game_id: "123456".into(),
            artifact_id: "base".into(),
            install_root: journal_root.to_string_lossy().into_owned(),
            staging_root: stage.canonicalize().unwrap().to_string_lossy().into_owned(),
            committed: false,
            files: vec![JournalFile {
                path: "bin/game.exe".into(),
                had_existing: true,
                backup: backup.to_string_lossy().into_owned(),
            }],
        };
        let journal_path = transactions_dir(&data_dir).join("123456-base.json");
        atomic_write(&journal_path, &serde_json::to_vec(&journal).unwrap()).unwrap();
        let mut state = PersistedRemoteState {
            schema_version: SCHEMA_VERSION,
            games: BTreeMap::new(),
        };
        state.games.entry("123456".into()).or_default().install_root =
            Some(saved_root.to_string_lossy().into_owned());
        artifact_state_mut(&mut state, "123456", "base").install = InstallState::Installing;

        assert!(
            recover_install_journals(&data_dir, &mut state).is_err(),
            "tampered journal path was accepted (game_root={tamper_game_root})"
        );
        assert_eq!(fs::read(&in_root_target).unwrap(), b"new");
        assert_eq!(fs::read(&outside_target).unwrap(), b"outside-original");
        assert_eq!(fs::read(&outside_backup).unwrap(), b"outside-backup");
        assert!(journal_path.is_file());
        let _ = fs::remove_dir_all(temp);
    }
}

#[test]
fn committed_install_recovery_keeps_files_and_finishes_state() {
    let temp = std::env::temp_dir().join(format!("sapie-remote-commit-{}", unique_stamp()));
    let data_dir = temp.join("data");
    let install_root = temp.join("game");
    let stage = remote_root(&data_dir).join("staging").join("base-commit");
    let target = install_root.join("bin/game.exe");
    fs::create_dir_all(target.parent().unwrap()).unwrap();
    fs::create_dir_all(stage.join("files")).unwrap();
    fs::write(&target, b"verified").unwrap();
    let receipt = InstallReceipt {
        schema_version: 1,
        game_id: "123456".into(),
        artifact_id: "base".into(),
        installed_at: 1,
        files: vec![ReceiptFile {
            path: "bin/game.exe".into(),
            size_bytes: 8,
            sha256: hex_sha256(b"verified"),
        }],
        retained_backup_dir: None,
    };
    let receipt_path = receipts_dir(&data_dir, "123456").join("base.json");
    atomic_write(&receipt_path, &serde_json::to_vec(&receipt).unwrap()).unwrap();
    let journal = InstallJournal {
        game_id: "123456".into(),
        artifact_id: "base".into(),
        install_root: install_root.to_string_lossy().into_owned(),
        staging_root: stage.to_string_lossy().into_owned(),
        committed: true,
        files: vec![JournalFile {
            path: "bin/game.exe".into(),
            had_existing: false,
            backup: stage
                .join("backup/bin/game.exe")
                .to_string_lossy()
                .into_owned(),
        }],
    };
    let journal_path = transactions_dir(&data_dir).join("123456-base.json");
    atomic_write(&journal_path, &serde_json::to_vec(&journal).unwrap()).unwrap();
    let mut state = PersistedRemoteState {
        schema_version: 1,
        games: BTreeMap::new(),
    };
    state.games.entry("123456".into()).or_default().install_root =
        Some(install_root.to_string_lossy().into_owned());
    artifact_state_mut(&mut state, "123456", "base").install = InstallState::Installing;
    recover_install_journals(&data_dir, &mut state).unwrap();
    assert_eq!(fs::read(&target).unwrap(), b"verified");
    assert_eq!(
        state.games["123456"].artifacts["base"].install,
        InstallState::Installed
    );
    assert!(!journal_path.exists());
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn download_dependencies_require_verified_state_not_only_finished_workers() {
    let mut patch = base_artifact("patch", false, empty_dependency());
    patch.download.depends_on = vec![DownloadDependency {
        artifact_id: "base".into(),
        status: "verified".into(),
    }];
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };

    assert!(
        !download_dependencies_verified(&patch, "123456", &state),
        "a missing prerequisite record must not satisfy a download dependency"
    );

    artifact_state_mut(&mut state, "123456", "base").download = DownloadState::Failed;
    assert!(
        !download_dependencies_verified(&patch, "123456", &state),
        "a failed prerequisite must keep its dependent archive blocked"
    );

    artifact_state_mut(&mut state, "123456", "base").download = DownloadState::Downloaded;
    assert!(
        !download_dependencies_verified(&patch, "123456", &state),
        "a downloaded but unverified prerequisite must not satisfy the dependency"
    );

    artifact_state_mut(&mut state, "123456", "base").download = DownloadState::Verified;
    assert!(download_dependencies_verified(&patch, "123456", &state));
}

#[test]
fn download_selection_includes_only_requested_artifacts_and_prerequisites() {
    let mut base = base_artifact("base", true, empty_dependency());
    base.download.depends_on = Vec::new();
    let mut addon = base_artifact("addon-001", false, empty_dependency());
    addon.download.depends_on = vec![DownloadDependency {
        artifact_id: "base".into(),
        status: "verified".into(),
    }];
    let mut patch = base_artifact("patch-001", false, empty_dependency());
    patch.kind = "patch".into();
    patch.download.depends_on = vec![DownloadDependency {
        artifact_id: "addon-001".into(),
        status: "verified".into(),
    }];
    let metadata = metadata_with_required(vec![base, addon, patch], vec!["base".into()]);

    let base_only = download_dependency_closure(&metadata, &["base".into()]).unwrap();
    assert_eq!(base_only, HashSet::from(["base".to_owned()]));

    let patch_selection = download_dependency_closure(&metadata, &["patch-001".into()]).unwrap();
    assert_eq!(
        patch_selection,
        HashSet::from([
            "base".to_owned(),
            "addon-001".to_owned(),
            "patch-001".to_owned(),
        ])
    );
    assert!(download_dependency_closure(&metadata, &["missing".into()]).is_err());
}

#[test]
fn installation_preflight_skips_already_installed_packages_without_cached_archives() {
    let temp =
        std::env::temp_dir().join(format!("sapie-install-preflight-resume-{}", unique_stamp()));
    let payload = b"verified base package bytes";
    let mut artifact = base_artifact("base-001", true, empty_dependency());
    artifact.file = "game-package-001.tar.gz".into();
    artifact.archive.size_bytes = payload.len() as u64;
    artifact.archive.sha256 = hex_sha256(payload);
    let metadata = metadata_with_required(vec![artifact], vec!["base-001".into()]);
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };
    artifact_state_mut(&mut state, "123456", "base-001").install = InstallState::Installed;

    verify_required_artifact_downloads(&metadata, &temp, &state).unwrap();
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn installation_preflight_requires_a_verified_matching_archive() {
    let temp = std::env::temp_dir().join(format!("sapie-install-preflight-{}", unique_stamp()));
    let payload = b"verified base package bytes";
    let mut artifact = base_artifact("base-001", true, empty_dependency());
    artifact.file = "game-package-001.tar.gz".into();
    artifact.archive.size_bytes = payload.len() as u64;
    artifact.archive.sha256 = hex_sha256(payload);
    let metadata = metadata_with_required(vec![artifact], vec!["base-001".into()]);
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };

    assert!(verify_required_artifact_downloads(&metadata, &temp, &state).is_err());

    let path = downloads_dir(&temp, "123456").join("game-package-001.tar.gz");
    fs::create_dir_all(path.parent().unwrap()).unwrap();
    fs::write(&path, payload).unwrap();
    artifact_state_mut(&mut state, "123456", "base-001").download = DownloadState::Downloaded;
    assert!(verify_required_artifact_downloads(&metadata, &temp, &state).is_err());

    artifact_state_mut(&mut state, "123456", "base-001").download = DownloadState::Verified;
    verify_required_artifact_downloads(&metadata, &temp, &state).unwrap();

    fs::write(&path, b"tampered package bytes").unwrap();
    assert!(verify_required_artifact_downloads(&metadata, &temp, &state).is_err());
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn manifests_reject_file_directory_collisions_before_extraction() {
    let artifact = base_artifact("base-001", true, empty_dependency());
    let manifest = ArtifactFileManifest {
        schema_version: SCHEMA_VERSION,
        artifact_id: "base-001".into(),
        files: vec![
            ManifestFile {
                path: "data".into(),
                archive_path: Some("data".into()),
                file_type: "file".into(),
                size_bytes: 1,
                sha256: "a".repeat(64),
                mode: None,
            },
            ManifestFile {
                path: "data/config.ini".into(),
                archive_path: Some("data/config.ini".into()),
                file_type: "file".into(),
                size_bytes: 1,
                sha256: "b".repeat(64),
                mode: None,
            },
        ],
    };

    assert!(
        validate_file_manifest(&manifest, &artifact).is_err(),
        "a file path cannot also be a parent directory of another output"
    );
}

#[test]
fn resume_install_skips_required_artifacts_already_installed() {
    let metadata = metadata_with_required(
        vec![
            base_artifact("base-001", true, empty_dependency()),
            base_artifact("base-002", true, empty_dependency()),
        ],
        vec!["base-001".into(), "base-002".into()],
    );
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };
    artifact_state_mut(&mut state, "123456", "base-001").install = InstallState::Installed;

    assert_eq!(
        pending_required_artifact_ids(&metadata, &state),
        vec!["base-002".to_owned()]
    );

    artifact_state_mut(&mut state, "123456", "base-002").install = InstallState::Installed;
    assert!(pending_required_artifact_ids(&metadata, &state).is_empty());
}

#[test]
fn required_install_order_uses_dependency_readiness_not_metadata_order() {
    let first = base_artifact("base-001", true, empty_dependency());
    let mut second = base_artifact("base-002", true, empty_dependency());
    second.install.depends_on = DependencyExpression {
        all: Some(vec![DependencyExpression {
            predicate_type: Some("artifact".into()),
            artifact_id: Some("base-001".into()),
            status: Some("installed".into()),
            ..DependencyExpression::default()
        }]),
        ..DependencyExpression::default()
    };
    let metadata = metadata_with_required(
        vec![first, second],
        vec!["base-002".into(), "base-001".into()],
    );
    let pending = metadata.installation.required_artifacts.clone();
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };

    assert_eq!(
        eligible_required_artifact_ids(&pending, &metadata, &state),
        vec!["base-001".to_owned()],
        "base-001 must be selected before base-002 despite metadata list order"
    );

    artifact_state_mut(&mut state, "123456", "base-001").install = InstallState::Installed;
    assert_eq!(
        eligible_required_artifact_ids(&pending, &metadata, &state),
        vec!["base-002".to_owned()],
        "base-002 must become eligible once base-001 is installed"
    );
}

#[test]
fn download_dependencies_can_reference_later_declared_artifacts() {
    let mut earlier = base_artifact("optional-addon", false, empty_dependency());
    earlier.download.depends_on = vec![DownloadDependency {
        artifact_id: "later-base".into(),
        status: "verified".into(),
    }];
    let later = base_artifact("later-base", true, empty_dependency());
    let metadata = metadata_with_required(vec![earlier, later], vec!["later-base".into()]);

    assert!(
        validate_metadata(&metadata, "123456").is_ok(),
        "download dependency references must not depend on metadata array order"
    );
}

#[test]
fn metadata_rejects_invalid_game_root_description_and_execution_policy() {
    let metadata = || {
        metadata_with_required(
            vec![base_artifact("base", true, empty_dependency())],
            vec!["base".into()],
        )
    };

    let mut wrong_root = metadata();
    wrong_root.installation.game_root = "./game".into();
    assert!(validate_metadata(&wrong_root, "123456").is_err());

    let mut incomplete_policy = metadata();
    incomplete_policy.execution_policy["reject_dependency_cycles"] = serde_json::Value::Bool(false);
    assert!(validate_metadata(&incomplete_policy, "123456").is_err());

    let mut missing_description = metadata();
    missing_description.game.description_path = Some("metadata_art/description.md".into());
    assert!(validate_metadata(&missing_description, "123456").is_err());
}

#[test]
fn metadata_rejects_invalid_download_dependency_statuses_and_cycles() {
    let base = base_artifact("base", true, empty_dependency());
    let mut invalid_status = base_artifact("addon", false, empty_dependency());
    invalid_status.download.depends_on = vec![DownloadDependency {
        artifact_id: "base".into(),
        status: "installed".into(),
    }];
    let metadata = metadata_with_required(vec![base.clone(), invalid_status], vec!["base".into()]);
    assert!(validate_metadata(&metadata, "123456").is_err());

    let mut cyclic_base = base_artifact("base", true, empty_dependency());
    let mut cyclic_addon = base_artifact("addon", false, empty_dependency());
    cyclic_base.download.depends_on = vec![DownloadDependency {
        artifact_id: "addon".into(),
        status: "verified".into(),
    }];
    cyclic_addon.download.depends_on = vec![DownloadDependency {
        artifact_id: "base".into(),
        status: "verified".into(),
    }];
    let cyclic = metadata_with_required(vec![cyclic_base, cyclic_addon], vec!["base".into()]);
    assert!(validate_metadata(&cyclic, "123456").is_err());
}

#[test]
fn saved_install_root_round_trips_and_rejects_symlink_replacement() {
    let temp = std::env::temp_dir().join(format!("sapie-install-root-{}", unique_stamp()));
    let root = temp.join("selected-game-folder");
    fs::create_dir_all(&root).unwrap();
    let canonical_root = root.canonicalize().unwrap();

    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };
    state.games.entry("123456".into()).or_default().install_root =
        Some(canonical_root.to_string_lossy().into_owned());
    save_state(&temp, &state).unwrap();

    assert_eq!(
        saved_install_root("123456", &temp).unwrap(),
        Some(canonical_root.clone())
    );

    #[cfg(unix)]
    {
        let outside = temp.join("outside");
        fs::create_dir_all(&outside).unwrap();
        let moved = temp.join("original-game-folder");
        fs::rename(&root, &moved).unwrap();
        std::os::unix::fs::symlink(&outside, &root).unwrap();
        assert!(saved_install_root("123456", &temp).is_err());
        fs::remove_file(&root).unwrap();
    }
    #[cfg(not(unix))]
    {
        fs::remove_dir_all(&root).unwrap();
    }
    assert_eq!(saved_install_root("123456", &temp).unwrap(), None);

    let _ = fs::remove_dir_all(temp);
}

#[test]
fn artifact_progress_preserves_live_download_state_and_byte_counts() {
    let temp = std::env::temp_dir().join(format!("sapie-progress-{}", unique_stamp()));
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };
    let record = artifact_state_mut(&mut state, "123456", "base-001");
    record.download = DownloadState::Downloading;
    record.install = InstallState::Blocked;
    record.downloaded_bytes = 8 * 1024 * 1024;
    record.total_size_bytes = 32 * 1024 * 1024;
    save_state(&temp, &state).unwrap();

    let progress = artifact_progress(&temp, "123456").unwrap();
    assert_eq!(progress.len(), 1);
    assert_eq!(progress[0].artifact_id, "base-001");
    assert_eq!(progress[0].download_state, DownloadState::Downloading);
    assert_eq!(progress[0].downloaded_bytes, 8 * 1024 * 1024);
    assert_eq!(progress[0].total_size_bytes, 32 * 1024 * 1024);

    let persisted: PersistedRemoteState =
        read_json(&state_path(&temp), MAX_METADATA_BYTES).unwrap();
    assert_eq!(
        persisted.games["123456"].artifacts["base-001"].download,
        DownloadState::Downloading
    );
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn all_artifact_progress_groups_persisted_packages_by_game() {
    let temp = std::env::temp_dir().join(format!("sapie-progress-overview-{}", unique_stamp()));
    let mut state = PersistedRemoteState {
        schema_version: SCHEMA_VERSION,
        games: BTreeMap::new(),
    };

    let first = artifact_state_mut(&mut state, "123456", "base-001");
    first.download = DownloadState::Verified;
    first.install = InstallState::Installed;
    first.downloaded_bytes = 32 * 1024 * 1024;
    first.total_size_bytes = 32 * 1024 * 1024;

    let second = artifact_state_mut(&mut state, "654321", "base-001");
    second.download = DownloadState::Downloading;
    second.downloaded_bytes = 8 * 1024 * 1024;
    second.total_size_bytes = 64 * 1024 * 1024;

    save_state(&temp, &state).unwrap();

    let overview = all_artifact_progress(&temp).unwrap();
    assert_eq!(overview.len(), 2);
    assert_eq!(overview[0].game_id, "123456");
    assert_eq!(overview[0].artifacts.len(), 1);
    assert_eq!(
        overview[0].artifacts[0].download_state,
        DownloadState::Verified
    );
    assert_eq!(
        overview[0].artifacts[0].install_state,
        InstallState::Installed
    );
    assert_eq!(overview[1].game_id, "654321");
    assert_eq!(
        overview[1].artifacts[0].download_state,
        DownloadState::Downloading
    );
    assert_eq!(overview[1].artifacts[0].downloaded_bytes, 8 * 1024 * 1024);

    let _ = fs::remove_dir_all(temp);
}

#[test]
fn download_worker_reports_downloading_downloaded_and_verifying_states() {
    use std::net::TcpListener;

    let payload = b"independently downloadable archive bytes";
    let digest = hex_sha256(payload);
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let address = listener.local_addr().unwrap();
    let server = std::thread::spawn(move || {
        let (mut stream, _) = listener.accept().unwrap();
        let mut request = Vec::new();
        let mut buffer = [0u8; 1024];
        while !request.windows(4).any(|window| window == b"\r\n\r\n") {
            let count = stream.read(&mut buffer).unwrap();
            if count == 0 {
                break;
            }
            request.extend_from_slice(&buffer[..count]);
        }
        let header = format!(
            "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nLast-Modified: Sun, 20 Dec 2026 12:00:00 GMT\r\nConnection: close\r\n\r\n",
            payload.len()
        );
        stream.write_all(header.as_bytes()).unwrap();
        stream.write_all(payload).unwrap();
    });

    let temp = std::env::temp_dir().join(format!("sapie-download-{}", unique_stamp()));
    let mut artifact = base_artifact("base-001", true, empty_dependency());
    artifact.file = "game-package-001.tar.gz".into();
    artifact.archive.size_bytes = payload.len() as u64;
    artifact.archive.sha256 = digest.clone();

    let (sender, receiver) = mpsc::channel();
    let (size, hash) = download_one(
        &format!("http://{address}"),
        "123456",
        &artifact,
        &temp,
        &sender,
    )
    .unwrap();
    drop(sender);
    server.join().unwrap();

    assert_eq!(size, payload.len() as u64);
    assert_eq!(hash, digest);
    let states = receiver
        .try_iter()
        .filter_map(|event| match event {
            DownloadEvent::Progress { state, .. } => Some(state),
            DownloadEvent::Finished { .. } => None,
        })
        .collect::<Vec<_>>();
    assert!(states.contains(&DownloadState::Downloading));
    assert!(states.contains(&DownloadState::Downloaded));
    assert!(states.contains(&DownloadState::Verifying));
    assert!(downloads_dir(&temp, "123456")
        .join(&artifact.file)
        .is_file());
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn required_download_action_fetches_and_verifies_required_packages() {
    use std::net::TcpListener;

    let payload = b"required package content";
    let mut artifact = base_artifact("base-001", true, empty_dependency());
    artifact.file = "game-package-001.tar.gz".into();
    artifact.archive.size_bytes = payload.len() as u64;
    artifact.archive.sha256 = hex_sha256(payload);
    let metadata = metadata_with_required(vec![artifact], vec!["base-001".into()]);
    let metadata_bytes = serde_json::to_vec(&metadata).unwrap();
    let catalog = LibraryCatalog {
        schema_version: SCHEMA_VERSION,
        library_revision: 1,
        updated_at: "2026-12-20T20:00:00Z".into(),
        games: vec![CatalogGame {
            id: "123456".into(),
            name: "Example".into(),
            metadata: "123456/metadata.json".into(),
            poster: None,
        }],
    };
    let catalog_bytes = serde_json::to_vec(&catalog).unwrap();

    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let address = listener.local_addr().unwrap();
    let server = std::thread::spawn(move || {
        for _ in 0..3 {
            let (mut stream, _) = listener.accept().unwrap();
            let mut request = Vec::new();
            let mut buffer = [0u8; 1024];
            while !request.windows(4).any(|window| window == b"\r\n\r\n") {
                let count = stream.read(&mut buffer).unwrap();
                if count == 0 {
                    break;
                }
                request.extend_from_slice(&buffer[..count]);
            }
            let path = String::from_utf8_lossy(&request)
                .split_whitespace()
                .nth(1)
                .unwrap_or_default()
                .to_owned();
            let body = if path.ends_with("/library.json") {
                catalog_bytes.as_slice()
            } else if path.ends_with("/metadata.json") {
                metadata_bytes.as_slice()
            } else {
                payload.as_slice()
            };
            let header = format!(
                "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                body.len()
            );
            stream.write_all(header.as_bytes()).unwrap();
            stream.write_all(body).unwrap();
        }
    });

    let temp = std::env::temp_dir().join(format!("sapie-required-download-{}", unique_stamp()));
    let progress =
        download_required_artifacts(&format!("http://{address}"), "123456", &temp).unwrap();
    server.join().unwrap();

    assert_eq!(progress.len(), 1);
    assert_eq!(progress[0].download_state, DownloadState::Verified);
    assert_eq!(
        fs::read(downloads_dir(&temp, "123456").join("game-package-001.tar.gz")).unwrap(),
        payload
    );
    let _ = fs::remove_dir_all(temp);
}

fn test_install_plan(artifact_id: &str, paths: &[&str]) -> InstallPlan {
    InstallPlan {
        manifest: ArtifactFileManifest {
            schema_version: 1,
            artifact_id: artifact_id.to_owned(),
            files: paths
                .iter()
                .map(|path| ManifestFile {
                    path: (*path).to_owned(),
                    archive_path: Some((*path).to_owned()),
                    file_type: "file".to_owned(),
                    size_bytes: 1,
                    sha256: "a".repeat(64),
                    mode: None,
                })
                .collect(),
        },
        manifest_known: true,
        archive_path: PathBuf::from(format!("{artifact_id}.tar.gz")),
        size_bytes: 1,
        sha256: "b".repeat(64),
    }
}

#[test]
fn missing_remote_manifest_is_synthesized_and_kept_sequential() {
    use flate2::write::GzEncoder;
    use flate2::Compression;
    use std::net::TcpListener;

    let temp = std::env::temp_dir().join(format!("sapie-missing-manifest-{}", unique_stamp()));
    let download_root = downloads_dir(&temp, "123456");
    fs::create_dir_all(&download_root).unwrap();
    let archive_path = download_root.join("game-package-001.tar.gz");
    let payload = b"manifest fallback payload";
    let encoder = GzEncoder::new(File::create(&archive_path).unwrap(), Compression::default());
    let mut builder = tar::Builder::new(encoder);
    let mut header = tar::Header::new_gnu();
    header.set_size(payload.len() as u64);
    header.set_mode(0o644);
    header.set_cksum();
    builder
        .append_data(&mut header, "data/file.bin", payload.as_slice())
        .unwrap();
    builder.into_inner().unwrap().finish().unwrap();

    let (archive_size, archive_hash) = hash_file(&archive_path).unwrap();
    let mut artifact = base_artifact("base-001", true, empty_dependency());
    artifact.file = "game-package-001.tar.gz".into();
    artifact.archive.size_bytes = archive_size;
    artifact.archive.sha256 = archive_hash;
    let metadata = metadata_with_required(vec![artifact.clone()], vec!["base-001".into()]);

    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let address = listener.local_addr().unwrap();
    let server = std::thread::spawn(move || {
        let (mut stream, _) = listener.accept().unwrap();
        let mut request = Vec::new();
        let mut buffer = [0u8; 1024];
        while !request.windows(4).any(|window| window == b"\r\n\r\n") {
            let count = stream.read(&mut buffer).unwrap();
            if count == 0 {
                break;
            }
            request.extend_from_slice(&buffer[..count]);
        }
        stream
            .write_all(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n")
            .unwrap();
    });

    let plan =
        load_install_plan(&format!("http://{address}"), &metadata, &artifact, &temp).unwrap();
    server.join().unwrap();

    assert!(!plan.manifest_known);
    assert_eq!(plan.manifest.files.len(), 1);
    assert_eq!(plan.manifest.files[0].path, "data/file.bin");
    assert_eq!(plan.manifest.files[0].size_bytes, payload.len() as u64);
    assert_eq!(
        plan.manifest.files[0].sha256,
        format!("{:x}", Sha256::digest(payload))
    );
    let other = test_install_plan("base-002", &["main/maps.iwd"]);
    assert_eq!(
        select_parallel_install_batch(&[plan, other], 4),
        vec![0],
        "a synthesized manifest must force its artifact to install alone"
    );

    let _ = fs::remove_dir_all(temp);
}

#[test]
fn unknown_write_manifests_force_single_item_install_batches() {
    let known_before = test_install_plan("base-a", &["bin/game.exe"]);
    let mut unknown = test_install_plan("base-b", &["data/one.bin"]);
    unknown.manifest_known = false;
    let known_after = test_install_plan("base-c", &["data/two.bin"]);
    let plans = vec![known_before, unknown, known_after];

    assert_eq!(
        select_parallel_install_batch(&plans, 4),
        vec![0],
        "a known manifest batch must stop before an unknown manifest"
    );
    assert_eq!(
        select_parallel_install_batch(&plans[1..], 4),
        vec![0],
        "an artifact without a server manifest must install alone"
    );
    assert_eq!(
        select_parallel_install_batch(&plans[2..], 4),
        vec![0],
        "known manifests may be scheduled after the sequential fallback"
    );
}

#[test]
fn parallel_install_batches_only_disjoint_write_manifests() {
    let plans = vec![
        test_install_plan("base-001", &["bin/game.exe", "main/shared.iwd"]),
        test_install_plan("base-002", &["main/maps.iwd"]),
        test_install_plan("base-003", &["data/maps/map01.iwd"]),
        test_install_plan("base-004", &["BIN/GAME.EXE"]),
        test_install_plan("base-005", &["data"]),
    ];
    let batch = select_parallel_install_batch(&plans, 4);
    assert_eq!(batch, vec![0, 1, 2]);
}

#[test]
fn parallel_install_scheduler_normalizes_equivalent_manifest_paths() {
    let plans = vec![
        test_install_plan("base-a", &["data//maps/map.bin"]),
        test_install_plan("base-b", &["data/maps/map.bin"]),
    ];
    assert_eq!(
        select_parallel_install_batch(&plans, 4),
        vec![0],
        "equivalent normalized paths must never share a parallel batch"
    );
}

fn write_test_tar_gz(path: &Path, files: &[(&str, &[u8])]) {
    let output = File::create(path).unwrap();
    let encoder = flate2::write::GzEncoder::new(output, flate2::Compression::default());
    let mut builder = tar::Builder::new(encoder);
    for (name, contents) in files {
        let mut header = tar::Header::new_gnu();
        header.set_size(contents.len() as u64);
        header.set_mode(0o644);
        header.set_cksum();
        builder.append_data(&mut header, *name, *contents).unwrap();
    }
    let encoder = builder.into_inner().unwrap();
    encoder.finish().unwrap();
}

#[test]
fn disjoint_artifacts_extract_concurrently_into_separate_staging_roots() {
    let temp = std::env::temp_dir().join(format!("sapie-parallel-extract-{}", unique_stamp()));
    let data_dir = temp.join("data");
    let install_root = temp.join("game");
    let archive_a = temp.join("base-a.tar.gz");
    let archive_b = temp.join("base-b.tar.gz");
    fs::create_dir_all(&data_dir).unwrap();
    fs::create_dir_all(&install_root).unwrap();
    write_test_tar_gz(&archive_a, &[("bin/game.exe", b"first")]);
    write_test_tar_gz(&archive_b, &[("data/map.bin", b"second")]);

    let artifact_a = base_artifact("base-a", true, empty_dependency());
    let artifact_b = base_artifact("base-b", true, empty_dependency());
    let plan_a = InstallPlan {
        manifest: ArtifactFileManifest {
            schema_version: 1,
            artifact_id: "base-a".into(),
            files: vec![ManifestFile {
                path: "bin/game.exe".into(),
                archive_path: Some("bin/game.exe".into()),
                file_type: "file".into(),
                size_bytes: 5,
                sha256: hex_sha256(b"first"),
                mode: Some(0o644),
            }],
        },
        manifest_known: true,
        archive_path: archive_a,
        size_bytes: 1,
        sha256: "a".repeat(64),
    };
    let plan_b = InstallPlan {
        manifest: ArtifactFileManifest {
            schema_version: 1,
            artifact_id: "base-b".into(),
            files: vec![ManifestFile {
                path: "data/map.bin".into(),
                archive_path: Some("data/map.bin".into()),
                file_type: "file".into(),
                size_bytes: 6,
                sha256: hex_sha256(b"second"),
                mode: Some(0o644),
            }],
        },
        manifest_known: true,
        archive_path: archive_b,
        size_bytes: 1,
        sha256: "b".repeat(64),
    };
    let plans = vec![(artifact_a, plan_a), (artifact_b, plan_b)];

    let results = extract_install_batch(&plans, &install_root, &data_dir);
    assert_eq!(results.len(), 2);
    for (artifact_id, _, result) in results {
        let stage = result.unwrap();
        let (relative, expected) = if artifact_id == "base-a" {
            ("bin/game.exe", b"first".as_slice())
        } else {
            ("data/map.bin", b"second".as_slice())
        };
        assert_eq!(
            fs::read(stage.join("files").join(relative)).unwrap(),
            expected
        );
        let _ = fs::remove_dir_all(stage);
    }
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn output_path_conflicts_include_duplicates_and_parent_child_collisions() {
    assert!(paths_conflict("bin/game.exe", "bin/game.exe"));
    assert!(paths_conflict("data", "data/maps/map01.iwd"));
    assert!(paths_conflict("data/maps", "data/maps"));
    assert!(!paths_conflict(
        "data/maps/map01.iwd",
        "data/maps/map02.iwd"
    ));
    assert!(!paths_conflict("bin/game.exe", "bin/game.dat"));
}

#[test]
fn dependency_cycles_are_rejected() {
    let mut graph = HashMap::new();
    graph.insert("base-a".into(), vec!["base-b".into()]);
    graph.insert("base-b".into(), vec!["base-a".into()]);
    assert!(detect_cycles(&graph).is_err());
    let mut acyclic = HashMap::new();
    acyclic.insert("patch".into(), vec!["addon".into()]);
    acyclic.insert("addon".into(), vec!["base".into()]);
    acyclic.insert("base".into(), Vec::new());
    assert!(detect_cycles(&acyclic).is_ok());
}

fn add_uninstall_receipt(
    data_dir: &Path,
    install_root: &Path,
    artifact_id: &str,
    installed: &[u8],
    backup: Option<&[u8]>,
    installed_at: u64,
) {
    fs::create_dir_all(install_root.join("bin")).unwrap();
    fs::write(install_root.join("bin/game.exe"), installed).unwrap();

    let backup_root = backup.map(|bytes| {
        let stage = remote_root(data_dir)
            .join("staging")
            .join(format!("123456-{artifact_id}"));
        let backup_root = stage.join("backup");
        fs::create_dir_all(backup_root.join("bin")).unwrap();
        fs::write(backup_root.join("bin/game.exe"), bytes).unwrap();
        backup_root
    });

    let receipt_dir = receipts_dir(data_dir, "123456");
    fs::create_dir_all(&receipt_dir).unwrap();
    let receipt = InstallReceipt {
        schema_version: SCHEMA_VERSION,
        game_id: "123456".into(),
        artifact_id: artifact_id.into(),
        installed_at,
        files: vec![ReceiptFile {
            path: "bin/game.exe".into(),
            size_bytes: installed.len() as u64,
            sha256: hex_sha256(installed),
        }],
        retained_backup_dir: backup_root
            .as_ref()
            .map(|path| path.to_string_lossy().into_owned()),
    };
    fs::write(
        receipt_dir.join(format!("{artifact_id}.json")),
        serde_json::to_vec_pretty(&receipt).unwrap(),
    )
    .unwrap();

    let mut state = if state_path(data_dir).is_file() {
        read_json(&state_path(data_dir), MAX_METADATA_BYTES).unwrap()
    } else {
        PersistedRemoteState {
            schema_version: SCHEMA_VERSION,
            games: BTreeMap::new(),
        }
    };
    let game = state.games.entry("123456".into()).or_default();
    game.install_root = Some(install_root.to_string_lossy().into_owned());
    game.artifacts
        .entry(artifact_id.into())
        .or_default()
        .install = InstallState::Installed;
    save_state(data_dir, &state).unwrap();
}

#[test]
fn uninstall_removes_package_files_and_restores_originals_in_reverse_install_order() {
    let temp = std::env::temp_dir().join(format!("sapie-uninstall-chain-{}", unique_stamp()));
    let data_dir = temp.join("data");
    let install_root = temp.join("game");
    fs::create_dir_all(&data_dir).unwrap();
    fs::create_dir_all(&install_root).unwrap();

    add_uninstall_receipt(
        &data_dir,
        &install_root,
        "base",
        b"base-version",
        Some(b"original-version"),
        100,
    );
    add_uninstall_receipt(
        &data_dir,
        &install_root,
        "patch",
        b"patched-version",
        Some(b"base-version"),
        101,
    );

    let result = uninstall_game("123456", &data_dir).unwrap();
    assert_eq!(result.removed_files, 2);
    assert_eq!(result.restored_files, 2);
    assert_eq!(result.preserved_files, 0);
    assert!(!result.recovery_backups_retained);
    assert!(result.complete);
    assert_eq!(
        fs::read(install_root.join("bin/game.exe")).unwrap(),
        b"original-version"
    );

    let state = load_state(&data_dir).unwrap();
    let game = state.games.get("123456").unwrap();
    assert!(game.install_root.is_none());
    assert!(game
        .artifacts
        .values()
        .all(|artifact| artifact.install == InstallState::Blocked));
    assert!(!receipts_dir(&data_dir, "123456").exists());
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn uninstall_preserves_modified_files_and_keeps_the_original_backup_for_recovery() {
    let temp = std::env::temp_dir().join(format!("sapie-uninstall-modified-{}", unique_stamp()));
    let data_dir = temp.join("data");
    let install_root = temp.join("game");
    fs::create_dir_all(&data_dir).unwrap();
    fs::create_dir_all(&install_root).unwrap();

    add_uninstall_receipt(
        &data_dir,
        &install_root,
        "base",
        b"package-version",
        Some(b"original-version"),
        100,
    );
    fs::write(install_root.join("bin/game.exe"), b"user-modified-version").unwrap();

    let result = uninstall_game("123456", &data_dir).unwrap();
    assert_eq!(result.removed_files, 0);
    assert_eq!(result.restored_files, 0);
    assert_eq!(result.preserved_files, 1);
    assert!(result.recovery_backups_retained);
    assert!(!result.complete);
    let state = load_state(&data_dir).unwrap();
    let game = state.games.get("123456").unwrap();
    assert!(
        game.install_root.is_some(),
        "partial uninstall must remain retryable"
    );
    assert_eq!(game.artifacts["base"].install, InstallState::Installed);
    assert_eq!(
        fs::read(install_root.join("bin/game.exe")).unwrap(),
        b"user-modified-version"
    );
    let backup = remote_root(&data_dir).join("staging/123456-base/backup/bin/game.exe");
    assert_eq!(fs::read(backup).unwrap(), b"original-version");
    assert!(receipts_dir(&data_dir, "123456")
        .join("base.json")
        .is_file());
    let _ = fs::remove_dir_all(temp);
}

#[test]
fn game_metadata_parses_optional_compatibility_profiles() {
    let metadata_json = r#"{
        "schema_version": 1,
        "game_id": "123456",
        "game": {"friendly_name": "Profile Test", "is_steam_game": false},
        "metadata_art": {"assets": {}},
        "installation": {"game_root": "${GAME_ROOT}", "required_artifacts": [], "artifacts": []},
        "execution_policy": {},
        "compatibility_profiles": [{
            "profile_id": "build-1-win64",
            "status": "partial",
            "game_build": "1.0.0",
            "tested_at": "2026-12-27T12:00:00Z",
            "operating_system": "Windows 11",
            "client_architecture": "x64",
            "server_architecture": "x64",
            "interface_versions": ["SteamClient020"],
            "executable": {
                "path": "bin/game.exe",
                "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
                "artifact_id": "game-package-001"
            },
            "features": [{
                "name": "SAPIE login",
                "status": "verified",
                "evidence": ["session_test.go::TestLoginHandshake"]
            }],
            "authentication": "verified",
            "statistics": "partial",
            "discovery": "untested",
            "networking": "untested",
            "limitations": ["Two-client networking is not verified."],
            "reproduction_steps": ["Install the exact build.", "Launch through SAPIE."]
        }]
    }"#;
    let metadata = serde_json::from_str::<GameMetadata>(metadata_json)
        .expect("valid profile metadata");
    assert_eq!(metadata.compatibility_profiles.len(), 1);
    let profile = &metadata.compatibility_profiles[0];
    assert_eq!(profile.profile_id, "build-1-win64");
    assert_eq!(profile.status, CompatibilityStatus::Partial);
    assert_eq!(profile.executable.artifact_id, "game-package-001");
    assert_eq!(profile.discovery, CompatibilityStatus::Untested);
}

#[test]
fn older_game_metadata_defaults_to_no_compatibility_profiles() {
    let metadata_json = r#"{
        "schema_version": 1,
        "game_id": "123456",
        "game": {"friendly_name": "Older Metadata", "is_steam_game": false},
        "metadata_art": {"assets": {}},
        "installation": {"game_root": "${GAME_ROOT}", "required_artifacts": [], "artifacts": []},
        "execution_policy": {}
    }"#;
    let metadata = serde_json::from_str::<GameMetadata>(metadata_json)
        .expect("metadata without profiles remains valid");
    assert!(metadata.compatibility_profiles.is_empty());
}
