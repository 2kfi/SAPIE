// Package library serves a validated, filesystem-backed SAPIE remote game library.
package library

import (
	"bytes"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"mime"
	"net/http"
	"os"
	"path"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"time"

	"github.com/sapie/sapie/server/internal/schema"
)

const (
	catalogName               = "library.json"
	maxCatalogBytes           = 2 << 20
	maxManifestBytes          = 4 << 20
	maxBaseArtifact           = int64(2_147_483_648)
	maxPublishedExpandedBytes = int64(1 << 40)
	libraryCachePolicy        = "public, max-age=0, must-revalidate"
)

var catalogInitializationMu sync.Mutex

type Library struct {
	root string
}

type catalog struct {
	SchemaVersion   int           `json:"schema_version"`
	LibraryRevision uint64        `json:"library_revision"`
	UpdatedAt       string        `json:"updated_at"`
	Games           []catalogGame `json:"games"`
}

type catalogGame struct {
	ID       string `json:"id"`
	Name     string `json:"name"`
	Metadata string `json:"metadata"`
	Poster   string `json:"poster"`
}

type manifest struct {
	SchemaVersion int          `json:"schema_version"`
	GameID        string       `json:"game_id"`
	Game          gameIdentity `json:"game"`
	MetadataArt   struct {
		Assets map[string]json.RawMessage `json:"assets"`
	} `json:"metadata_art"`
	Installation struct {
		GameRoot          string     `json:"game_root"`
		RequiredArtifacts []string   `json:"required_artifacts"`
		Artifacts         []artifact `json:"artifacts"`
	} `json:"installation"`
	ExecutionPolicy map[string]any `json:"execution_policy"`
}

type gameIdentity struct {
	FriendlyName    string `json:"friendly_name"`
	DescriptionPath string `json:"description_path"`
}

type assetDescriptor struct {
	Path      string `json:"path"`
	MIMEType  string `json:"mime_type"`
	SizeBytes *int64 `json:"size_bytes"`
	SHA256    string `json:"sha256"`
}

type artifact struct {
	ID                     string `json:"id"`
	File                   string `json:"file"`
	Kind                   string `json:"kind"`
	RequiredForGameInstall *bool  `json:"required_for_game_install"`
	Download               struct {
		Priority  int `json:"priority"`
		DependsOn []struct {
			ArtifactID string `json:"artifact_id"`
			Status     string `json:"status"`
		} `json:"depends_on"`
	} `json:"download"`
	Archive struct {
		Format       string `json:"format"`
		SizeBytes    *int64 `json:"size_bytes"`
		SHA256       string `json:"sha256"`
		MaxSizeBytes *int64 `json:"max_size_bytes"`
	} `json:"archive"`
	Install struct {
		Method      string `json:"method"`
		Destination struct {
			Root string `json:"root"`
			Path string `json:"path"`
		} `json:"destination"`
		Steps []struct {
			Method      string `json:"method"`
			Source      string `json:"source"`
			Destination struct {
				Root string `json:"root"`
				Path string `json:"path"`
			} `json:"destination"`
		} `json:"steps"`
		WriteManifest string          `json:"write_manifest"`
		DependsOn     json.RawMessage `json:"depends_on"`
		Overwrite     bool            `json:"overwrite"`
	} `json:"install"`
}

type fileRule struct {
	size        int64
	hasSize     bool
	isArtifact  bool
	contentType string
}

func New(root string) (*Library, error) {
	absolute, err := resolveLibraryRoot(root)
	if err != nil {
		return nil, err
	}
	result := &Library{root: absolute}
	if err := result.ensureCatalog(); err != nil {
		return nil, fmt.Errorf("initialize library catalogue: %w", err)
	}
	return result, nil
}

// EnsureCatalog creates and validates the published catalogue without replacing
// existing data. It is shared with the package publisher so a first publish
// cannot race with a server starting against a fresh library directory.
func EnsureCatalog(root string) error {
	absolute, err := resolveLibraryRoot(root)
	if err != nil {
		return err
	}
	if err := (&Library{root: absolute}).ensureCatalog(); err != nil {
		return fmt.Errorf("initialize library catalogue: %w", err)
	}
	return nil
}

func resolveLibraryRoot(root string) (string, error) {
	if strings.TrimSpace(root) == "" {
		return "", errors.New("library directory is required")
	}
	absolute, err := filepath.Abs(root)
	if err != nil {
		return "", fmt.Errorf("resolve library directory: %w", err)
	}
	if err := os.MkdirAll(absolute, 0o750); err != nil {
		return "", fmt.Errorf("create library directory: %w", err)
	}
	absolute, err = filepath.EvalSymlinks(absolute)
	if err != nil {
		return "", fmt.Errorf("resolve library directory symlinks: %w", err)
	}
	return absolute, nil
}

