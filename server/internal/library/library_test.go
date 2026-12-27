package library

import (
	"bytes"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
	"time"

	"github.com/sapie/sapie/server/internal/schema"
)

func writeFixture(t *testing.T, root, name string, data []byte) {
	t.Helper()
	target := filepath.Join(root, filepath.FromSlash(name))
	if err := os.MkdirAll(filepath.Dir(target), 0o750); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(target, data, 0o640); err != nil {
		t.Fatal(err)
	}
}

func sha256Hex(data []byte) string {
	sum := sha256.Sum256(data)
	return hex.EncodeToString(sum[:])
}

func mustJSON(t *testing.T, value any) []byte {
	t.Helper()
	data, err := json.Marshal(value)
	if err != nil {
		t.Fatal(err)
	}
	return data
}

func validFixture(t *testing.T, root string) {
	t.Helper()
	poster := []byte("art")
	archive := []byte("data")
	writeFixture(t, root, "123456/metadata_art/poster.webp", poster)
	writeFixture(t, root, "123456/game.tar.gz", archive)
	writeFixture(t, root, "123456/manifests/base.files.json", mustJSON(t, map[string]any{"schema_version": 1, "artifact_id": "base", "files": []any{map[string]any{"path": "bin/game.exe", "archive_path": "bin/game.exe", "type": "file", "size_bytes": len(archive), "sha256": sha256Hex(archive)}}}))

	manifest := map[string]any{
		"schema_version": 1,
		"game_id":        "123456",
		"game":           map[string]any{"friendly_name": "Example Game", "is_steam_game": false},
		"metadata_art": map[string]any{"assets": map[string]any{
			"poster": map[string]any{
				"path": "metadata_art/poster.webp", "mime_type": "image/webp",
				"size_bytes": len(poster), "sha256": sha256Hex(poster),
			},
			"screenshots": []any{},
		}},
		"installation": map[string]any{
			"game_root":          "${GAME_ROOT}",
			"required_artifacts": []string{"base"},
			"artifacts": []any{map[string]any{
				"id": "base", "file": "game.tar.gz", "kind": "base_package",
				"required_for_game_install": true,
				"archive": map[string]any{
					"format": "tar.gz", "size_bytes": len(archive), "sha256": sha256Hex(archive),
					"max_size_bytes": maxBaseArtifact,
				},
				"download": map[string]any{"priority": 100, "depends_on": []any{}},
				"install": map[string]any{
					"method": "extract", "destination": map[string]any{"root": "game", "path": "."},
					"depends_on":     map[string]any{"all": []any{}},
					"write_manifest": "manifests/base.files.json", "overwrite": false,
				},
			}},
		},
		"execution_policy": map[string]any{
			"max_base_artifact_size_bytes":                         int64(maxBaseArtifact),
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
	manifestBytes, err := json.Marshal(manifest)
	if err != nil {
		t.Fatal(err)
	}
	writeFixture(t, root, "123456/metadata.json", manifestBytes)
	index := map[string]any{
		"schema_version":   1,
		"library_revision": 7,
		"updated_at":       "2026-12-20T17:00:00Z",
		"games": []any{map[string]any{
			"id": "123456", "name": "Example Game",
			"metadata": "123456/metadata.json",
			"poster":   "123456/metadata_art/poster.webp",
		}},
	}
	indexBytes, err := json.Marshal(index)
	if err != nil {
		t.Fatal(err)
	}
	writeFixture(t, root, catalogName, indexBytes)
}

func callLibrary(handler http.Handler, method, target string) *httptest.ResponseRecorder {
	recorder := httptest.NewRecorder()
	request := httptest.NewRequest(method, target, nil)
	handler.ServeHTTP(recorder, request)
	return recorder
}

func TestServesCatalogManifestArtworkAndArtifact(t *testing.T) {
	root := t.TempDir()
	validFixture(t, root)
	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}

	catalogResponse := callLibrary(handler, http.MethodGet, "/api/v1/library")
	if catalogResponse.Code != http.StatusOK || !strings.Contains(catalogResponse.Body.String(), "Example Game") {
		t.Fatalf("catalog = %d: %s", catalogResponse.Code, catalogResponse.Body.String())
	}
	for _, header := range []string{"ETag", "Last-Modified", "Cache-Control"} {
		if catalogResponse.Header().Get(header) == "" {
			t.Errorf("catalog response is missing %s", header)
		}
	}
	if got := catalogResponse.Header().Get("Cache-Control"); got != libraryCachePolicy {
		t.Errorf("Cache-Control = %q", got)
	}

	metadata := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/metadata.json")
	if metadata.Code != http.StatusOK || !strings.Contains(metadata.Body.String(), "Example Game") {
		t.Fatalf("manifest = %d: %s", metadata.Code, metadata.Body.String())
	}
	poster := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/metadata_art/poster.webp")
	if poster.Code != http.StatusOK || poster.Body.String() != "art" {
		t.Fatalf("poster = %d: %q", poster.Code, poster.Body.String())
	}
	if got := poster.Header().Get("Content-Type"); got != "image/webp" {
		t.Fatalf("poster Content-Type = %q, want image/webp", got)
	}
	archive := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/game.tar.gz")
	if archive.Code != http.StatusOK || archive.Body.String() != "data" {
		t.Fatalf("artifact = %d: %q", archive.Code, archive.Body.String())
	}
	if !strings.Contains(archive.Header().Get("Content-Disposition"), "game.tar.gz") {
		t.Fatalf("artifact content disposition = %q", archive.Header().Get("Content-Disposition"))
	}

	rangeRequest := httptest.NewRequest(http.MethodGet, "/api/v1/library/123456/game.tar.gz", nil)
	rangeRequest.Header.Set("Range", "bytes=1-2")
	rangeResponse := httptest.NewRecorder()
	handler.ServeHTTP(rangeResponse, rangeRequest)
	if rangeResponse.Code != http.StatusPartialContent || rangeResponse.Body.String() != "at" {
		t.Fatalf("range response = %d: %q", rangeResponse.Code, rangeResponse.Body.String())
	}

	head := callLibrary(handler, http.MethodHead, "/api/v1/library/123456/game.tar.gz")
	if head.Code != http.StatusOK || head.Body.Len() != 0 {
		t.Fatalf("HEAD = %d with %d body bytes", head.Code, head.Body.Len())
	}
}

func TestAcceptsOneArchiveMemberMappedToMultipleInstallDestinations(t *testing.T) {
	root := t.TempDir()
	validFixture(t, root)

	metadataPath := filepath.Join(root, "123456/metadata.json")
	metadataBytes, err := os.ReadFile(metadataPath)
	if err != nil {
		t.Fatal(err)
	}
	var metadata map[string]any
	if err := json.Unmarshal(metadataBytes, &metadata); err != nil {
		t.Fatal(err)
	}
	installation := metadata["installation"].(map[string]any)
	artifacts := installation["artifacts"].([]any)
	artifact := artifacts[0].(map[string]any)
	install := artifact["install"].(map[string]any)
	delete(install, "destination")
	install["method"] = "steps"
	install["steps"] = []any{
		map[string]any{
			"method":      "extract",
			"source":      "bin",
			"destination": map[string]any{"root": "game", "path": "."},
		},
		map[string]any{
			"method":      "extract",
			"source":      "bin",
			"destination": map[string]any{"root": "game", "path": "zone/maps"},
		},
	}

	archiveContents := []byte("data")
	writeManifest := map[string]any{
		"schema_version": 1,
		"artifact_id":    "base",
		"files": []any{
			map[string]any{
				"path": "game.exe", "archive_path": "bin/game.exe", "type": "file",
				"size_bytes": len(archiveContents), "sha256": sha256Hex(archiveContents),
			},
			map[string]any{
				"path": "zone/maps/game.exe", "archive_path": "bin/game.exe", "type": "file",
				"size_bytes": len(archiveContents), "sha256": sha256Hex(archiveContents),
			},
		},
	}
	writeFixture(t, root, "123456/manifests/base.files.json", mustJSON(t, writeManifest))
	writeFixture(t, root, "123456/metadata.json", mustJSON(t, metadata))

	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}
	response := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/metadata.json")
	if response.Code != http.StatusOK {
		t.Fatalf("multi-destination metadata returned %d, want 200: %s", response.Code, response.Body.String())
	}
}

