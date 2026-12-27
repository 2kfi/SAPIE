package packaging

import (
	"archive/tar"
	"archive/zip"
	"bytes"
	"crypto/rand"
	"encoding/json"
	"io"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/sapie/sapie/server/internal/library"
	"github.com/sapie/sapie/server/internal/schema"
)

func writeBytes(t *testing.T, path string, data []byte) {
	t.Helper()
	if err := os.MkdirAll(filepath.Dir(path), 0o750); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(path, data, 0o640); err != nil {
		t.Fatal(err)
	}
}

func randomFile(t *testing.T, path string, size int) {
	t.Helper()
	data := make([]byte, size)
	if _, err := rand.Read(data); err != nil {
		t.Fatal(err)
	}
	writeBytes(t, path, data)
}

func TestMetadataSetSupportsExtendedMetadataFields(t *testing.T) {
	temp := t.TempDir()
	work := filepath.Join(temp, "work")
	source := filepath.Join(temp, "source")
	writeBytes(t, filepath.Join(source, "game.bin"), []byte("game payload"))
	if _, err := InitProject(work, "654321", "Metadata Example", source); err != nil {
		t.Fatal(err)
	}
	requirements := filepath.Join(temp, "system-requirements.json")
	writeBytes(t, requirements, []byte("{\"minimum\":{\"os\":\"Windows 10\",\"memory\":\"8 GB\"}}"))
	var output bytes.Buffer
	args := []string{
		"metadata", "set", "--id", "654321", "--work-dir", work,
		"--release-date", "2024-06-15", "--developer", "Example Studio",
		"--category", "Single-player", "--category", "Steam Achievements",
		"--platform", "Windows", "--platform", "Linux",
		"--game-mode", "Single-player", "--game-mode", "Co-op",
		"--short-description", "A concise summary.",
		"--description", "A longer game description.",
		"--age-rating", "PEGI 12",
		"--official-website", "https://example.test/game",
		"--system-requirements", requirements,
		"--metadata-source", "steam|https://store.steampowered.com/app/654321/|2026-12-21T07:00:00Z",
	}
	if err := Run(args, &output); err != nil {
		t.Fatalf("metadata set: %v", err)
	}
	if !strings.Contains(output.String(), "Updated metadata for 654321") {
		t.Fatalf("unexpected CLI output: %q", output.String())
	}
	project := filepath.Join(work, "654321")
	if err := BuildBase(project, defaultPartSize); err != nil {
		t.Fatal(err)
	}
	built, err := BuildProject(project, filepath.Join(temp, "dist", "654321"), defaultPartSize)
	if err != nil {
		t.Fatal(err)
	}
	data, err := os.ReadFile(filepath.Join(built, "metadata.json"))
	if err != nil {
		t.Fatal(err)
	}
	var metadata map[string]any
	if err := json.Unmarshal(data, &metadata); err != nil {
		t.Fatal(err)
	}
	game := metadata["game"].(map[string]any)
	assertStringList := func(key string, expected []string) {
		t.Helper()
		actual, ok := game[key].([]any)
		if !ok || len(actual) != len(expected) {
			t.Fatalf("game.%s = %#v, want %v", key, game[key], expected)
		}
		for index, value := range expected {
			if actual[index] != value {
				t.Fatalf("game.%s[%d] = %#v, want %q", key, index, actual[index], value)
			}
		}
	}
	assertStringList("categories", []string{"Single-player", "Steam Achievements"})
	assertStringList("platforms", []string{"Windows", "Linux"})
	assertStringList("game_modes", []string{"Single-player", "Co-op"})
	if game["short_description"] != "A concise summary." || game["description"] != "A longer game description." ||
		game["age_rating"] != "PEGI 12" || game["official_website"] != "https://example.test/game" {
		t.Fatalf("extended scalar metadata was not preserved: %#v", game)
	}
	requirementObject, ok := game["system_requirements"].(map[string]any)
	if !ok || requirementObject["minimum"] == nil {
		t.Fatalf("system requirements were not preserved: %#v", game["system_requirements"])
	}
	sources, ok := metadata["metadata_sources"].([]any)
	if !ok || len(sources) != 1 {
		t.Fatalf("metadata sources = %#v, want one source", metadata["metadata_sources"])
	}
	sourceRecord := sources[0].(map[string]any)
	if sourceRecord["provider"] != "steam" || sourceRecord["url"] != "https://store.steampowered.com/app/654321/" ||
		sourceRecord["retrieved_at"] != "2026-12-21T07:00:00Z" {
		t.Fatalf("metadata source record = %#v", sourceRecord)
	}
}