func (l *Library) ensureCatalog() error {
	catalogInitializationMu.Lock()
	defer catalogInitializationMu.Unlock()

	indexPath := filepath.Join(l.root, catalogName)
	if _, err := os.Lstat(indexPath); err == nil {
		if _, err := l.readCatalog(); err != nil {
			return fmt.Errorf("existing %s is invalid: %w", catalogName, err)
		}
		return nil
	} else if !os.IsNotExist(err) {
		return fmt.Errorf("inspect %s: %w", catalogName, err)
	}

	empty := catalog{
		SchemaVersion:   1,
		LibraryRevision: 1,
		UpdatedAt:       time.Now().UTC().Format(time.RFC3339),
		Games:           []catalogGame{},
	}
	data, err := json.Marshal(empty)
	if err != nil {
		return fmt.Errorf("encode empty %s: %w", catalogName, err)
	}
	if err := schema.Validate("library-v1", data); err != nil {
		return fmt.Errorf("validate empty %s: %w", catalogName, err)
	}

	temporary, err := os.CreateTemp(l.root, ".library-init-*")
	if err != nil {
		return fmt.Errorf("stage %s: %w", catalogName, err)
	}
	temporaryPath := temporary.Name()
	defer os.Remove(temporaryPath)

	if err := temporary.Chmod(0o640); err != nil {
		_ = temporary.Close()
		return fmt.Errorf("set %s permissions: %w", catalogName, err)
	}
	if _, err := temporary.Write(data); err != nil {
		_ = temporary.Close()
		return fmt.Errorf("write %s: %w", catalogName, err)
	}
	if err := temporary.Sync(); err != nil {
		_ = temporary.Close()
		return fmt.Errorf("sync %s: %w", catalogName, err)
	}
	if err := temporary.Close(); err != nil {
		return fmt.Errorf("close staged %s: %w", catalogName, err)
	}

	// Linking the completed temporary file is an atomic create-if-absent
	// operation. A concurrent process may win, but it is never overwritten.
	if err := os.Link(temporaryPath, indexPath); err != nil {
		if !os.IsExist(err) {
			return fmt.Errorf("install %s: %w", catalogName, err)
		}
		if _, validationErr := l.readCatalog(); validationErr != nil {
			return fmt.Errorf("existing %s is invalid: %w", catalogName, validationErr)
		}
		return nil
	}
	if _, err := l.readCatalog(); err != nil {
		return fmt.Errorf("initialized %s is invalid: %w", catalogName, err)
	}
	return nil
}

// Handler returns the read-only HTTP surface. The caller decides which listener
// exposes it; SAPIE's UI proxy deliberately forwards only GET requests here.
func Handler(root string) (http.Handler, error) {
	library, err := New(root)
	if err != nil {
		return nil, err
	}
	return library, nil
}

func (l *Library) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	if r.Method != http.MethodGet && r.Method != http.MethodHead {
		w.Header().Set("Allow", "GET, HEAD")
		http.Error(w, "method not allowed", http.StatusMethodNotAllowed)
		return
	}

	relative := strings.TrimPrefix(r.URL.Path, "/api/v1/library")
	relative = strings.TrimPrefix(relative, "/")
	if relative == "" {
		relative = catalogName
	}
	if relative == catalogName {
		if _, err := l.readCatalog(); err != nil {
			http.Error(w, "game library unavailable", http.StatusServiceUnavailable)
			return
		}
		l.serveFile(w, r, relative, fileRule{})
		return
	}
	if err := validateRelativePath(relative); err != nil {
		http.NotFound(w, r)
		return
	}

	parts := strings.Split(relative, "/")
	if len(parts) < 2 || !sixDigitID(parts[0]) {
		http.NotFound(w, r)
		return
	}

	index, err := l.readCatalog()
	if err != nil {
		http.Error(w, "game library unavailable", http.StatusServiceUnavailable)
		return
	}
	var selected *catalogGame
	for i := range index.Games {
		if index.Games[i].ID == parts[0] {
			selected = &index.Games[i]
			break
		}
	}
	if selected == nil {
		http.NotFound(w, r)
		return
	}

	files, err := l.manifestFiles(*selected)
	if err != nil {
		http.Error(w, "game library unavailable", http.StatusServiceUnavailable)
		return
	}
	rule, ok := files[relative]
	if !ok {
		http.NotFound(w, r)
		return
	}
	l.serveFile(w, r, relative, rule)
}

