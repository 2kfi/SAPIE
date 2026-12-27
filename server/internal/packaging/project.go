package packaging

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"time"

	"github.com/sapie/sapie/server/internal/schema"
)

func defaultWorkDir() string {
	if value := strings.TrimSpace(os.Getenv("SAPIE_PACKAGE_WORKDIR")); value != "" {
		return value
	}
	return "./sapie-package-work"
}

func defaultLibraryDir() string {
	if value := strings.TrimSpace(os.Getenv("SAPIE_LIBRARY_DIR")); value != "" {
		return value
	}
	return "./game-lib"
}

func projectDir(workDir, id string) (string, error) {
	if !gameIDValid(id) {
		return "", fmt.Errorf("game ID must be exactly six decimal digits")
	}
	return filepath.Join(workDir, id), nil
}

func marshalJSON(value any) ([]byte, error) {
	return json.MarshalIndent(value, "", "  ")
}

func atomicWrite(destination string, data []byte, mode os.FileMode) error {
	if err := os.MkdirAll(filepath.Dir(destination), 0o750); err != nil {
		return err
	}
	temp := destination + fmt.Sprintf(".%d.tmp", time.Now().UnixNano())
	file, err := os.OpenFile(temp, os.O_CREATE|os.O_EXCL|os.O_WRONLY, mode)
	if err != nil {
		return err
	}
	_, writeErr := file.Write(data)
	syncErr := file.Sync()
	closeErr := file.Close()
	if writeErr != nil {
		_ = os.Remove(temp)
		return writeErr
	}
	if syncErr != nil {
		_ = os.Remove(temp)
		return syncErr
	}
	if closeErr != nil {
		_ = os.Remove(temp)
		return closeErr
	}
	backup := destination + fmt.Sprintf(".replace-%d", time.Now().UnixNano())
	hadOld := false
	if _, err := os.Lstat(destination); err == nil {
		if err := os.Rename(destination, backup); err != nil {
			_ = os.Remove(temp)
			return err
		}
		hadOld = true
	} else if !os.IsNotExist(err) {
		_ = os.Remove(temp)
		return err
	}
	if err := os.Rename(temp, destination); err != nil {
		_ = os.Remove(temp)
		if hadOld {
			_ = os.Rename(backup, destination)
		}
		return err
	}
	if hadOld {
		_ = os.Remove(backup)
	}
	return syncDirectory(filepath.Dir(destination))
}

func replaceExistingFile(temp, destination string) error {
	backup := destination + fmt.Sprintf(".replace-%d", time.Now().UnixNano())
	hadOld := false
	if _, err := os.Lstat(destination); err == nil {
		if err := os.Rename(destination, backup); err != nil {
			return err
		}
		hadOld = true
	} else if !os.IsNotExist(err) {
		return err
	}
	if err := os.Rename(temp, destination); err != nil {
		if hadOld {
			_ = os.Rename(backup, destination)
		}
		return err
	}
	if hadOld {
		_ = os.Remove(backup)
	}
	return nil
}

func syncDirectory(directory string) error {
	file, err := os.Open(directory)
	if err != nil {
		return err
	}
	defer file.Close()
	if err := file.Sync(); err != nil {
		// Windows does not support syncing directory handles; file contents were
		// already synced before the atomic rename.
		if runtime.GOOS == "windows" {
			return nil
		}
		return err
	}
	return nil
}