func TestPackageDirectoryBuildsMultiArtifactGameAndPublishes(t *testing.T) {
	temp := t.TempDir()
	source := filepath.Join(temp, "source")
	randomFile(t, filepath.Join(source, "bin", "game.exe"), 1_100_000)
	randomFile(t, filepath.Join(source, "data", "world.dat"), 1_100_000)
	work := filepath.Join(temp, "work")
	projectDir, err := InitProject(work, "123456", "Example Game", source)
	if err != nil {
		t.Fatal(err)
	}
	if err := SetMetadata(projectDir, "2011-11-08", 42680, false, []string{"Studio A"}, []string{"Publisher"}, []string{"Action"}); err != nil {
		t.Fatal(err)
	}
	poster := filepath.Join(temp, "poster.webp")
	writeBytes(t, poster, []byte("test-webp-bytes"))
	if err := AddArtwork(projectDir, "poster", poster); err != nil {
		t.Fatal(err)
	}
	description := filepath.Join(temp, "description.md")
	writeBytes(t, description, []byte("# Example Game\n\nA Markdown description."))
	if err := AddArtwork(projectDir, "description", description); err != nil {
		t.Fatal(err)
	}
	if err := BuildBase(projectDir, 2<<20); err != nil {
		t.Fatal(err)
	}
	if err := BuildBase(projectDir, 2<<20); err != nil {
		t.Fatalf("repeatable base rebuild: %v", err)
	}

	addonSource := filepath.Join(temp, "addon")
	writeBytes(t, filepath.Join(addonSource, "zone", "addon-map.dat"), []byte("addon data"))
	if err := AddExtraArtifact(projectDir, "addon", "addon-001", addonSource, "zone/maps", nil, []string{"game:installed"}, nil, false); err != nil {
		t.Fatal(err)
	}

	patchSource := filepath.Join(temp, "patch")
	writeBytes(t, filepath.Join(patchSource, "payload", "root", "patched.exe"), []byte("patched root"))
	writeBytes(t, filepath.Join(patchSource, "payload", "maps", "map.bin"), []byte("patched map"))
	if err := AddExtraArtifact(projectDir, "patch", "patch-001", patchSource, ".", []string{"payload/root=.", "payload/maps=zone/maps"}, []string{"game:installed", "artifact:addon-001:installed"}, []string{"artifact:addon-001:verified"}, true); err != nil {
		t.Fatal(err)
	}

	output := filepath.Join(temp, "dist", "123456")
	built, err := BuildProject(projectDir, output, 2<<20)
	if err != nil {
		t.Fatalf("build: %v", err)
	}
	if err := ValidateGameDir(built, "123456"); err != nil {
		t.Fatalf("validate: %v", err)
	}
	metadataBytes, err := os.ReadFile(filepath.Join(built, "metadata.json"))
	if err != nil {
		t.Fatal(err)
	}
	if err := schema.Validate("metadata-v1", metadataBytes); err != nil {
		t.Fatal(err)
	}
	var document map[string]any
	if err := json.Unmarshal(metadataBytes, &document); err != nil {
		t.Fatal(err)
	}
	game := document["game"].(map[string]any)
	if game["is_steam_game"] != true || game["steam"].(map[string]any)["appid"] != float64(42680) {
		t.Fatalf("Steam identity was not preserved: %#v", game)
	}
	if game["description_path"] != "metadata_art/description.md" {
		t.Fatalf("description path = %#v, want metadata_art/description.md", game["description_path"])
	}
	installation := document["installation"].(map[string]any)
	if installation["game_root"] != "${GAME_ROOT}" {
		t.Fatalf("installation.game_root = %#v", installation["game_root"])
	}
	policy := document["execution_policy"].(map[string]any)
	for _, key := range []string{
		"download_dependencies_gate_download_only",
		"download_artifacts_without_dependencies_concurrently",
		"reject_paths_resolving_outside_install_root",
	} {
		if policy[key] != true {
			t.Fatalf("execution_policy.%s = %#v", key, policy[key])
		}
	}
	artifacts := installation["artifacts"].([]any)
	if len(artifacts) != 4 {
		t.Fatalf("generated %d artifacts, want 4", len(artifacts))
	}
	patchArtifact := artifacts[3].(map[string]any)
	patchDownload := patchArtifact["download"].(map[string]any)
	dependencies := patchDownload["depends_on"].([]any)
	if len(dependencies) != 1 {
		t.Fatalf("patch download dependencies = %#v, want one prerequisite", dependencies)
	}
	dependency := dependencies[0].(map[string]any)
	if dependency["artifact_id"] != "addon-001" || dependency["status"] != "verified" {
		t.Fatalf("patch download dependency = %#v, want addon-001 verified", dependency)
	}
	assets := document["metadata_art"].(map[string]any)["assets"].(map[string]any)
	if _, ok := assets["poster"]; !ok {
		t.Fatal("poster descriptor missing")
	}
	if _, ok := assets["description"]; !ok {
		t.Fatal("description descriptor missing")
	}

	library := filepath.Join(temp, "game-lib")
	if err := PublishGame(library, built, "123456", false); err != nil {
		t.Fatalf("publish: %v", err)
	}
	catalogBytes, err := os.ReadFile(filepath.Join(library, "library.json"))
	if err != nil {
		t.Fatal(err)
	}
	if err := schema.Validate("library-v1", catalogBytes); err != nil {
		t.Fatal(err)
	}
	var catalog Catalog
	if err := json.Unmarshal(catalogBytes, &catalog); err != nil {
		t.Fatal(err)
	}
	if catalog.LibraryRevision != 2 || len(catalog.Games) != 1 || catalog.Games[0].Poster != "123456/metadata_art/poster.webp" {
		t.Fatalf("unexpected catalog after first publish: %#v", catalog)
	}
	if err := PublishGame(library, built, "123456", false); err == nil {
		t.Fatal("duplicate ID publication unexpectedly succeeded")
	}
	if err := PublishGame(library, built, "123456", true); err != nil {
		t.Fatalf("explicit update: %v", err)
	}
	catalogBytes, err = os.ReadFile(filepath.Join(library, "library.json"))
	if err != nil {
		t.Fatal(err)
	}
	if err := json.Unmarshal(catalogBytes, &catalog); err != nil {
		t.Fatal(err)
	}
	if catalog.LibraryRevision != 3 {
		t.Fatalf("library revision after explicit update = %d, want 3", catalog.LibraryRevision)
	}
	if _, err := os.Stat(filepath.Join(library, "123456", "game-package-001.tar.gz")); err != nil {
		t.Fatal(err)
	}
}