func (l *Library) readCatalog() (*catalog, error) {
	data, _, err := l.readSmall(catalogName, maxCatalogBytes)
	if err != nil {
		return nil, err
	}
	if err := schema.Validate("library-v1", data); err != nil {
		return nil, fmt.Errorf("validate catalog schema: %w", err)
	}
	var index catalog
	if err := decodeOneJSON(data, &index); err != nil {
		return nil, fmt.Errorf("decode catalog: %w", err)
	}
	if index.SchemaVersion != 1 {
		return nil, fmt.Errorf("unsupported catalog schema version %d", index.SchemaVersion)
	}
	if index.LibraryRevision == 0 {
		return nil, errors.New("catalog library_revision must be positive")
	}
	if _, err := time.Parse(time.RFC3339, index.UpdatedAt); err != nil {
		return nil, errors.New("catalog updated_at must be RFC3339")
	}
	seen := make(map[string]struct{}, len(index.Games))
	for _, game := range index.Games {
		if !sixDigitID(game.ID) || strings.TrimSpace(game.Name) == "" {
			return nil, errors.New("catalog game has an invalid id or name")
		}
		if _, exists := seen[game.ID]; exists {
			return nil, fmt.Errorf("duplicate game id %s", game.ID)
		}
		seen[game.ID] = struct{}{}
		if game.Metadata != game.ID+"/metadata.json" {
			return nil, fmt.Errorf("game %s metadata must be %s/metadata.json", game.ID, game.ID)
		}
		if err := validateRelativePath(game.Metadata); err != nil {
			return nil, fmt.Errorf("game %s has an unsafe metadata path", game.ID)
		}
		if game.Poster != "" {
			if err := validateRelativePath(game.Poster); err != nil || !strings.HasPrefix(game.Poster, game.ID+"/metadata_art/") {
				return nil, fmt.Errorf("game %s has an unsafe poster path", game.ID)
			}
		}
	}
	return &index, nil
}