func copyFile(source, destination string) error {
	if err := os.MkdirAll(filepath.Dir(destination), 0o750); err != nil {
		return err
	}
	sourceInfo, err := os.Lstat(source)
	if err != nil {
		return err
	}
	if sourceInfo.Mode()&os.ModeSymlink != 0 || !sourceInfo.Mode().IsRegular() {
		return fmt.Errorf("refusing to copy non-regular or symlink source %s", source)
	}
	in, err := os.Open(source)
	if err != nil {
		return err
	}
	defer in.Close()
	info, err := in.Stat()
	if err != nil {
		return err
	}
	if !info.Mode().IsRegular() {
		return fmt.Errorf("refusing to copy non-regular file %s", source)
	}
	temp := destination + fmt.Sprintf(".%d.tmp", time.Now().UnixNano())
	out, err := os.OpenFile(temp, os.O_CREATE|os.O_EXCL|os.O_WRONLY, info.Mode().Perm())
	if err != nil {
		return err
	}
	_, writeErr := io.Copy(out, in)
	syncErr := out.Sync()
	closeErr := out.Close()
	if writeErr != nil {
		_ = os.Remove(temp)
		return writeErr
	}
	if syncErr != nil {
		_ = os.Remove(temp)
		return syncErr
	}
	if closeErr != nil {
		_ = os.Remove(temp)
		return closeErr
	}
	if err := replaceExistingFile(temp, destination); err != nil {
		_ = os.Remove(temp)
		return err
	}
	return os.Chmod(destination, info.Mode().Perm())
}

func saveProject(directory string, project Project) error {
	if project.SchemaVersion != 1 || !gameIDValid(project.GameID) {
		return fmt.Errorf("invalid package project identity or schema")
	}
	data, err := marshalJSON(project)
	if err != nil {
		return err
	}
	return atomicWrite(filepath.Join(directory, "package-config.json"), data, 0o640)
}

func loadProject(directory string) (Project, error) {
	data, err := os.ReadFile(filepath.Join(directory, "package-config.json"))
	if err != nil {
		return Project{}, fmt.Errorf("read package-config.json: %w", err)
	}
	var project Project
	decoder := json.NewDecoder(strings.NewReader(string(data)))
	decoder.DisallowUnknownFields()
	if err := decoder.Decode(&project); err != nil {
		return Project{}, fmt.Errorf("decode package project: %w", err)
	}
	if project.SchemaVersion != 1 || !gameIDValid(project.GameID) {
		return Project{}, fmt.Errorf("package project identity or schema is invalid")
	}
	if strings.TrimSpace(project.Game.FriendlyName) == "" {
		return Project{}, fmt.Errorf("game friendly name is required")
	}
	return project, nil
}

func InitProject(workDir, id, name, source string) (string, error) {
	if !gameIDValid(id) {
		return "", fmt.Errorf("game ID must be exactly six decimal digits")
	}
	if strings.TrimSpace(name) == "" {
		return "", fmt.Errorf("game name is required")
	}
	directory, err := projectDir(workDir, id)
	if err != nil {
		return "", err
	}
	if _, err := os.Lstat(directory); err == nil {
		return "", fmt.Errorf("package project %s already exists; remove it or use a different ID", directory)
	} else if !os.IsNotExist(err) {
		return "", err
	}
	if err := os.MkdirAll(filepath.Dir(directory), 0o750); err != nil {
		return "", err
	}
	stage := directory + fmt.Sprintf(".init-%d", time.Now().UnixNano())
	if err := os.MkdirAll(stage, 0o750); err != nil {
		return "", err
	}
	cleanup := true
	defer func() {
		if cleanup {
			_ = os.RemoveAll(stage)
		}
	}()
	if err := importSource(source, filepath.Join(stage, "source")); err != nil {
		return "", fmt.Errorf("import source: %w", err)
	}
	project := Project{SchemaVersion: 1, GameID: id, Game: Game{FriendlyName: name, IsSteamGame: false}, Assets: map[string]Asset{}, Artifacts: []Artifact{}}
	if err := saveProject(stage, project); err != nil {
		return "", err
	}
	if err := os.MkdirAll(filepath.Join(stage, "artifacts"), 0o750); err != nil {
		return "", err
	}
	if err := os.MkdirAll(filepath.Join(stage, "manifests"), 0o750); err != nil {
		return "", err
	}
	if err := os.Rename(stage, directory); err != nil {
		return "", err
	}
	cleanup = false
	return directory, nil
}