func TestBasePackagesAreDeterministicAndEnforceInjectedLimit(t *testing.T) {
	temp := t.TempDir()
	source := filepath.Join(temp, "source")
	randomFile(t, filepath.Join(source, "a.bin"), 128_000)
	randomFile(t, filepath.Join(source, "b.bin"), 128_000)
	project, err := InitProject(filepath.Join(temp, "work"), "654321", "Small Game", source)
	if err != nil {
		t.Fatal(err)
	}
	if err := BuildBase(project, 256_000); err != nil {
		t.Fatal(err)
	}
	archive := filepath.Join(project, "artifacts", "game-package-001.tar.gz")
	first, err := os.ReadFile(archive)
	if err != nil {
		t.Fatal(err)
	}
	if err := BuildBase(project, 256_000); err != nil {
		t.Fatal(err)
	}
	second, err := os.ReadFile(archive)
	if err != nil {
		t.Fatal(err)
	}
	if !bytes.Equal(first, second) {
		t.Fatal("identical inputs produced different package bytes")
	}
	if err := BuildBase(project, 1024); err == nil {
		t.Fatal("package limit smaller than a source file unexpectedly succeeded")
	}
}

func TestImportZipAndTarArchives(t *testing.T) {
	temp := t.TempDir()
	zipPath := filepath.Join(temp, "source.zip")
	file, err := os.Create(zipPath)
	if err != nil {
		t.Fatal(err)
	}
	writer := zip.NewWriter(file)
	entry, err := writer.Create("root/game.txt")
	if err != nil {
		t.Fatal(err)
	}
	_, _ = entry.Write([]byte("zip"))
	if err := writer.Close(); err != nil {
		t.Fatal(err)
	}
	if err := file.Close(); err != nil {
		t.Fatal(err)
	}
	zipOut := filepath.Join(temp, "zip-out")
	if err := importSource(zipPath, zipOut); err != nil {
		t.Fatalf("ZIP import: %v", err)
	}
	if data, err := os.ReadFile(filepath.Join(zipOut, "root", "game.txt")); err != nil || string(data) != "zip" {
		t.Fatalf("ZIP content = %q, %v", data, err)
	}

	tarPath := filepath.Join(temp, "source.tar")
	tarFile, err := os.Create(tarPath)
	if err != nil {
		t.Fatal(err)
	}
	tarWriter := tar.NewWriter(tarFile)
	if err := tarWriter.WriteHeader(&tar.Header{Name: ".", Typeflag: tar.TypeDir, Mode: 0o755}); err != nil {
		t.Fatal(err)
	}
	payload := []byte("tar")
	if err := tarWriter.WriteHeader(&tar.Header{Name: "./root/game.txt", Typeflag: tar.TypeReg, Mode: 0o644, Size: int64(len(payload))}); err != nil {
		t.Fatal(err)
	}
	if _, err := tarWriter.Write(payload); err != nil {
		t.Fatal(err)
	}
	if err := tarWriter.Close(); err != nil {
		t.Fatal(err)
	}
	if err := tarFile.Close(); err != nil {
		t.Fatal(err)
	}
	tarOut := filepath.Join(temp, "tar-out")
	if err := importSource(tarPath, tarOut); err != nil {
		t.Fatalf("TAR import: %v", err)
	}
	if data, err := os.ReadFile(filepath.Join(tarOut, "root", "game.txt")); err != nil || string(data) != "tar" {
		t.Fatalf("TAR content = %q, %v", data, err)
	}
}