func TestHidesUnlistedGamesAndUnreferencedFiles(t *testing.T) {
	root := t.TempDir()
	validFixture(t, root)
	writeFixture(t, root, "123456/private.txt", []byte("private"))
	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}

	for _, target := range []string{
		"/api/v1/library/654321/metadata.json",
		"/api/v1/library/123456/private.txt",
		"/api/v1/library/123456/../library.json",
	} {
		response := callLibrary(handler, http.MethodGet, target)
		if response.Code != http.StatusNotFound {
			t.Errorf("GET %s = %d, want 404", target, response.Code)
		}
	}
	if response := callLibrary(handler, http.MethodPost, "/api/v1/library"); response.Code != http.StatusMethodNotAllowed {
		t.Fatalf("POST catalog = %d, want 405", response.Code)
	}
}

func TestInitializesFreshEmptyCatalog(t *testing.T) {
	root := t.TempDir()
	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}

	data, err := os.ReadFile(filepath.Join(root, catalogName))
	if err != nil {
		t.Fatalf("read initialized catalogue: %v", err)
	}
	if err := schema.Validate("library-v1", data); err != nil {
		t.Fatalf("fresh catalogue does not satisfy library-v1: %v", err)
	}
	var index catalog
	if err := json.Unmarshal(data, &index); err != nil {
		t.Fatal(err)
	}
	if index.SchemaVersion != 1 || index.LibraryRevision != 1 || index.Games == nil || len(index.Games) != 0 {
		t.Fatalf("fresh catalogue = %#v, want schema 1, revision 1 and an empty games array", index)
	}
	if _, err := time.Parse(time.RFC3339, index.UpdatedAt); err != nil {
		t.Fatalf("updated_at %q is not RFC3339: %v", index.UpdatedAt, err)
	}

	response := callLibrary(handler, http.MethodGet, "/api/v1/library")
	if response.Code != http.StatusOK {
		t.Fatalf("fresh catalogue response = %d: %s", response.Code, response.Body.String())
	}
	var served catalog
	if err := json.Unmarshal(response.Body.Bytes(), &served); err != nil {
		t.Fatal(err)
	}
	if served.LibraryRevision != 1 || served.Games == nil || len(served.Games) != 0 {
		t.Fatalf("served fresh catalogue = %#v", served)
	}
}