func SetMetadata(directory, releaseDate string, appID uint32, nonSteam bool, developers, publishers, genres []string) error {
	return SetMetadataDetails(directory, MetadataDetails{
		ReleaseDate: releaseDate,
		SteamAppID:  appID,
		NonSteam:    nonSteam,
		Developers:  developers,
		Publishers:  publishers,
		Genres:      genres,
	})
}

func SetMetadataDetails(directory string, details MetadataDetails) error {
	project, err := loadProject(directory)
	if err != nil {
		return err
	}
	if details.NonSteam && details.SteamAppID != 0 {
		return fmt.Errorf("--non-steam and --steam-appid cannot be used together")
	}
	if details.ReleaseDate != "" {
		if _, err := time.Parse("2006-01-02", details.ReleaseDate); err != nil {
			return fmt.Errorf("release date must use YYYY-MM-DD: %w", err)
		}
		project.Game.ReleaseDate = details.ReleaseDate
	}
	if details.SteamAppID > 0 {
		project.Game.IsSteamGame = true
		project.Game.Steam = &SteamID{AppID: details.SteamAppID, StoreURL: fmt.Sprintf("https://store.steampowered.com/app/%d/", details.SteamAppID)}
	} else if details.NonSteam {
		project.Game.IsSteamGame = false
		project.Game.Steam = nil
	}
	project.Game.Developers = appendUnique(project.Game.Developers, details.Developers...)
	project.Game.Publishers = appendUnique(project.Game.Publishers, details.Publishers...)
	project.Game.Genres = appendUnique(project.Game.Genres, details.Genres...)
	project.Game.Categories = appendUnique(project.Game.Categories, details.Categories...)
	project.Game.Platforms = appendUnique(project.Game.Platforms, details.Platforms...)
	project.Game.GameModes = appendUnique(project.Game.GameModes, details.GameModes...)
	if details.ShortDescription != "" {
		project.Game.ShortDescription = details.ShortDescription
	}
	if details.Description != "" {
		project.Game.Description = details.Description
	}
	if details.AgeRating != "" {
		project.Game.AgeRating = details.AgeRating
	}
	if details.OfficialWebsite != "" {
		project.Game.OfficialWebsite = details.OfficialWebsite
	}
	if details.SystemRequirements != nil {
		project.Game.SystemRequirements = details.SystemRequirements
	}
	for _, source := range details.MetadataSources {
		source.Provider = strings.TrimSpace(source.Provider)
		source.URL = strings.TrimSpace(source.URL)
		source.RetrievedAt = strings.TrimSpace(source.RetrievedAt)
		if source.Provider == "" || source.URL == "" || source.RetrievedAt == "" {
			return fmt.Errorf("metadata sources require provider, URL and retrieved-at values")
		}
		if _, err := time.Parse(time.RFC3339, source.RetrievedAt); err != nil {
			return fmt.Errorf("metadata source %q has an invalid retrieved-at timestamp: %w", source.Provider, err)
		}
		project.MetadataSources = appendMetadataSource(project.MetadataSources, source)
	}
	return saveProject(directory, project)
}

func appendMetadataSource(existing []MetadataSource, source MetadataSource) []MetadataSource {
	for index, current := range existing {
		if current.Provider == source.Provider && current.URL == source.URL {
			existing[index] = source
			return existing
		}
	}
	return append(existing, source)
}

func appendUnique(existing []string, values ...string) []string {
	seen := make(map[string]struct{}, len(existing)+len(values))
	result := make([]string, 0, len(existing)+len(values))
	for _, item := range append(append([]string(nil), existing...), values...) {
		item = strings.TrimSpace(item)
		if item == "" {
			continue
		}
		if _, ok := seen[item]; ok {
			continue
		}
		seen[item] = struct{}{}
		result = append(result, item)
	}
	return result
}

