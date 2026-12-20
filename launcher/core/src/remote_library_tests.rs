
#[cfg(test)]
mod tests {
    use super::*;

    fn empty_dependency() -> DependencyExpression {
        DependencyExpression { all: Some(Vec::new()), ..DependencyExpression::default() }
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
            download: DownloadDefinition { priority: 100, depends_on: Vec::new() },
            install: InstallDefinition {
                method: "extract".into(),
                destination: Some(Destination { root: "game".into(), path: ".".into() }),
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
            game: GameIdentity { friendly_name: "Example".into(), is_steam_game: false, ..GameIdentity::default() },
            metadata_sources: Vec::new(),
            metadata_art: MetadataArt::default(),
            installation: Installation { required_artifacts: required, artifacts },
            execution_policy: serde_json::Value::Null,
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
        for value in ["../outside", "/absolute", "C:\\outside", "folder\\file", "a/../../b", ""] {
            assert!(safe_relative(value).is_err(), "{value:?} should be rejected");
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
        let mut state = PersistedRemoteState { schema_version: 1, games: BTreeMap::new() };
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("base".into()).or_default().install = InstallState::Installed;
        game.artifacts.entry("optional-addon".into()).or_default().install = InstallState::Failed;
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
        let mut state = PersistedRemoteState { schema_version: 1, games: BTreeMap::new() };
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("base-001".into()).or_default().install = InstallState::Installed;
        game.artifacts.entry("addon".into()).or_default().install = InstallState::Failed;
        assert_eq!(game_status(&metadata, &state), "partially_installed");
        game.artifacts.entry("base-002".into()).or_default().install = InstallState::Installed;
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
        let mut state = PersistedRemoteState { schema_version: 1, games: BTreeMap::new() };
        let game = state.games.entry("123456".into()).or_default();
        game.artifacts.entry("base".into()).or_default().install = InstallState::Installed;
        game.artifacts.entry("addon-b".into()).or_default().install = InstallState::Installed;
        assert!(evaluate_dependency(&expression, "123456", &metadata, &state));
        game.artifacts.entry("addon-b".into()).or_default().install = InstallState::Failed;
        assert!(!evaluate_dependency(&expression, "123456", &metadata, &state));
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
}