func TestImportRejectsTraversalSymlinksAndInstallerFormats(t *testing.T) {
	temp := t.TempDir()
	badTar := filepath.Join(temp, "bad.tar")
	file, err := os.Create(badTar)
	if err != nil {
		t.Fatal(err)
	}
	writer := tar.NewWriter(file)
	payload := []byte("escape")
	_ = writer.WriteHeader(&tar.Header{Name: "../outside.txt", Typeflag: tar.TypeReg, Mode: 0o644, Size: int64(len(payload))})
	_, _ = writer.Write(payload)
	_ = writer.Close()
	_ = file.Close()
	if err := importSource(badTar, filepath.Join(temp, "bad-out")); err == nil {
		t.Fatal("TAR traversal entry unexpectedly imported")
	}
	if err := importSource(filepath.Join(temp, "setup.exe"), filepath.Join(temp, "exe-out")); err == nil || !strings.Contains(err.Error(), "extract it") {
		t.Fatalf("installer message = %v", err)
	}
}

func TestCleanRelativeRejectsWindowsPathAliases(t *testing.T) {
	for _, value := range []string{
		"CON", "con.txt", "NUL", "aux.log", "COM1", "LPT9", "CONIN$",
		"name.", "name ", "bad<name", "folder/aux.log", "folder/bad|name",
	} {
		if _, err := cleanRelative(value); err == nil {
			t.Errorf("cleanRelative(%q) accepted a Windows-specific path alias", value)
		}
	}
	for _, value := range []string{
		"data/bin/game.exe", "COM0", "COM10", "concussion.txt", "my-con.txt",
	} {
		if _, err := cleanRelative(value); err != nil {
			t.Errorf("cleanRelative(%q) rejected a portable filename: %v", value, err)
		}
	}
}

func TestManifestOutputPathsRejectFileDirectoryCollisions(t *testing.T) {
	cases := []struct {
		left  string
		right string
	}{
		{left: "data", right: "data/config.ini"},
		{left: "DATA", right: "data/config.ini"},
		{left: "data/config.ini", right: "data"},
		{left: "data/config.ini", right: "data/config.ini"},
	}
	for _, testCase := range cases {
		if !pathsConflict(testCase.left, testCase.right) {
			t.Errorf("pathsConflict(%q, %q) = false, want true", testCase.left, testCase.right)
		}
	}
	if pathsConflict("data/maps", "data/config.ini") {
		t.Fatal("sibling file paths unexpectedly conflict")
	}
}