func (l *Library) manifestFiles(game catalogGame) (map[string]fileRule, error) {
	data, _, err := l.readSmall(game.Metadata, maxManifestBytes)
	if err != nil {
		return nil, err
	}
	if err := schema.Validate("metadata-v1", data); err != nil {
		return nil, fmt.Errorf("validate game %s metadata schema: %w", game.ID, err)
	}
	var metadata manifest
	if err := decodeOneJSON(data, &metadata); err != nil {
		return nil, fmt.Errorf("decode game %s metadata: %w", game.ID, err)
	}
	if metadata.SchemaVersion != 1 || metadata.GameID != game.ID ||
		strings.TrimSpace(metadata.Game.FriendlyName) == "" || metadata.Game.FriendlyName != game.Name {
		return nil, fmt.Errorf("game %s metadata identity or schema is invalid", game.ID)
	}
	if metadata.Installation.GameRoot != "${GAME_ROOT}" {
		return nil, errors.New("installation.game_root must be the ${GAME_ROOT} placeholder")
	}
	if err := validateExecutionPolicy(metadata.ExecutionPolicy); err != nil {
		return nil, fmt.Errorf("execution_policy: %w", err)
	}
	if err := validateDescriptionReference(metadata.Game.DescriptionPath, metadata.MetadataArt.Assets); err != nil {
		return nil, fmt.Errorf("game description metadata: %w", err)
	}

	files := map[string]fileRule{
		game.Metadata: {},
	}
	addAsset := func(asset assetDescriptor) error {
		if err := validateRelativePath(asset.Path); err != nil ||
			!strings.HasPrefix(asset.Path, "metadata_art/") ||
			strings.TrimSpace(asset.MIMEType) == "" ||
			asset.SizeBytes == nil || *asset.SizeBytes < 0 || !validSHA256(asset.SHA256) {
			return errors.New("metadata artwork asset is incomplete or unsafe")
		}
		mediaType, _, err := mime.ParseMediaType(asset.MIMEType)
		if err != nil || (!strings.HasPrefix(mediaType, "image/") && mediaType != "text/markdown") {
			return errors.New("metadata artwork asset has an unsupported MIME type")
		}
		fullPath := game.ID + "/" + asset.Path
		if _, exists := files[fullPath]; exists {
			return errors.New("duplicate metadata artwork path")
		}
		files[fullPath] = fileRule{size: *asset.SizeBytes, hasSize: true, contentType: asset.MIMEType}
		return nil
	}

	for name, raw := range metadata.MetadataArt.Assets {
		if name == "screenshots" {
			var screenshots []assetDescriptor
			if err := json.Unmarshal(raw, &screenshots); err != nil {
				return nil, fmt.Errorf("invalid screenshots: %w", err)
			}
			for _, asset := range screenshots {
				if err := addAsset(asset); err != nil {
					return nil, err
				}
			}
			continue
		}
		var asset assetDescriptor
		if err := json.Unmarshal(raw, &asset); err != nil {
			return nil, fmt.Errorf("invalid metadata artwork asset %q: %w", name, err)
		}
		if err := addAsset(asset); err != nil {
			return nil, err
		}
	}
	if game.Poster != "" {
		if _, exists := files[game.Poster]; !exists {
			return nil, errors.New("catalog poster is not declared in game metadata")
		}
	}

	artifacts := metadata.Installation.Artifacts
	if len(artifacts) == 0 || len(metadata.Installation.RequiredArtifacts) == 0 {
		return nil, errors.New("game metadata must declare artifacts and at least one required artifact")
	}
	artifactIDs := make(map[string]struct{}, len(artifacts))
	requiredIDs := make(map[string]struct{}, len(metadata.Installation.RequiredArtifacts))
	for _, id := range metadata.Installation.RequiredArtifacts {
		if strings.TrimSpace(id) == "" {
			return nil, errors.New("required artifact id is empty")
		}
		if _, exists := requiredIDs[id]; exists {
			return nil, fmt.Errorf("duplicate required artifact %s", id)
		}
		requiredIDs[id] = struct{}{}
	}
	for _, item := range artifacts {
		if strings.TrimSpace(item.ID) == "" || strings.TrimSpace(item.File) == "" ||
			item.RequiredForGameInstall == nil || item.Archive.Format != "tar.gz" ||
			item.Archive.SizeBytes == nil || *item.Archive.SizeBytes <= 0 ||
			!validSHA256(item.Archive.SHA256) || strings.TrimSpace(item.Install.WriteManifest) == "" {
			return nil, fmt.Errorf("artifact %q is incomplete or unsupported", item.ID)
		}
		if err := validatePublishedInstall(item); err != nil {
			return nil, fmt.Errorf("artifact %s: %w", item.ID, err)
		}
		if _, exists := artifactIDs[item.ID]; exists {
			return nil, fmt.Errorf("duplicate artifact id %s", item.ID)
		}
		artifactIDs[item.ID] = struct{}{}
		if err := validateRelativePath(item.File); err != nil {
			return nil, fmt.Errorf("artifact %s has an unsafe file path", item.ID)
		}
		if err := validateRelativePath(item.Install.WriteManifest); err != nil ||
			!strings.HasPrefix(item.Install.WriteManifest, "manifests/") {
			return nil, fmt.Errorf("artifact %s has an unsafe write manifest path", item.ID)
		}
		if item.Kind != "base_package" && item.Kind != "addon" && item.Kind != "patch" {
			return nil, fmt.Errorf("artifact %s has an unsupported kind", item.ID)
		}
		if item.Archive.MaxSizeBytes != nil && (*item.Archive.MaxSizeBytes <= 0 || *item.Archive.SizeBytes > *item.Archive.MaxSizeBytes) {
			return nil, fmt.Errorf("artifact %s exceeds its declared maximum size", item.ID)
		}
		if item.Kind == "base_package" {
			if *item.Archive.SizeBytes > maxBaseArtifact ||
				(item.Archive.MaxSizeBytes != nil && *item.Archive.MaxSizeBytes > maxBaseArtifact) {
				return nil, fmt.Errorf("base artifact %s exceeds the 2 GiB limit", item.ID)
			}
		}
		manifestPath := game.ID + "/" + item.Install.WriteManifest
		manifestBytes, _, err := l.readSmall(manifestPath, maxManifestBytes)
		if err != nil {
			return nil, fmt.Errorf("artifact %s write manifest: %w", item.ID, err)
		}
		if err := schema.Validate("artifact-files-v1", manifestBytes); err != nil {
			return nil, fmt.Errorf("artifact %s write manifest schema: %w", item.ID, err)
		}
		var writeManifest struct {
			ArtifactID string `json:"artifact_id"`
			Files      []struct {
				Path        string `json:"path"`
				ArchivePath string `json:"archive_path"`
				Type        string `json:"type"`
				SizeBytes   int64  `json:"size_bytes"`
				SHA256      string `json:"sha256"`
			} `json:"files"`
		}
		if err := decodeOneJSON(manifestBytes, &writeManifest); err != nil || writeManifest.ArtifactID != item.ID || len(writeManifest.Files) == 0 {
			return nil, fmt.Errorf("artifact %s write manifest identity or files are invalid", item.ID)
		}
		type archiveMember struct {
			path string
			size int64
			hash string
		}
		seenOutput := make(map[string]struct{}, len(writeManifest.Files))
		seenArchive := make(map[string]archiveMember, len(writeManifest.Files))
		var expandedOutputBytes int64
		for _, entry := range writeManifest.Files {
			if err := validateRelativePath(entry.Path); err != nil ||
				(entry.ArchivePath != "" && validateRelativePath(entry.ArchivePath) != nil) ||
				entry.Type != "file" || entry.SizeBytes < 0 || !validSHA256(entry.SHA256) {
				return nil, fmt.Errorf("artifact %s has an unsafe write manifest entry", item.ID)
			}
			if entry.SizeBytes > maxPublishedExpandedBytes-expandedOutputBytes {
				return nil, fmt.Errorf("artifact %s staged outputs exceed the expanded-size limit of %d bytes", item.ID, maxPublishedExpandedBytes)
			}
			expandedOutputBytes += entry.SizeBytes
			outputKey := strings.ToLower(path.Clean(entry.Path))
			for existing := range seenOutput {
				if libraryPathsConflict(outputKey, existing) {
					return nil, fmt.Errorf("artifact %s has conflicting output paths %s and %s", item.ID, existing, entry.Path)
				}
			}
			seenOutput[outputKey] = struct{}{}

			archiveName := entry.ArchivePath
			if archiveName == "" {
				archiveName = entry.Path
			}
			archiveKey := strings.ToLower(path.Clean(archiveName))
			if existing, exists := seenArchive[archiveKey]; exists {
				// Multi-step patch manifests may map one source archive member to
				// more than one output path, but every mapping must describe the
				// same source bytes and preserve the exact archive path spelling.
				if existing.path != archiveName || existing.size != entry.SizeBytes ||
					!strings.EqualFold(existing.hash, entry.SHA256) {
					return nil, fmt.Errorf("artifact %s has inconsistent mappings for archive member %s", item.ID, archiveName)
				}
			} else {
				for existingKey, existing := range seenArchive {
					if libraryPathsConflict(archiveKey, existingKey) {
						return nil, fmt.Errorf("artifact %s has conflicting archive paths %s and %s", item.ID, existing.path, archiveName)
					}
				}
				seenArchive[archiveKey] = archiveMember{path: archiveName, size: entry.SizeBytes, hash: entry.SHA256}
			}

			mapped, mapErr := publishedOutputPaths(archiveName, item)
			if mapErr != nil {
				return nil, fmt.Errorf("artifact %s destination for %s: %w", item.ID, archiveName, mapErr)
			}
			matches := false
			for _, output := range mapped {
				if output == entry.Path {
					matches = true
					break
				}
			}
			if !matches {
				return nil, fmt.Errorf("artifact %s manifest output %s does not match its installation destinations", item.ID, entry.Path)
			}
		}
		// Require every installation destination for each source archive member;
		// a truncated write manifest must not silently omit one side of a patch.
		for _, member := range seenArchive {
			mapped, mapErr := publishedOutputPaths(member.path, item)
			if mapErr != nil {
				return nil, fmt.Errorf("artifact %s destination for %s: %w", item.ID, member.path, mapErr)
			}
			for _, output := range mapped {
				if _, exists := seenOutput[strings.ToLower(path.Clean(output))]; !exists {
					return nil, fmt.Errorf("artifact %s write manifest is missing mapped output %s", item.ID, output)
				}
			}
		}
		fullArchive := game.ID + "/" + item.File
		fullManifest := manifestPath
		if _, exists := files[fullArchive]; exists {
			return nil, fmt.Errorf("artifact %s collides with another published file", item.ID)
		}
		if _, exists := files[fullManifest]; exists {
			return nil, fmt.Errorf("artifact %s write manifest collides with another published file", item.ID)
		}
		files[fullArchive] = fileRule{size: *item.Archive.SizeBytes, hasSize: true, isArtifact: true}
		files[fullManifest] = fileRule{}
	}
	for id := range requiredIDs {
		if _, exists := artifactIDs[id]; !exists {
			return nil, fmt.Errorf("required artifact %s does not exist", id)
		}
	}
	for _, item := range artifacts {
		_, required := requiredIDs[item.ID]
		if required != *item.RequiredForGameInstall {
			return nil, fmt.Errorf("artifact %s required flag does not match required_artifacts", item.ID)
		}
	}
	if err := validateArtifactDependencies(artifacts, requiredIDs, game.ID); err != nil {
		return nil, err
	}
	return files, nil
}

