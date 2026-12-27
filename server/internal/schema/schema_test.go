package schema

import (
	"encoding/json"
	"strings"
	"testing"
)

func TestLibrarySchemaAcceptsAndRejectsCatalogs(t *testing.T) {
	valid := []byte(`{"schema_version":1,"library_revision":1,"updated_at":"2026-12-20T17:00:00Z","games":[{"id":"123456","name":"Example","metadata":"123456/metadata.json"}]}`)
	if err := Validate("library-v1", valid); err != nil {
		t.Fatalf("valid catalog: %v", err)
	}
	invalid := []byte(`{"schema_version":1,"library_revision":0,"updated_at":"not-a-date","games":[{"id":"12345","name":"","metadata":"../metadata.json"}]}`)
	if err := Validate("library-v1", invalid); err == nil {
		t.Fatal("invalid catalog unexpectedly passed")
	}
}

func TestMetadataSchemaResolvesAssetAndArtifactDefinitions(t *testing.T) {
	value := map[string]any{
		"schema_version": 1, "game_id": "123456",
		"game": map[string]any{"friendly_name": "Example", "is_steam_game": false},
		"metadata_art": map[string]any{"assets": map[string]any{
			"poster": map[string]any{"path": "metadata_art/poster.webp", "mime_type": "image/webp", "size_bytes": int64(3), "sha256": strings.Repeat("a", 64)},
		}},
		"installation": map[string]any{
			"game_root":          "${GAME_ROOT}",
			"required_artifacts": []any{"base"},
			"artifacts": []any{map[string]any{
				"id": "base", "file": "game.tar.gz", "kind": "base_package", "required_for_game_install": true,
				"archive":  map[string]any{"format": "tar.gz", "size_bytes": int64(10), "sha256": strings.Repeat("b", 64), "max_size_bytes": int64(100)},
				"download": map[string]any{"priority": 100, "depends_on": []any{}},
				"install":  map[string]any{"method": "extract", "destination": map[string]any{"root": "game", "path": "."}, "depends_on": map[string]any{"all": []any{}}, "write_manifest": "manifests/base.files.json"},
			}},
		},
		"execution_policy": map[string]any{
			"max_base_artifact_size_bytes":                         int64(2_147_483_648),
			"download_dependencies_gate_download_only":             true,
			"download_artifacts_without_dependencies_concurrently": true,
			"verify_sha256_before_install":                         true,
			"parallel_install_requires_disjoint_write_manifests":   true,
			"unknown_write_manifests_must_install_serially":        true,
			"reject_absolute_archive_paths":                        true,
			"reject_parent_directory_traversal":                    true,
			"reject_paths_resolving_outside_install_root":          true,
			"reject_dependency_cycles":                             true,
		},
	}
	data, _ := json.Marshal(value)
	if err := Validate("metadata-v1", data); err != nil {
		t.Fatalf("valid non-Steam manifest: %v", err)
	}
	value["game"].(map[string]any)["steam"] = map[string]any{"appid": 42680}
	data, _ = json.Marshal(value)
	if err := Validate("metadata-v1", data); err == nil {
		t.Fatal("unknown Steam field unexpectedly passed")
	}
	delete(value["game"].(map[string]any), "steam")
	value["game"].(map[string]any)["release_date"] = "2026-13-50"
	data, _ = json.Marshal(value)
	if err := Validate("metadata-v1", data); err == nil {
		t.Fatal("invalid release date unexpectedly passed")
	}
}

func TestSteamMetadataShapeIsSchemaValidButRequiresSemanticPairing(t *testing.T) {
	data := []byte(`{"schema_version":1,"game_id":"123456","game":{"friendly_name":"Example","is_steam_game":true,"steam":{"appid":42680}},"metadata_art":{"assets":{}},"installation":{"game_root":"${GAME_ROOT}","required_artifacts":["base"],"artifacts":[{"id":"base","file":"base.tar.gz","kind":"base_package","required_for_game_install":true,"archive":{"format":"tar.gz","size_bytes":1,"sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"},"download":{"priority":100,"depends_on":[]},"install":{"method":"extract","destination":{"root":"game","path":"."},"depends_on":{"all":[]},"write_manifest":"manifests/base.files.json"}}]},"execution_policy":{"max_base_artifact_size_bytes":2147483648,"download_dependencies_gate_download_only":true,"download_artifacts_without_dependencies_concurrently":true,"verify_sha256_before_install":true,"parallel_install_requires_disjoint_write_manifests":true,"unknown_write_manifests_must_install_serially":true,"reject_absolute_archive_paths":true,"reject_parent_directory_traversal":true,"reject_paths_resolving_outside_install_root":true,"reject_dependency_cycles":true}}`)
	if err := Validate("metadata-v1", data); err != nil {
		t.Fatalf("valid Steam manifest: %v", err)
	}
}

func TestArtifactFileManifestRejectsUnsafeShape(t *testing.T) {
	valid := []byte(`{"schema_version":1,"artifact_id":"base","files":[{"path":"bin/game.exe","type":"file","size_bytes":1,"sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"}]}`)
	if err := Validate("artifact-files-v1", valid); err != nil {
		t.Fatalf("valid file manifest: %v", err)
	}
	invalid := []byte(`{"schema_version":1,"artifact_id":"base","files":[{"path":"../escape","type":"symlink","size_bytes":1,"sha256":"bad"}]}`)
	if err := Validate("artifact-files-v1", invalid); err == nil {
		t.Fatal("invalid file manifest unexpectedly passed")
	}
}

func TestDependencyLanguageIsConstrained(t *testing.T) {
	valid := map[string]any{"all": []any{
		map[string]any{"type": "game", "game_id": "123456", "status": "installed"},
		map[string]any{"any": []any{map[string]any{"type": "artifact", "artifact_id": "addon", "status": "installed"}}},
	}}
	if err := CheckConditionShape(valid, "install.depends_on"); err != nil {
		t.Fatalf("valid dependency: %v", err)
	}
	for _, invalid := range []any{
		map[string]any{"script": "run"},
		map[string]any{"all": "no"},
		map[string]any{"all": []any{map[string]any{"type": "artifact", "artifact_id": "base", "status": "failed"}}},
	} {
		if err := CheckConditionShape(invalid, "depends_on"); err == nil {
			t.Errorf("invalid dependency passed: %#v", invalid)
		}
	}
}