func TestCatalogInitializationIsIdempotentAndPreservesExistingCatalogues(t *testing.T) {
	t.Run("repeated initialization", func(t *testing.T) {
		root := t.TempDir()
		if _, err := New(root); err != nil {
			t.Fatal(err)
		}
		before, err := os.ReadFile(filepath.Join(root, catalogName))
		if err != nil {
			t.Fatal(err)
		}
		if _, err := New(root); err != nil {
			t.Fatal(err)
		}
		after, err := os.ReadFile(filepath.Join(root, catalogName))
		if err != nil {
			t.Fatal(err)
		}
		if !bytes.Equal(after, before) {
			t.Fatal("repeated initialization changed the existing catalogue")
		}
	})

	t.Run("existing published catalogue", func(t *testing.T) {
		root := t.TempDir()
		validFixture(t, root)
		before, err := os.ReadFile(filepath.Join(root, catalogName))
		if err != nil {
			t.Fatal(err)
		}
		if _, err := New(root); err != nil {
			t.Fatal(err)
		}
		after, err := os.ReadFile(filepath.Join(root, catalogName))
		if err != nil {
			t.Fatal(err)
		}
		if !bytes.Equal(after, before) {
			t.Fatal("initialization modified an existing published catalogue")
		}
	})
}

func TestInvalidExistingCatalogIsReportedAndNeverReplaced(t *testing.T) {
	root := t.TempDir()
	invalid := []byte(`{"schema_version":9,"library_revision":0,"updated_at":"not-a-date","games":[]}`)
	writeFixture(t, root, catalogName, invalid)

	_, err := New(root)
	if err == nil {
		t.Fatal("New unexpectedly accepted an invalid existing catalogue")
	}
	if !strings.Contains(err.Error(), catalogName) {
		t.Fatalf("initialization error does not identify %s: %v", catalogName, err)
	}
	after, readErr := os.ReadFile(filepath.Join(root, catalogName))
	if readErr != nil {
		t.Fatal(readErr)
	}
	if !bytes.Equal(after, invalid) {
		t.Fatal("invalid existing catalogue was silently replaced")
	}
}