func (l *Library) readSmall(relative string, limit int64) ([]byte, os.FileInfo, error) {
	file, info, err := l.openRegular(relative)
	if err != nil {
		return nil, nil, err
	}
	defer file.Close()
	if info.Size() > limit {
		return nil, nil, errors.New("library metadata file is too large")
	}
	data, err := io.ReadAll(io.LimitReader(file, limit+1))
	if err != nil {
		return nil, nil, err
	}
	if int64(len(data)) > limit {
		return nil, nil, errors.New("library metadata file is too large")
	}
	return data, info, nil
}

func (l *Library) openRegular(relative string) (*os.File, os.FileInfo, error) {
	if err := validateRelativePath(relative); err != nil {
		return nil, nil, err
	}
	current := l.root
	parts := strings.Split(relative, "/")
	for i, part := range parts {
		current = filepath.Join(current, part)
		info, err := os.Lstat(current)
		if err != nil {
			return nil, nil, err
		}
		if info.Mode()&os.ModeSymlink != 0 {
			return nil, nil, errors.New("symlinks are not served from the game library")
		}
		if i < len(parts)-1 && !info.IsDir() {
			return nil, nil, errors.New("library path component is not a directory")
		}
	}
	file, err := os.Open(current)
	if err != nil {
		return nil, nil, err
	}
	info, err := file.Stat()
	if err != nil {
		file.Close()
		return nil, nil, err
	}
	if !info.Mode().IsRegular() {
		file.Close()
		return nil, nil, errors.New("library path is not a regular file")
	}
	return file, info, nil
}