func AddArtwork(directory, kind, source string) error {
	if kind != "poster" && kind != "header" && kind != "logo" && kind != "icon" && kind != "description" && kind != "screenshot" {
		return fmt.Errorf("unsupported artwork kind %q", kind)
	}
	info, err := os.Stat(source)
	if err != nil {
		return err
	}
	if !info.Mode().IsRegular() || info.Size() == 0 {
		return fmt.Errorf("artwork source must be a non-empty regular file")
	}
	extension := strings.ToLower(filepath.Ext(source))
	mimeType := ""
	switch extension {
	case ".webp":
		mimeType = "image/webp"
	case ".png":
		mimeType = "image/png"
	case ".jpg", ".jpeg":
		mimeType = "image/jpeg"
	case ".gif":
		mimeType = "image/gif"
	case ".bmp":
		mimeType = "image/bmp"
	case ".md":
		mimeType = "text/markdown"
	default:
		return fmt.Errorf("unsupported artwork extension %q", extension)
	}
	if kind == "description" && mimeType != "text/markdown" {
		return fmt.Errorf("description assets must be Markdown (.md)")
	}
	if kind != "description" && mimeType == "text/markdown" {
		return fmt.Errorf("%s artwork must be an image", kind)
	}
	name := kind + extension
	if kind == "screenshot" {
		name = fmt.Sprintf("screenshot-%03d%s", nextScreenshotNumber(directory), extension)
	}
	relative := "metadata_art/" + name
	destination := filepath.Join(directory, filepath.FromSlash(relative))
	if err := copyFile(source, destination); err != nil {
		return err
	}
	size, hash, err := shaFile(destination)
	if err != nil {
		return err
	}
	project, err := loadProject(directory)
	if err != nil {
		return err
	}
	if project.Assets == nil {
		project.Assets = map[string]Asset{}
	}
	if kind == "screenshot" {
		key := fmt.Sprintf("screenshot_%03d", nextScreenshotNumber(directory)-1)
		project.Assets[key] = Asset{Path: relative, MIMEType: mimeType, Size: size, SHA256: hash}
	} else {
		project.Assets[kind] = Asset{Path: relative, MIMEType: mimeType, Size: size, SHA256: hash}
		if kind == "description" {
			project.Game.DescriptionPath = relative
		}
	}
	return saveProject(directory, project)
}

func nextScreenshotNumber(directory string) int {
	entries, _ := os.ReadDir(filepath.Join(directory, "metadata_art"))
	count := 0
	for _, entry := range entries {
		if strings.HasPrefix(entry.Name(), "screenshot-") {
			count++
		}
	}
	return count + 1
}