func TestDownloadDependencyValidation(t *testing.T) {
	if _, err := parseDownloadRequirements([]string{"artifact:base-001:installed"}); err == nil {
		t.Fatal("install status was accepted as a download prerequisite")
	}
	if _, err := parseDownloadRequirements([]string{"game:installed"}); err == nil {
		t.Fatal("game install predicate was accepted as a download prerequisite")
	}
	parsed, err := parseDownloadRequirements([]string{"artifact:base-001:verified"})
	if err != nil {
		t.Fatal(err)
	}
	if len(parsed) != 1 || parsed[0].ArtifactID != "base-001" || parsed[0].Status != "verified" {
		t.Fatalf("parsed download dependency = %#v", parsed)
	}
	ids := map[string]Artifact{
		"base-001":  {ID: "base-001", Download: Download{DependsOn: []DownloadDependency{{ArtifactID: "addon-001", Status: "verified"}}}, Install: Install{DependsOn: map[string]any{"all": []any{}}}},
		"addon-001": {ID: "addon-001", Download: Download{DependsOn: []DownloadDependency{{ArtifactID: "base-001", Status: "verified"}}}, Install: Install{DependsOn: map[string]any{"all": []any{}}}},
	}
	if err := validateDependencyGraphs(ids, map[string]bool{}, "123456"); err == nil {
		t.Fatal("cyclic download dependency graph was accepted")
	}
}

func TestDependencyCyclesAndMultiStepDestinationMapping(t *testing.T) {
	if err := detectCycles(map[string][]string{"base-001": {"base-002"}, "base-002": {"base-001"}}, "install"); err == nil {
		t.Fatal("dependency cycle unexpectedly accepted")
	}
	item := Install{Method: "steps", Steps: []InstallStep{
		{Method: "extract", Source: "payload/root", Destination: Destination{Root: "game", Path: "."}},
		{Method: "extract", Source: "payload/maps", Destination: Destination{Root: "game", Path: "zone/maps"}},
	}}
	paths, err := destinationPaths("payload/root/game.exe", item)
	if err != nil {
		t.Fatal(err)
	}
	if len(paths) != 1 || paths[0] != "game.exe" {
		t.Fatalf("root destination = %#v", paths)
	}
	paths, err = destinationPaths("payload/maps/map.bin", item)
	if err != nil {
		t.Fatal(err)
	}
	if len(paths) != 1 || paths[0] != "zone/maps/map.bin" {
		t.Fatalf("maps destination = %#v", paths)
	}
	if _, err := destinationPaths("unmapped/file.bin", item); err == nil {
		t.Fatal("unmapped archive path unexpectedly accepted")
	}
}

func TestMultiStepArtifactCanMapOneArchiveMemberToMultipleDestinations(t *testing.T) {
	root := t.TempDir()
	sourceRoot := filepath.Join(root, "source")
	packageRoot := filepath.Join(root, "package")
	sourcePath := filepath.Join(sourceRoot, "payload", "root", "shared.bin")
	if err := os.MkdirAll(filepath.Dir(sourcePath), 0o750); err != nil {
		t.Fatal(err)
	}
	if err := os.MkdirAll(packageRoot, 0o750); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(sourcePath, []byte("shared patch payload"), 0o640); err != nil {
		t.Fatal(err)
	}

	install := Install{
		Method: "steps",
		Steps: []InstallStep{
			{
				Method:      "extract",
				Source:      "payload/root",
				Destination: Destination{Root: "game", Path: "."},
			},
			{
				Method:      "extract",
				Source:      "payload/root",
				Destination: Destination{Root: "game", Path: "zone/maps"},
			},
		},
		DependsOn: map[string]any{"all": []any{}},
		Overwrite: true,
	}
	artifact, err := writeArtifact(
		sourceRoot,
		packageRoot,
		"patch-001",
		"patch.tar.gz",
		"patch",
		false,
		[]string{"payload/root/shared.bin"},
		install,
		70,
		0,
	)
	if err != nil {
		t.Fatalf("write multi-destination artifact: %v", err)
	}

	manifestBytes, err := os.ReadFile(filepath.Join(packageRoot, filepath.FromSlash(artifact.Install.WriteManifest)))
	if err != nil {
		t.Fatal(err)
	}
	var manifest FileManifest
	if err := json.Unmarshal(manifestBytes, &manifest); err != nil {
		t.Fatal(err)
	}
	if len(manifest.Files) != 2 {
		t.Fatalf("manifest output count = %d, want 2", len(manifest.Files))
	}
	if manifest.Files[0].ArchivePath != "payload/root/shared.bin" ||
		manifest.Files[1].ArchivePath != "payload/root/shared.bin" {
		t.Fatalf("manifest source paths = %#v", manifest.Files)
	}
	if manifest.Files[0].Path == manifest.Files[1].Path {
		t.Fatalf("multi-step outputs are not distinct: %#v", manifest.Files)
	}

	if err := validateArtifact(packageRoot, artifact, map[string]Artifact{artifact.ID: artifact}, "123456"); err != nil {
		t.Fatalf("validate multi-destination artifact: %v", err)
	}
}