func (l *Library) serveFile(w http.ResponseWriter, r *http.Request, relative string, rule fileRule) {
	file, info, err := l.openRegular(relative)
	if err != nil {
		http.Error(w, "game library unavailable", http.StatusServiceUnavailable)
		return
	}
	defer file.Close()
	if rule.hasSize && info.Size() != rule.size {
		http.Error(w, "game library content does not match its manifest", http.StatusServiceUnavailable)
		return
	}

	etag := fmt.Sprintf("W/\"%x-%x\"", info.Size(), info.ModTime().UnixNano())
	w.Header().Set("ETag", etag)
	w.Header().Set("Last-Modified", info.ModTime().UTC().Format(http.TimeFormat))
	w.Header().Set("Cache-Control", libraryCachePolicy)
	w.Header().Set("X-Content-Type-Options", "nosniff")
	if rule.isArtifact {
		w.Header().Set("Content-Disposition", "attachment; filename="+strconv.Quote(path.Base(relative)))
	}
	if ifNoneMatch(r.Header.Get("If-None-Match"), etag) {
		w.WriteHeader(http.StatusNotModified)
		return
	}
	if rule.contentType != "" {
		w.Header().Set("Content-Type", rule.contentType)
	} else if contentType := mime.TypeByExtension(filepath.Ext(relative)); contentType != "" {
		w.Header().Set("Content-Type", contentType)
	} else if strings.HasSuffix(relative, ".tar.gz") {
		w.Header().Set("Content-Type", "application/gzip")
	}
	_, _ = file.Seek(0, io.SeekStart)
	http.ServeContent(w, r, path.Base(relative), info.ModTime(), file)
}

func ifNoneMatch(header, etag string) bool {
	current := strings.TrimPrefix(etag, "W/")
	for _, candidate := range strings.Split(header, ",") {
		candidate = strings.TrimSpace(candidate)
		if candidate == "*" || strings.TrimPrefix(candidate, "W/") == current {
			return true
		}
	}
	return false
}

func validDestinationPath(value string) bool {
	return value == "." || validateRelativePath(value) == nil
}

func validateExecutionPolicy(policy map[string]any) error {
	maximum, ok := policy["max_base_artifact_size_bytes"].(float64)
	if !ok || maximum != float64(maxBaseArtifact) {
		return fmt.Errorf("max_base_artifact_size_bytes must equal %d", maxBaseArtifact)
	}
	for _, name := range []string{
		"download_dependencies_gate_download_only",
		"download_artifacts_without_dependencies_concurrently",
		"verify_sha256_before_install",
		"parallel_install_requires_disjoint_write_manifests",
		"unknown_write_manifests_must_install_serially",
		"reject_absolute_archive_paths",
		"reject_parent_directory_traversal",
		"reject_paths_resolving_outside_install_root",
		"reject_dependency_cycles",
	} {
		if value, exists := policy[name]; !exists || value != true {
			return fmt.Errorf("%s must be true", name)
		}
	}
	return nil
}

func validateDescriptionReference(descriptionPath string, assets map[string]json.RawMessage) error {
	raw, exists := assets["description"]
	if descriptionPath == "" && !exists {
		return nil
	}
	if descriptionPath == "" || !exists {
		return errors.New("game.description_path and metadata_art.assets.description must be declared together")
	}
	var description assetDescriptor
	if err := decodeOneJSON(raw, &description); err != nil {
		return fmt.Errorf("decode description asset: %w", err)
	}
	if err := validateRelativePath(descriptionPath); err != nil ||
		!strings.HasPrefix(descriptionPath, "metadata_art/") ||
		path.Ext(descriptionPath) != ".md" {
		return errors.New("game.description_path must be a safe Markdown path under metadata_art")
	}
	if description.Path != descriptionPath || description.MIMEType != "text/markdown" {
		return errors.New("game.description_path must match the Markdown description asset")
	}
	return nil
}