func TestConcurrentCatalogInitializationCreatesOneValidCatalogue(t *testing.T) {
	root := t.TempDir()
	const workers = 16
	var group sync.WaitGroup
	errors := make(chan error, workers)
	for i := 0; i < workers; i++ {
		group.Add(1)
		go func() {
			defer group.Done()
			_, err := New(root)
			errors <- err
		}()
	}
	group.Wait()
	close(errors)
	for err := range errors {
		if err != nil {
			t.Errorf("concurrent New failed: %v", err)
		}
	}

	data, err := os.ReadFile(filepath.Join(root, catalogName))
	if err != nil {
		t.Fatal(err)
	}
	if err := schema.Validate("library-v1", data); err != nil {
		t.Fatalf("concurrently initialized catalogue is invalid: %v", err)
	}
	var index catalog
	if err := json.Unmarshal(data, &index); err != nil {
		t.Fatal(err)
	}
	if index.LibraryRevision != 1 || index.Games == nil || len(index.Games) != 0 {
		t.Fatalf("concurrent initialization produced %#v", index)
	}

	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}
	if response := callLibrary(handler, http.MethodGet, "/api/v1/library"); response.Code != http.StatusOK {
		t.Fatalf("GET after concurrent initialization = %d: %s", response.Code, response.Body.String())
	}
}

func TestCorruptCatalogRemainsUnavailableAfterHandlerInitialization(t *testing.T) {
	root := t.TempDir()
	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}

	invalid := []byte(`{"schema_version":9,"library_revision":0,"updated_at":"not-a-date","games":[]}`)
	writeFixture(t, root, catalogName, invalid)
	if response := callLibrary(handler, http.MethodGet, "/api/v1/library"); response.Code != http.StatusServiceUnavailable {
		t.Fatalf("invalid catalogue = %d, want 503", response.Code)
	}
	if _, err := New(root); err == nil {
		t.Fatal("initialization unexpectedly accepted the corrupt catalogue")
	}
	after, err := os.ReadFile(filepath.Join(root, catalogName))
	if err != nil {
		t.Fatal(err)
	}
	if !bytes.Equal(after, invalid) {
		t.Fatal("invalid catalogue was replaced after it became corrupt")
	}
}

func TestValidateRelativePathRejectsWindowsPathAliases(t *testing.T) {
	for _, value := range []string{
		"CON", "con.txt", "NUL", "aux.log", "COM1", "LPT9", "CONIN$",
		"name.", "name ", "bad<name", "folder/aux.log", "folder/bad|name",
	} {
		if err := validateRelativePath(value); err == nil {
			t.Errorf("validateRelativePath(%q) accepted a Windows-specific path alias", value)
		}
	}
	for _, value := range []string{
		"data/bin/game.exe", "COM0", "COM10", "concussion.txt", "my-con.txt",
	} {
		if err := validateRelativePath(value); err != nil {
			t.Errorf("validateRelativePath(%q) rejected a portable filename: %v", value, err)
		}
	}
}