func TestPublishedPackageIsServedByRemoteLibraryHTTPHandler(t *testing.T) {
	temp := t.TempDir()
	source := filepath.Join(temp, "source")
	writeBytes(t, filepath.Join(source, "bin", "game.exe"), []byte("complete game payload"))
	project, err := InitProject(filepath.Join(temp, "work"), "000042", "Leading Zero Game", source)
	if err != nil {
		t.Fatal(err)
	}
	if err := BuildBase(project, 2<<20); err != nil {
		t.Fatal(err)
	}
	built, err := BuildProject(project, filepath.Join(temp, "dist", "000042"), 2<<20)
	if err != nil {
		t.Fatal(err)
	}
	libraryRoot := filepath.Join(temp, "game-lib")
	if err := PublishGame(libraryRoot, built, "000042", false); err != nil {
		t.Fatal(err)
	}
	handler, err := library.Handler(libraryRoot)
	if err != nil {
		t.Fatal(err)
	}
	server := httptest.NewServer(handler)
	defer server.Close()

	for _, route := range []string{
		"/api/v1/library",
		"/api/v1/library/000042/metadata.json",
		"/api/v1/library/000042/game-package-001.tar.gz",
		"/api/v1/library/000042/manifests/base-001.files.json",
	} {
		response, err := http.Get(server.URL + route)
		if err != nil {
			t.Fatalf("GET %s: %v", route, err)
		}
		if response.StatusCode != http.StatusOK {
			body, _ := io.ReadAll(response.Body)
			response.Body.Close()
			t.Fatalf("GET %s = %d: %s", route, response.StatusCode, body)
		}
		_, readErr := io.Copy(io.Discard, response.Body)
		response.Body.Close()
		if readErr != nil {
			t.Fatalf("read %s: %v", route, readErr)
		}
	}
	headRequest, err := http.NewRequest(http.MethodHead, server.URL+"/api/v1/library/000042/game-package-001.tar.gz", nil)
	if err != nil {
		t.Fatal(err)
	}
	headResponse, err := http.DefaultClient.Do(headRequest)
	if err != nil {
		t.Fatal(err)
	}
	headResponse.Body.Close()
	if headResponse.StatusCode != http.StatusOK {
		t.Fatalf("HEAD artifact = %d, want 200", headResponse.StatusCode)
	}
}
func TestNonSteamGamesDoNotRequireSteamAppIDs(t *testing.T) {
	temp := t.TempDir()
	source := filepath.Join(temp, "source")
	writeBytes(t, filepath.Join(source, "game.bin"), []byte("game"))
	project, err := InitProject(filepath.Join(temp, "work"), "111222", "Standalone", source)
	if err != nil {
		t.Fatal(err)
	}
	if err := BuildBase(project, 2<<20); err != nil {
		t.Fatal(err)
	}
	output, err := BuildProject(project, filepath.Join(temp, "dist"), 2<<20)
	if err != nil {
		t.Fatal(err)
	}
	data, err := os.ReadFile(filepath.Join(output, "metadata.json"))
	if err != nil {
		t.Fatal(err)
	}
	var document map[string]any
	if err := json.Unmarshal(data, &document); err != nil {
		t.Fatal(err)
	}
	game := document["game"].(map[string]any)
	if game["is_steam_game"] != false {
		t.Fatalf("non-Steam flag = %#v", game["is_steam_game"])
	}
	if _, exists := game["steam"]; exists {
		t.Fatal("non-Steam metadata contains a meaningless Steam identity")
	}
}