func BuildProject(directory, output string, maxPartSize int64) (string, error) {
	project, err := loadProject(directory)
	if err != nil {
		return "", err
	}
	if len(project.Artifacts) == 0 {
		return "", fmt.Errorf("no packages are built; run build-base or add-addon/add-patch first")
	}
	if output == "" {
		output = filepath.Join(directory, "dist", project.GameID)
	}
	output, err = filepath.Abs(output)
	if err != nil {
		return "", err
	}
	parent := filepath.Dir(output)
	if err := os.MkdirAll(parent, 0o750); err != nil {
		return "", err
	}
	stage := output + fmt.Sprintf(".stage-%d", time.Now().UnixNano())
	if err := os.MkdirAll(stage, 0o750); err != nil {
		return "", err
	}
	cleanup := true
	defer func() {
		if cleanup {
			_ = os.RemoveAll(stage)
		}
	}()
	metadata := newGameMetadata(project)
	for _, asset := range project.Assets {
		clean, err := cleanRelative(asset.Path)
		if err != nil {
			return "", err
		}
		source := filepath.Join(directory, filepath.FromSlash(clean))
		size, hash, err := shaFile(source)
		if err != nil {
			return "", fmt.Errorf("artwork %s: %w", clean, err)
		}
		if size != asset.Size || !strings.EqualFold(hash, asset.SHA256) {
			return "", fmt.Errorf("artwork %s changed since it was added; run art add again", clean)
		}
		if err := copyFile(source, filepath.Join(stage, filepath.FromSlash(clean))); err != nil {
			return "", err
		}
	}
	for i := range metadata.Installation.Artifacts {
		item := &metadata.Installation.Artifacts[i]
		file, err := cleanRelative(item.File)
		if err != nil {
			return "", err
		}
		if filepath.Base(file) != file {
			return "", fmt.Errorf("artifact file must be a filename, got %q", file)
		}
		source := filepath.Join(directory, "artifacts", filepath.FromSlash(file))
		if err := copyFile(source, filepath.Join(stage, file)); err != nil {
			return "", fmt.Errorf("artifact %s archive: %w", item.ID, err)
		}
		manifestPath, err := cleanRelative(item.Install.WriteManifest)
		if err != nil {
			return "", err
		}
		if err := copyFile(filepath.Join(directory, filepath.FromSlash(manifestPath)), filepath.Join(stage, filepath.FromSlash(manifestPath))); err != nil {
			return "", fmt.Errorf("artifact %s write manifest: %w", item.ID, err)
		}
		// Size and hashes are re-read from the staged output before metadata is finalized.
		size, hash, err := shaFile(filepath.Join(stage, file))
		if err != nil {
			return "", err
		}
		item.Archive.SizeBytes = size
		item.Archive.SHA256 = hash
		if item.Kind == "base_package" && size > maxPartSize {
			return "", fmt.Errorf("base artifact %s is %d bytes, above the %d byte limit", item.ID, size, maxPartSize)
		}
	}
	metadataBytes, err := marshalJSON(metadata)
	if err != nil {
		return "", err
	}
	if err := atomicWrite(filepath.Join(stage, "metadata.json"), metadataBytes, 0o640); err != nil {
		return "", err
	}
	if err := ValidateGameDir(stage, project.GameID); err != nil {
		return "", fmt.Errorf("package validation failed: %w", err)
	}
	sum := sha256.Sum256(metadataBytes)
	receipt := PackageReceipt{SchemaVersion: 1, GameID: project.GameID, MetadataSHA256: hex.EncodeToString(sum[:]), BuiltAt: nowRFC3339()}
	for _, item := range metadata.Installation.Artifacts {
		size, hash, err := shaFile(filepath.Join(stage, item.File))
		if err != nil {
			return "", err
		}
		receipt.Artifacts = append(receipt.Artifacts, ReceiptArtifact{ID: item.ID, File: item.File, SizeBytes: size, SHA256: hash, WriteManifest: item.Install.WriteManifest})
	}
	receiptBytes, err := marshalJSON(receipt)
	if err != nil {
		return "", err
	}
	if err := schema.Validate("package-receipt-v1", receiptBytes); err != nil {
		return "", err
	}
	if err := atomicWrite(filepath.Join(stage, "package-receipt.json"), receiptBytes, 0o640); err != nil {
		return "", err
	}
	if err := replaceDirectory(stage, output); err != nil {
		return "", err
	}
	cleanup = false
	return output, nil
}

func replaceDirectory(stage, destination string) error {
	backup := destination + fmt.Sprintf(".backup-%d", time.Now().UnixNano())
	hadOld := false
	if _, err := os.Lstat(destination); err == nil {
		if err := os.Rename(destination, backup); err != nil {
			return err
		}
		hadOld = true
	} else if !os.IsNotExist(err) {
		return err
	}
	if err := os.Rename(stage, destination); err != nil {
		if hadOld {
			_ = os.Rename(backup, destination)
		}
		return err
	}
	if hadOld {
		_ = os.RemoveAll(backup)
	}
	return syncDirectory(filepath.Dir(destination))
}