func TestRejectsInvalidDownloadDependencyMetadata(t *testing.T) {
	cases := []struct {
		name       string
		dependency map[string]any
	}{
		{name: "unsupported status", dependency: map[string]any{"artifact_id": "base", "status": "installed"}},
		{name: "missing artifact", dependency: map[string]any{"artifact_id": "missing", "status": "verified"}},
		{name: "self cycle", dependency: map[string]any{"artifact_id": "base", "status": "verified"}},
	}
	for _, testCase := range cases {
		t.Run(testCase.name, func(t *testing.T) {
			root := t.TempDir()
			validFixture(t, root)
			metadataPath := filepath.Join(root, "123456/metadata.json")
			data, err := os.ReadFile(metadataPath)
			if err != nil {
				t.Fatal(err)
			}
			var metadata map[string]any
			if err := json.Unmarshal(data, &metadata); err != nil {
				t.Fatal(err)
			}
			installation := metadata["installation"].(map[string]any)
			artifacts := installation["artifacts"].([]any)
			artifact := artifacts[0].(map[string]any)
			download := artifact["download"].(map[string]any)
			download["depends_on"] = []any{testCase.dependency}
			writeFixture(t, root, "123456/metadata.json", mustJSON(t, metadata))

			handler, err := Handler(root)
			if err != nil {
				t.Fatal(err)
			}
			response := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/metadata.json")
			if response.Code != http.StatusServiceUnavailable {
				t.Fatalf("invalid download metadata returned %d, want 503: %s", response.Code, response.Body.String())
			}
		})
	}
}

func TestRejectsInvalidGameRootDescriptionAndExecutionPolicy(t *testing.T) {
	cases := []struct {
		name   string
		mutate func(map[string]any)
	}{
		{
			name: "invalid game root",
			mutate: func(metadata map[string]any) {
				installation := metadata["installation"].(map[string]any)
				installation["game_root"] = "./game"
			},
		},
		{
			name: "disabled execution policy",
			mutate: func(metadata map[string]any) {
				policy := metadata["execution_policy"].(map[string]any)
				policy["reject_dependency_cycles"] = false
			},
		},
		{
			name: "missing execution policy flag",
			mutate: func(metadata map[string]any) {
				policy := metadata["execution_policy"].(map[string]any)
				delete(policy, "download_dependencies_gate_download_only")
			},
		},
		{
			name: "description path without asset",
			mutate: func(metadata map[string]any) {
				game := metadata["game"].(map[string]any)
				game["description_path"] = "metadata_art/missing.md"
			},
		},
	}
	for _, testCase := range cases {
		t.Run(testCase.name, func(t *testing.T) {
			root := t.TempDir()
			validFixture(t, root)
			metadataPath := filepath.Join(root, "123456/metadata.json")
			data, err := os.ReadFile(metadataPath)
			if err != nil {
				t.Fatal(err)
			}
			var metadata map[string]any
			if err := json.Unmarshal(data, &metadata); err != nil {
				t.Fatal(err)
			}
			testCase.mutate(metadata)
			writeFixture(t, root, "123456/metadata.json", mustJSON(t, metadata))

			handler, err := Handler(root)
			if err != nil {
				t.Fatal(err)
			}
			response := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/metadata.json")
			if response.Code != http.StatusServiceUnavailable {
				t.Fatalf("invalid metadata returned %d, want 503: %s", response.Code, response.Body.String())
			}
		})
	}
}

func TestRejectsManifestSizeMismatchAndSymlinks(t *testing.T) {
	root := t.TempDir()
	validFixture(t, root)
	handler, err := Handler(root)
	if err != nil {
		t.Fatal(err)
	}
	writeFixture(t, root, "123456/game.tar.gz", []byte("wrong-size"))
	if response := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/game.tar.gz"); response.Code != http.StatusServiceUnavailable {
		t.Fatalf("size mismatch = %d, want 503", response.Code)
	}

	other := t.TempDir()
	writeFixture(t, other, "poster.webp", []byte("art"))
	if err := os.Remove(filepath.Join(root, "123456/metadata_art/poster.webp")); err != nil {
		t.Fatal(err)
	}
	if err := os.Symlink(filepath.Join(other, "poster.webp"), filepath.Join(root, "123456/metadata_art/poster.webp")); err != nil {
		t.Skipf("symlinks are unavailable: %v", err)
	}
	if response := callLibrary(handler, http.MethodGet, "/api/v1/library/123456/metadata_art/poster.webp"); response.Code != http.StatusServiceUnavailable {
		t.Fatalf("symlink asset = %d, want 503", response.Code)
	}
}