func validateRelativePath(value string) error {
	if value == "" || value == "." || strings.ContainsAny(value, "\\:\x00") || path.IsAbs(value) {
		return errors.New("path must be a safe relative path")
	}
	if path.Clean(value) != value || strings.HasPrefix(value, "../") {
		return errors.New("path is not clean")
	}
	for _, segment := range strings.Split(value, "/") {
		if segment == "" || segment == "." || segment == ".." || !validPortableSegment(segment) {
			return errors.New("path contains an unsafe segment")
		}
	}
	return nil
}

func validPortableSegment(segment string) bool {
	if segment == "" || strings.HasSuffix(segment, ".") || strings.HasSuffix(segment, " ") {
		return false
	}
	for _, char := range segment {
		if char < 0x20 || strings.ContainsRune(`<>:"|?*`, char) {
			return false
		}
	}
	base := strings.ToUpper(strings.TrimRight(strings.SplitN(segment, ".", 2)[0], " ."))
	switch base {
	case "CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$", "CLOCK$", "COM¹", "COM²", "COM³", "LPT¹", "LPT²", "LPT³":
		return false
	}
	for _, prefix := range []string{"COM", "LPT"} {
		if strings.HasPrefix(base, prefix) && len(base) == len(prefix)+1 {
			digit := base[len(prefix)]
			if digit >= '1' && digit <= '9' {
				return false
			}
		}
	}
	return true
}

func sixDigitID(value string) bool {
	if len(value) != 6 {
		return false
	}
	for _, char := range value {
		if char < '0' || char > '9' {
			return false
		}
	}
	return true
}

func validSHA256(value string) bool {
	if len(value) != 64 {
		return false
	}
	decoded, err := hex.DecodeString(value)
	return err == nil && len(decoded) == 32
}

func decodeOneJSON(data []byte, target any) error {
	decoder := json.NewDecoder(bytes.NewReader(data))
	if err := decoder.Decode(target); err != nil {
		return err
	}
	var trailing any
	if err := decoder.Decode(&trailing); !errors.Is(err, io.EOF) {
		if err == nil {
			return errors.New("multiple JSON values")
		}
		return err
	}
	return nil
}

func publishedOutputPaths(archivePath string, item artifact) ([]string, error) {
	if err := validateRelativePath(archivePath); err != nil {
		return nil, err
	}
	switch item.Install.Method {
	case "extract":
		destination := item.Install.Destination.Path
		if destination == "." {
			return []string{archivePath}, nil
		}
		output := path.Join(destination, archivePath)
		if err := validateRelativePath(output); err != nil {
			return nil, err
		}
		return []string{output}, nil
	case "steps":
		outputs := make([]string, 0, len(item.Install.Steps))
		for _, step := range item.Install.Steps {
			source := path.Clean(step.Source)
			if source != "." && archivePath != source && !strings.HasPrefix(archivePath, source+"/") {
				continue
			}
			relative := archivePath
			if source != "." {
				relative = strings.TrimPrefix(strings.TrimPrefix(archivePath, source), "/")
			}
			output := relative
			if step.Destination.Path != "." {
				output = path.Join(step.Destination.Path, relative)
			}
			if err := validateRelativePath(output); err != nil {
				return nil, err
			}
			outputs = append(outputs, output)
		}
		if len(outputs) == 0 {
			return nil, fmt.Errorf("archive member is not selected by any installation step")
		}
		return outputs, nil
	default:
		return nil, fmt.Errorf("unsupported install method %q", item.Install.Method)
	}
}

func validatePublishedInstall(item artifact) error {
	switch item.Install.Method {
	case "extract":
		if len(item.Install.Steps) != 0 || item.Install.Destination.Root != "game" || !validDestinationPath(item.Install.Destination.Path) {
			return errors.New("extract requires one safe game destination and no steps")
		}
	case "steps":
		if len(item.Install.Steps) == 0 {
			return errors.New("steps requires at least one extraction step")
		}
		for index, step := range item.Install.Steps {
			if step.Method != "extract" || step.Destination.Root != "game" ||
				!validDestinationPath(step.Source) ||
				!validDestinationPath(step.Destination.Path) {
				return fmt.Errorf("step %d has an unsupported or unsafe source/destination", index)
			}
		}
	default:
		return fmt.Errorf("unsupported install method %q", item.Install.Method)
	}
	if len(item.Install.DependsOn) == 0 || !json.Valid(item.Install.DependsOn) {
		return errors.New("install.depends_on must be a valid dependency expression")
	}
	var expression any
	if err := json.Unmarshal(item.Install.DependsOn, &expression); err != nil {
		return err
	}
	return schema.CheckConditionShape(expression, "install.depends_on")
}