func TestCompatibilityProfileIsPublishedAndBoundToExecutableManifest(t *testing.T) {
	temp := t.TempDir()
	work := filepath.Join(temp, "work")
	source := filepath.Join(temp, "source")
	executable := filepath.Join(source, "bin", "game.exe")
	writeBytes(t, executable, []byte("verified executable build bytes"))
	projectDirectory, err := InitProject(work, "741852", "Profile Test Game", source)
	if err != nil { t.Fatal(err) }
	if err := BuildBase(projectDirectory, defaultPartSize); err != nil { t.Fatal(err) }

	project, err := loadProject(projectDirectory)
	if err != nil { t.Fatal(err) }
	if len(project.Artifacts) != 1 { t.Fatalf("base artifact count = %d, want 1", len(project.Artifacts)) }
	_, executableHash, err := shaFile(executable)
	if err != nil { t.Fatal(err) }

	profile := CompatibilityProfile{
		ProfileID: "profile-test-win64",
		Status: "partial",
		GameBuild: "1.0.0-test",
		TestedAt: "2026-12-27T12:00:00Z",
		OperatingSystem: "Windows 11 24H2",
		ClientArchitecture: "x64",
		ServerArchitecture: "x64",
		InterfaceVersions: []string{"SteamClient020", "SteamUser023"},
		Executable: CompatibilityExecutable{
			Path: "bin/game.exe",
			SHA256: executableHash,
			ArtifactID: project.Artifacts[0].ID,
		},
		Features: []CompatibilityFeature{{
			Name: "SAPIE server login",
			Status: "verified",
			Evidence: []string{"server/internal/session/session_test.go:TestLoginHandshake"},
		}},
		Authentication: "verified",
		Statistics: "partial",
		Discovery: "untested",
		Networking: "untested",
		Limitations: []string{"Two-client network gameplay has not been verified for this build."},
		ReproductionSteps: []string{"Install this exact package build.", "Launch the executable with the SAPIE client DLL."},
	}
	profilePath := filepath.Join(temp, "compatibility-profile.json")
	profileBytes, err := json.Marshal(profile)
	if err != nil { t.Fatal(err) }
	writeBytes(t, profilePath, profileBytes)

	var output bytes.Buffer
	if err := Run([]string{
		"compatibility", "set",
		"--id", "741852",
		"--work-dir", work,
		"--profile", profilePath,
	}, &output); err != nil {
		t.Fatalf("compatibility profile CLI: %v", err)
	}
	if !strings.Contains(output.String(), "profile-test-win64") {
		t.Fatalf("unexpected compatibility output: %q", output.String())
	}

	built, err := BuildProject(projectDirectory, filepath.Join(temp, "dist", "741852"), defaultPartSize)
	if err != nil { t.Fatalf("build package with profile: %v", err) }
	if err := ValidateGameDir(built, "741852"); err != nil {
		t.Fatalf("validate package with profile: %v", err)
	}
	metadataBytes, err := os.ReadFile(filepath.Join(built, "metadata.json"))
	if err != nil { t.Fatal(err) }
	var metadata map[string]any
	if err := json.Unmarshal(metadataBytes, &metadata); err != nil { t.Fatal(err) }
	profiles, ok := metadata["compatibility_profiles"].([]any)
	if !ok || len(profiles) != 1 {
		t.Fatalf("published compatibility profiles = %#v, want one profile", metadata["compatibility_profiles"])
	}
	published := profiles[0].(map[string]any)
	if published["profile_id"] != profile.ProfileID || published["status"] != "partial" {
		t.Fatalf("published compatibility profile = %#v", published)
	}

	// A profile cannot claim a different executable than the package manifest.
	publishedExecutable := published["executable"].(map[string]any)
	publishedExecutable["sha256"] = strings.Repeat("0", 64)
	corrupt, err := json.Marshal(metadata)
	if err != nil { t.Fatal(err) }
	if err := os.WriteFile(filepath.Join(built, "metadata.json"), corrupt, 0o640); err != nil { t.Fatal(err) }
	if err := ValidateGameDir(built, "741852"); err == nil ||
		!strings.Contains(err.Error(), "does not match artifact") {
		t.Fatalf("mismatched profile executable validation = %v, want manifest hash rejection", err)
	}
}
