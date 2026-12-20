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
	"time"
)

const (
	catalogName       = "library.json"
	maxCatalogBytes   = 2 << 20
	maxManifestBytes  = 4 << 20
	maxBaseArtifact   = int64(2_147_483_648)
	libraryCachePolicy = "public, max-age=0, must-revalidate"
)

type Library struct {
	root string
}

type catalog struct {
	SchemaVersion  int           `json:"schema_version"`
	LibraryRevision uint64        `json:"library_revision"`
	UpdatedAt      string        `json:"updated_at"`
	Games          []catalogGame `json:"games"`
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
		RequiredArtifacts []string   `json:"required_artifacts"`
		Artifacts         []artifact `json:"artifacts"`
	} `json:"installation"`
}

type gameIdentity struct {
	FriendlyName string `json:"friendly_name"`
}

type assetDescriptor struct {
	Path      string `json:"path"`
	MIMEType  string `json:"mime_type"`
	SizeBytes *int64 `json:"size_bytes"`
	SHA256    string `json:"sha256"`
}

type artifact struct {
	ID                    string `json:"id"`
	File                  string `json:"file"`
	Kind                  string `json:"kind"`
	RequiredForGameInstall *bool  `json:"required_for_game_install"`
	Archive               struct {
		Format       string `json:"format"`
		SizeBytes    *int64 `json:"size_bytes"`
		SHA256       string `json:"sha256"`
		MaxSizeBytes *int64 `json:"max_size_bytes"`
	} `json:"archive"`
	Install struct {
		Method string `json:"method"`
		Destination struct {
			Root string `json:"root"`
			Path string `json:"path"`
		} `json:"destination"`
		WriteManifest string `json:"write_manifest"`
	} `json:"install"`
}

type fileRule struct {
	size        int64
	hasSize     bool
	isArtifact  bool
	contentType string
}

func New(root string) (*Library, error) {
	if strings.TrimSpace(root) == "" {
		return nil, errors.New("library directory is required")
	}
	absolute, err := filepath.Abs(root)
	if err != nil {
		return nil, fmt.Errorf("resolve library directory: %w", err)
	}
	if err := os.MkdirAll(absolute, 0o750); err != nil {
		return nil, fmt.Errorf("create library directory: %w", err)
	}
	absolute, err = filepath.EvalSymlinks(absolute)
	if err != nil {
		return nil, fmt.Errorf("resolve library directory symlinks: %w", err)
	}
	return &Library{root: absolute}, nil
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
	var metadata manifest
	if err := decodeOneJSON(data, &metadata); err != nil {
		return nil, fmt.Errorf("decode game %s metadata: %w", game.ID, err)
	}
	if metadata.SchemaVersion != 1 || metadata.GameID != game.ID ||
		strings.TrimSpace(metadata.Game.FriendlyName) == "" || metadata.Game.FriendlyName != game.Name {
		return nil, fmt.Errorf("game %s metadata identity or schema is invalid", game.ID)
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
			!validSHA256(item.Archive.SHA256) || item.Install.Method != "extract" ||
			strings.TrimSpace(item.Install.WriteManifest) == "" ||
			item.Install.Destination.Root != "game" || !validDestinationPath(item.Install.Destination.Path) {
			return nil, fmt.Errorf("artifact %q is incomplete or unsupported", item.ID)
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
		fullArchive := game.ID + "/" + item.File
		fullManifest := game.ID + "/" + item.Install.WriteManifest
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

func validateRelativePath(value string) error {
	if value == "" || value == "." || strings.ContainsAny(value, "\\:\x00") || path.IsAbs(value) {
		return errors.New("path must be a safe relative path")
	}
	if path.Clean(value) != value || strings.HasPrefix(value, "../") {
		return errors.New("path is not clean")
	}
	for _, segment := range strings.Split(value, "/") {
		if segment == "" || segment == "." || segment == ".." {
			return errors.New("path contains an unsafe segment")
		}
	}
	return nil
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