func validateArtifactDependencies(artifacts []artifact, requiredIDs map[string]struct{}, gameID string) error {
	byID := make(map[string]artifact, len(artifacts))
	for _, item := range artifacts {
		byID[item.ID] = item
		if item.Download.Priority < 0 || item.Download.Priority > 1000 {
			return fmt.Errorf("artifact %s has an invalid download priority", item.ID)
		}
		if item.Download.DependsOn == nil {
			return fmt.Errorf("artifact %s is missing download.depends_on", item.ID)
		}
	}
	downloadEdges := make(map[string][]string, len(artifacts))
	installEdges := make(map[string][]string, len(artifacts))
	for _, item := range artifacts {
		for _, dependency := range item.Download.DependsOn {
			if dependency.Status != "verified" {
				return fmt.Errorf("artifact %s download dependency on %s has unsupported status %q", item.ID, dependency.ArtifactID, dependency.Status)
			}
			if _, exists := byID[dependency.ArtifactID]; !exists {
				return fmt.Errorf("artifact %s download dependency references missing artifact %s", item.ID, dependency.ArtifactID)
			}
			downloadEdges[item.ID] = append(downloadEdges[item.ID], dependency.ArtifactID)
		}
		var expression any
		if err := json.Unmarshal(item.Install.DependsOn, &expression); err != nil {
			return fmt.Errorf("artifact %s has invalid installation dependencies: %w", item.ID, err)
		}
		if err := schema.CheckConditionShape(expression, "artifact "+item.ID+" install.depends_on"); err != nil {
			return err
		}
		if err := collectServerInstallDependencies(expression, item.ID, gameID, byID, requiredIDs, installEdges); err != nil {
			return err
		}
	}
	if err := detectServerCycles(downloadEdges, "download"); err != nil {
		return err
	}
	if err := detectServerCycles(installEdges, "installation"); err != nil {
		return err
	}
	return nil
}

func collectServerInstallDependencies(
	expression any,
	artifactID string,
	gameID string,
	artifacts map[string]artifact,
	requiredIDs map[string]struct{},
	edges map[string][]string,
) error {
	object, ok := expression.(map[string]any)
	if !ok {
		return fmt.Errorf("artifact %s install dependency must be an object", artifactID)
	}
	for _, operator := range []string{"all", "any"} {
		raw, exists := object[operator]
		if !exists {
			continue
		}
		children, ok := raw.([]any)
		if !ok {
			return fmt.Errorf("artifact %s install dependency %s must be an array", artifactID, operator)
		}
		for _, child := range children {
			if err := collectServerInstallDependencies(child, artifactID, gameID, artifacts, requiredIDs, edges); err != nil {
				return err
			}
		}
		return nil
	}
	kind, _ := object["type"].(string)
	switch kind {
	case "artifact":
		dependency, _ := object["artifact_id"].(string)
		if _, exists := artifacts[dependency]; !exists {
			return fmt.Errorf("artifact %s installation dependency references missing artifact %s", artifactID, dependency)
		}
		edges[artifactID] = append(edges[artifactID], dependency)
	case "game":
		dependencyGame, _ := object["game_id"].(string)
		if dependencyGame != gameID {
			return fmt.Errorf("artifact %s installation dependency references another game %s", artifactID, dependencyGame)
		}
		for requiredID := range requiredIDs {
			edges[artifactID] = append(edges[artifactID], requiredID)
		}
	default:
		return fmt.Errorf("artifact %s has an unsupported installation dependency type %q", artifactID, kind)
	}
	return nil
}

func detectServerCycles(edges map[string][]string, label string) error {
	const (
		unvisited = 0
		visiting  = 1
		visited   = 2
	)
	state := make(map[string]int, len(edges))
	var visit func(string) error
	visit = func(node string) error {
		switch state[node] {
		case visiting:
			return fmt.Errorf("%s dependency cycle contains artifact %s", label, node)
		case visited:
			return nil
		}
		state[node] = visiting
		for _, next := range edges[node] {
			if err := visit(next); err != nil {
				return err
			}
		}
		state[node] = visited
		return nil
	}
	for node := range edges {
		if state[node] == unvisited {
			if err := visit(node); err != nil {
				return err
			}
		}
	}
	return nil
}

func libraryPathsConflict(left, right string) bool {
	left = strings.ToLower(path.Clean(left))
	right = strings.ToLower(path.Clean(right))
	return left == right || strings.HasPrefix(left, right+"/") || strings.HasPrefix(right, left+"/")
}
