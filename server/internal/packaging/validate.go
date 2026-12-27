package packaging

import (
	"archive/tar"
	"compress/gzip"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"os"
	"path"
	"path/filepath"
	"sort"
	"strings"
	"time"

	"github.com/sapie/sapie/server/internal/schema"
)

type rawMetadata struct {
	SchemaVersion         int                    `json:"schema_version"`
	CompatibilityProfiles []CompatibilityProfile `json:"compatibility_profiles,omitempty"`
	GameID                string                 `json:"game_id"`
	Game                  Game                   `json:"game"`
	MetadataArt           struct {
		Assets map[string]json.RawMessage `json:"assets"`
	} `json:"metadata_art"`
	Installation struct {
		GameRoot          string     `json:"game_root"`
		RequiredArtifacts []string   `json:"required_artifacts"`
		Artifacts         []Artifact `json:"artifacts"`
	} `json:"installation"`
	ExecutionPolicy map[string]any `json:"execution_policy"`
}

func ValidateGameDir(directory, expectedID string) error {
	if !gameIDValid(expectedID) {
		return fmt.Errorf("game ID must be exactly six decimal digits")
	}
	metadataPath := filepath.Join(directory, "metadata.json")
	data, err := os.ReadFile(metadataPath)
	if err != nil {
		return fmt.Errorf("metadata.json: %w", err)
	}
	if err := schema.Validate("metadata-v1", data); err != nil {
		return fmt.Errorf("metadata.json schema: %w", err)
	}
	var metadata rawMetadata
	if err := json.Unmarshal(data, &metadata); err != nil {
		return err
	}
	if metadata.GameID != expectedID {
		return fmt.Errorf("metadata game_id %q does not match directory ID %q", metadata.GameID, expectedID)
	}
	if strings.TrimSpace(metadata.Game.FriendlyName) == "" {
		return fmt.Errorf("game.friendly_name is required")
	}
	if metadata.Installation.GameRoot != "${GAME_ROOT}" {
		return fmt.Errorf("installation.game_root must be ${GAME_ROOT}")
	}
	if err := validateExecutionPolicy(metadata.ExecutionPolicy); err != nil {
		return fmt.Errorf("execution_policy: %w", err)
	}
	if metadata.Game.IsSteamGame {
		if metadata.Game.Steam == nil || metadata.Game.Steam.AppID == 0 {
			return fmt.Errorf("Steam games require game.steam.appid")
		}
	} else if metadata.Game.Steam != nil {
		return fmt.Errorf("non-Steam games must omit game.steam")
	}
	if metadata.Game.ReleaseDate != "" {
		if len(metadata.Game.ReleaseDate) != 10 {
			return fmt.Errorf("game.release_date must use YYYY-MM-DD")
		}
	}
	assets, err := decodeAssets(metadata.MetadataArt.Assets)
	if err != nil {
		return err
	}
	if description, exists := assets["description"]; exists {
		if metadata.Game.DescriptionPath == "" || metadata.Game.DescriptionPath != description.Path {
			return fmt.Errorf("game.description_path must reference metadata_art.assets.description")
		}
		if description.MIMEType != "text/markdown" {
			return fmt.Errorf("metadata_art.assets.description must be Markdown")
		}
	}
	if metadata.Game.DescriptionPath != "" {
		clean, pathErr := cleanRelative(metadata.Game.DescriptionPath)
		if pathErr != nil || !strings.HasPrefix(clean, "metadata_art/") || filepath.Ext(clean) != ".md" {
			return fmt.Errorf("game.description_path is unsafe or is not a Markdown file")
		}
		description, exists := assets["description"]
		if !exists || description.Path != clean || description.MIMEType != "text/markdown" {
			return fmt.Errorf("game.description_path does not match the description asset descriptor")
		}
	}
	for name, asset := range assets {
		clean, err := cleanRelative(asset.Path)
		if err != nil || !strings.HasPrefix(clean, "metadata_art/") {
			return fmt.Errorf("metadata artwork %s has an unsafe path %q", name, asset.Path)
		}
		filePath := filepath.Join(directory, filepath.FromSlash(clean))
		info, err := os.Lstat(filePath)
		if err != nil {
			return fmt.Errorf("metadata artwork %s (%s): %w", name, clean, err)
		}
		if !info.Mode().IsRegular() || info.Mode()&os.ModeSymlink != 0 {
			return fmt.Errorf("metadata artwork %s is not a regular file", name)
		}
		size, hash, err := shaFile(filePath)
		if err != nil {
			return err
		}
		if size != asset.Size || !strings.EqualFold(hash, asset.SHA256) {
			return fmt.Errorf("metadata artwork %s size/hash mismatch", name)
		}
	}
	if len(metadata.Installation.Artifacts) == 0 {
		return fmt.Errorf("installation.artifacts must contain at least one artifact")
	}
	if len(metadata.Installation.RequiredArtifacts) == 0 {
		return fmt.Errorf("installation.required_artifacts must contain at least one artifact")
	}
	ids := make(map[string]Artifact, len(metadata.Installation.Artifacts))
	for _, item := range metadata.Installation.Artifacts {
		if item.ID == "" {
			return fmt.Errorf("artifact ID is empty")
		}
		if _, exists := ids[item.ID]; exists {
			return fmt.Errorf("duplicate artifact ID %q", item.ID)
		}
		ids[item.ID] = item
	}
	required := make(map[string]bool, len(metadata.Installation.RequiredArtifacts))
	for _, id := range metadata.Installation.RequiredArtifacts {
		if _, exists := ids[id]; !exists {
			return fmt.Errorf("required_artifacts references missing artifact %q", id)
		}
		if required[id] {
			return fmt.Errorf("duplicate required artifact %q", id)
		}
		required[id] = true
	}
	for id, item := range ids {
		if required[id] != item.RequiredForGameInstall {
			return fmt.Errorf("artifact %s required flag does not match installation.required_artifacts", id)
		}
		if err := validateArtifact(directory, item, ids, expectedID); err != nil {
			return err
		}
	}
	if err := validateDependencyGraphs(ids, required, expectedID); err != nil {
		return err
	}
	if err := validateBaseInstallConflicts(directory, ids); err != nil {
		return err
	}
	if err := validateCompatibilityProfiles(directory, metadata.CompatibilityProfiles, metadata.Installation.Artifacts); err != nil {
		return err
	}
	return nil
}

func validateExecutionPolicy(policy map[string]any) error {
	maximum, ok := policy["max_base_artifact_size_bytes"].(float64)
	if !ok || maximum != float64(maxCompressedArchive) {
		return fmt.Errorf("max_base_artifact_size_bytes must equal %d", maxCompressedArchive)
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

func decodeAssets(values map[string]json.RawMessage) (map[string]Asset, error) {
	result := map[string]Asset{}
	for name, raw := range values {
		if name == "screenshots" {
			var entries []Asset
			if err := json.Unmarshal(raw, &entries); err != nil {
				return nil, fmt.Errorf("metadata_art.assets.screenshots: %w", err)
			}
			for i, asset := range entries {
				result[fmt.Sprintf("screenshot_%03d", i+1)] = asset
			}
			continue
		}
		var asset Asset
		if err := json.Unmarshal(raw, &asset); err != nil {
			return nil, fmt.Errorf("metadata artwork %s: %w", name, err)
		}
		result[name] = asset
	}
	return result, nil
}

func validateArtifact(directory string, item Artifact, ids map[string]Artifact, gameID string) error {
	file, err := cleanRelative(item.File)
	if err != nil || filepath.Base(file) != file {
		return fmt.Errorf("artifact %s has unsafe filename %q", item.ID, item.File)
	}
	if item.Kind != "base_package" && item.Kind != "addon" && item.Kind != "patch" {
		return fmt.Errorf("artifact %s has unsupported kind %q", item.ID, item.Kind)
	}
	if item.Archive.Format != "tar.gz" || item.Archive.SizeBytes <= 0 || !isSHA256(item.Archive.SHA256) {
		return fmt.Errorf("artifact %s has incomplete archive metadata", item.ID)
	}
	if item.Archive.MaxSizeBytes > 0 && item.Archive.SizeBytes > item.Archive.MaxSizeBytes {
		return fmt.Errorf("artifact %s exceeds max_size_bytes", item.ID)
	}
	if item.Kind == "base_package" && (item.Archive.SizeBytes > maxCompressedArchive || (item.Archive.MaxSizeBytes > 0 && item.Archive.MaxSizeBytes > maxCompressedArchive)) {
		return fmt.Errorf("base artifact %s exceeds the 2 GiB compressed limit", item.ID)
	}
	archivePath := filepath.Join(directory, file)
	info, err := os.Lstat(archivePath)
	if err != nil {
		return fmt.Errorf("artifact %s archive: %w", item.ID, err)
	}
	if !info.Mode().IsRegular() || info.Mode()&os.ModeSymlink != 0 {
		return fmt.Errorf("artifact %s archive is not a regular file", item.ID)
	}
	size, hash, err := shaFile(archivePath)
	if err != nil {
		return err
	}
	if size != item.Archive.SizeBytes || !strings.EqualFold(hash, item.Archive.SHA256) {
		return fmt.Errorf("artifact %s archive size/hash mismatch", item.ID)
	}
	if item.Download.Priority < 0 || item.Download.Priority > 1000 {
		return fmt.Errorf("artifact %s download priority must be 0-1000", item.ID)
	}
	if item.Download.DependsOn == nil {
		return fmt.Errorf("artifact %s download.depends_on is required", item.ID)
	}
	for _, dependency := range item.Download.DependsOn {
		if dependency.Status != "verified" {
			return fmt.Errorf("artifact %s download dependency %s has unsupported status %q; only verified is supported", item.ID, dependency.ArtifactID, dependency.Status)
		}
		if _, ok := ids[dependency.ArtifactID]; !ok {
			return fmt.Errorf("artifact %s download dependency references missing artifact %q", item.ID, dependency.ArtifactID)
		}
	}
	if err := validateInstall(item); err != nil {
		return fmt.Errorf("artifact %s: %w", item.ID, err)
	}
	if err := schema.CheckConditionShape(item.Install.DependsOn, "artifact "+item.ID+" install.depends_on"); err != nil {
		return err
	}
	manifestPath, err := cleanRelative(item.Install.WriteManifest)
	if err != nil || !strings.HasPrefix(manifestPath, "manifests/") {
		return fmt.Errorf("artifact %s has unsafe write_manifest path", item.ID)
	}
	manifestBytes, err := os.ReadFile(filepath.Join(directory, filepath.FromSlash(manifestPath)))
	if err != nil {
		return fmt.Errorf("artifact %s write manifest: %w", item.ID, err)
	}
	if err := schema.Validate("artifact-files-v1", manifestBytes); err != nil {
		return fmt.Errorf("artifact %s write manifest schema: %w", item.ID, err)
	}
	var writeManifest FileManifest
	if err := json.Unmarshal(manifestBytes, &writeManifest); err != nil {
		return err
	}
	if writeManifest.ArtifactID != item.ID {
		return fmt.Errorf("artifact %s write manifest identifies artifact %s", item.ID, writeManifest.ArtifactID)
	}
	if len(writeManifest.Files) == 0 {
		return fmt.Errorf("artifact %s write manifest contains no files", item.ID)
	}

	// A source archive member may fan out to multiple install destinations for
	// explicit multi-step patches. Verify that each duplicate source entry has
	// identical content metadata, then pass one source record to verifyArchive.
	archivePaths := make(map[string]FileEntry, len(writeManifest.Files))
	outputPaths := make(map[string]struct{}, len(writeManifest.Files))
	var expandedOutputBytes int64
	for _, entry := range writeManifest.Files {
		archiveName := entry.ArchivePath
		if archiveName == "" {
			archiveName = entry.Path
		}
		cleanArchive, err := cleanRelative(archiveName)
		if err != nil {
			return fmt.Errorf("artifact %s manifest archive path %q: %w", item.ID, archiveName, err)
		}
		cleanOutput, err := cleanRelative(entry.Path)
		if err != nil {
			return fmt.Errorf("artifact %s manifest output path %q: %w", item.ID, entry.Path, err)
		}
		if entry.Size > maxExpandedBytes-expandedOutputBytes {
			return fmt.Errorf("artifact %s staged outputs exceed the expanded-size limit of %d bytes", item.ID, maxExpandedBytes)
		}
		expandedOutputBytes += entry.Size
		outputKey := strings.ToLower(filepath.ToSlash(cleanOutput))
		for existing := range outputPaths {
			if pathsConflict(outputKey, existing) {
				return fmt.Errorf("artifact %s manifest has conflicting output paths %s and %s", item.ID, existing, outputKey)
			}
		}
		outputPaths[outputKey] = struct{}{}

		archiveKey := strings.ToLower(filepath.ToSlash(cleanArchive))
		var sameSource *FileEntry
		for existingPath, existingEntry := range archivePaths {
			existingKey := strings.ToLower(filepath.ToSlash(existingPath))
			if existingKey == archiveKey {
				if existingPath != cleanArchive {
					return fmt.Errorf("artifact %s manifest uses case-colliding archive source paths %s and %s", item.ID, existingPath, cleanArchive)
				}
				copy := existingEntry
				sameSource = &copy
				break
			}
			if pathsConflict(archiveKey, existingKey) {
				return fmt.Errorf("artifact %s manifest has conflicting archive paths %s and %s", item.ID, existingPath, cleanArchive)
			}
		}
		if sameSource != nil {
			if sameSource.Size != entry.Size ||
				!strings.EqualFold(sameSource.SHA256, entry.SHA256) ||
				sameSource.Mode != entry.Mode ||
				sameSource.Type != entry.Type {
				return fmt.Errorf("artifact %s manifest gives archive member %s inconsistent content metadata", item.ID, cleanArchive)
			}
		} else {
			archivePaths[cleanArchive] = entry
		}

		mapped, mapErr := destinationPaths(cleanArchive, item.Install)
		if mapErr != nil {
			return fmt.Errorf("artifact %s destination for %s: %w", item.ID, cleanArchive, mapErr)
		}
		if len(mapped) == 0 {
			return fmt.Errorf("artifact %s archive path %s is not selected by its installation method", item.ID, cleanArchive)
		}
		matchedOutput := false
		for _, output := range mapped {
			if output == cleanOutput {
				matchedOutput = true
				break
			}
		}
		if !matchedOutput {
			return fmt.Errorf("artifact %s output path %s does not match its install destination", item.ID, cleanOutput)
		}
	}
	if err := verifyArchive(archivePath, item.ID, archivePaths); err != nil {
		return err
	}
	return nil
}



func validCompatibilityStatus(value string) bool {
	switch value {
	case "verified", "partial", "unsupported", "untested":
		return true
	default:
		return false
	}
}

func validateCompatibilityProfiles(directory string, profiles []CompatibilityProfile, artifacts []Artifact) error {
	seen := make(map[string]struct{}, len(profiles))
	artifactByID := make(map[string]Artifact, len(artifacts))
	for _, artifact := range artifacts {
		artifactByID[artifact.ID] = artifact
	}
	for _, profile := range profiles {
		if strings.TrimSpace(profile.ProfileID) == "" || strings.TrimSpace(profile.GameBuild) == "" {
			return fmt.Errorf("compatibility profiles require profile_id and game_build")
		}
		if _, exists := seen[profile.ProfileID]; exists {
			return fmt.Errorf("duplicate compatibility profile_id %q", profile.ProfileID)
		}
		seen[profile.ProfileID] = struct{}{}
		if !validCompatibilityStatus(profile.Status) {
			return fmt.Errorf("compatibility profile %s has invalid status %q", profile.ProfileID, profile.Status)
		}
		if _, err := time.Parse(time.RFC3339, profile.TestedAt); err != nil {
			return fmt.Errorf("compatibility profile %s tested_at must be RFC3339", profile.ProfileID)
		}
		if profile.OperatingSystem == "" ||
			(profile.ClientArchitecture != "x86" && profile.ClientArchitecture != "x64" && profile.ClientArchitecture != "arm64") ||
			(profile.ServerArchitecture != "x86" && profile.ServerArchitecture != "x64" && profile.ServerArchitecture != "arm64") {
			return fmt.Errorf("compatibility profile %s has an unsupported environment or architecture", profile.ProfileID)
		}
		if len(profile.InterfaceVersions) == 0 || len(profile.Features) == 0 || len(profile.ReproductionSteps) == 0 {
			return fmt.Errorf("compatibility profile %s requires interfaces, features, and reproduction_steps", profile.ProfileID)
		}
		for _, status := range []string{profile.Authentication, profile.Statistics, profile.Discovery, profile.Networking} {
			if !validCompatibilityStatus(status) {
				return fmt.Errorf("compatibility profile %s has invalid feature status %q", profile.ProfileID, status)
			}
		}
		for _, feature := range profile.Features {
			if strings.TrimSpace(feature.Name) == "" || !validCompatibilityStatus(feature.Status) || len(feature.Evidence) == 0 {
				return fmt.Errorf("compatibility profile %s has an incomplete feature record", profile.ProfileID)
			}
			for _, evidence := range feature.Evidence {
				if strings.TrimSpace(evidence) == "" {
					return fmt.Errorf("compatibility profile %s has empty feature evidence", profile.ProfileID)
				}
			}
		}
		if profile.Status == "verified" {
			if profile.Authentication != "verified" || profile.Statistics != "verified" ||
				profile.Discovery != "verified" || profile.Networking != "verified" {
				return fmt.Errorf("compatibility profile %s cannot be verified while a release area is not verified", profile.ProfileID)
			}
			for _, feature := range profile.Features {
				if feature.Status != "verified" {
					return fmt.Errorf("compatibility profile %s cannot be verified while feature %s is %s", profile.ProfileID, feature.Name, feature.Status)
				}
			}
		}
		path, err := cleanRelative(profile.Executable.Path)
		if err != nil || !isSHA256(profile.Executable.SHA256) {
			return fmt.Errorf("compatibility profile %s has an unsafe or incomplete executable identity", profile.ProfileID)
		}
		artifact, exists := artifactByID[profile.Executable.ArtifactID]
		if !exists {
			return fmt.Errorf("compatibility profile %s references missing executable artifact %q", profile.ProfileID, profile.Executable.ArtifactID)
		}
		manifestPath, err := cleanRelative(artifact.Install.WriteManifest)
		if err != nil {
			return fmt.Errorf("compatibility profile %s executable manifest path is invalid", profile.ProfileID)
		}
		manifestBytes, err := os.ReadFile(filepath.Join(directory, filepath.FromSlash(manifestPath)))
		if err != nil {
			return fmt.Errorf("compatibility profile %s executable manifest: %w", profile.ProfileID, err)
		}
		var manifest FileManifest
		if err := json.Unmarshal(manifestBytes, &manifest); err != nil {
			return fmt.Errorf("compatibility profile %s executable manifest: %w", profile.ProfileID, err)
		}
		matched := false
		for _, entry := range manifest.Files {
			if entry.Path == path && strings.EqualFold(entry.SHA256, profile.Executable.SHA256) {
				matched = true
				break
			}
		}
		if !matched {
			return fmt.Errorf("compatibility profile %s executable %s does not match artifact %s write manifest bytes", profile.ProfileID, path, artifact.ID)
		}
	}
	return nil
}

func validateInstall(item Artifact) error {
	install := item.Install
	if install.WriteManifest == "" {
		return fmt.Errorf("install.write_manifest is required")
	}
	switch install.Method {
	case "extract":
		if install.Destination == nil || len(install.Steps) > 0 {
			return fmt.Errorf("extract method requires one destination and no steps")
		}
		if install.Destination.Root != "game" {
			return fmt.Errorf("only the game installation root is supported")
		}
		if _, err := cleanDestination(install.Destination.Path); err != nil {
			return fmt.Errorf("invalid destination: %w", err)
		}
	case "steps":
		if install.Destination != nil || len(install.Steps) == 0 {
			return fmt.Errorf("steps method requires steps and no single destination")
		}
		for index, step := range install.Steps {
			if step.Method != "extract" {
				return fmt.Errorf("step %d uses unsupported method %q", index, step.Method)
			}
			if step.Destination.Root != "game" {
				return fmt.Errorf("step %d has unsupported destination root", index)
			}
			if _, err := cleanDestination(step.Source); err != nil {
				return fmt.Errorf("step %d source: %w", index, err)
			}
			if _, err := cleanDestination(step.Destination.Path); err != nil {
				return fmt.Errorf("step %d destination: %w", index, err)
			}
		}
	default:
		return fmt.Errorf("unsupported install method %q", install.Method)
	}
	return nil
}

func verifyArchive(archivePath, artifactID string, files map[string]FileEntry) error {
	file, err := os.Open(archivePath)
	if err != nil {
		return err
	}
	defer file.Close()
	gz, err := gzip.NewReader(file)
	if err != nil {
		return fmt.Errorf("artifact %s is not a valid gzip archive: %w", artifactID, err)
	}
	defer gz.Close()
	reader := tar.NewReader(gz)
	found := map[string]bool{}
	var expanded int64
	count := 0
	for {
		header, err := reader.Next()
		if err == io.EOF {
			break
		}
		if err != nil {
			return fmt.Errorf("artifact %s TAR: %w", artifactID, err)
		}
		count++
		if count > maxSourceFiles {
			return fmt.Errorf("artifact %s contains too many archive entries", artifactID)
		}
		name, err := cleanRelative(header.Name)
		if err != nil {
			return fmt.Errorf("artifact %s archive path %q is unsafe: %w", artifactID, header.Name, err)
		}
		switch header.Typeflag {
		case tar.TypeReg, tar.TypeRegA:
			entry, exists := files[name]
			if !exists {
				return fmt.Errorf("artifact %s archive contains unmanifested file %s", artifactID, name)
			}
			if found[name] {
				return fmt.Errorf("artifact %s archive contains duplicate file %s", artifactID, name)
			}
			if header.Size < 0 {
				return fmt.Errorf("artifact %s file %s has negative size", artifactID, name)
			}
			if header.Size != entry.Size {
				return fmt.Errorf("artifact %s file %s size differs from its write manifest", artifactID, name)
			}
			if entry.Mode != 0 && uint32(header.Mode&0o777) != entry.Mode {
				return fmt.Errorf("artifact %s file %s mode differs from its write manifest", artifactID, name)
			}
			hash := sha256.New()
			written, err := io.Copy(hash, io.LimitReader(reader, header.Size+1))
			if err != nil {
				return err
			}
			if written != header.Size {
				return fmt.Errorf("artifact %s file %s is truncated", artifactID, name)
			}
			if !strings.EqualFold(hex.EncodeToString(hash.Sum(nil)), entry.SHA256) {
				return fmt.Errorf("artifact %s file %s SHA-256 differs from its write manifest", artifactID, name)
			}
			found[name] = true
			expanded += written
			if expanded > maxExpandedBytes {
				return fmt.Errorf("artifact %s expands beyond the %d byte limit", artifactID, maxExpandedBytes)
			}
		default:
			return fmt.Errorf("artifact %s contains unsupported TAR entry %s (type %d)", artifactID, name, header.Typeflag)
		}
	}
	if len(found) != len(files) {
		for name := range files {
			if !found[name] {
				return fmt.Errorf("artifact %s write manifest references missing archive file %s", artifactID, name)
			}
		}
	}
	return nil
}

func validateDependencyGraphs(ids map[string]Artifact, required map[string]bool, gameID string) error {
	downloadEdges := map[string][]string{}
	installEdges := map[string][]string{}
	for id, item := range ids {
		for _, dependency := range item.Download.DependsOn {
			downloadEdges[id] = appendUnique(downloadEdges[id], dependency.ArtifactID)
		}
		var conditions []string
		if err := collectDependencyRefs(item.Install.DependsOn, ids, gameID, &conditions); err != nil {
			return fmt.Errorf("artifact %s: %w", id, err)
		}
		// A game-installed condition is a barrier over every required base artifact.
		for _, raw := range conditions {
			if strings.HasPrefix(raw, "game:") {
				for requiredID := range required {
					installEdges[id] = appendUnique(installEdges[id], requiredID)
				}
			} else if strings.HasPrefix(raw, "artifact:") {
				installEdges[id] = appendUnique(installEdges[id], strings.TrimPrefix(raw, "artifact:"))
			}
		}
	}
	if err := detectCycles(downloadEdges, "download"); err != nil {
		return err
	}
	if err := detectCycles(installEdges, "installation"); err != nil {
		return err
	}
	return nil
}

func collectDependencyRefs(expression any, ids map[string]Artifact, gameID string, refs *[]string) error {
	object, ok := expression.(map[string]any)
	if !ok {
		return fmt.Errorf("dependency expression must be an object")
	}
	for operator, raw := range object {
		if operator == "all" || operator == "any" {
			children, ok := raw.([]any)
			if !ok {
				return fmt.Errorf("%s must be an array", operator)
			}
			for _, child := range children {
				condition, ok := child.(map[string]any)
				if !ok {
					return fmt.Errorf("dependency condition must be an object")
				}
				if _, nested := condition["all"]; nested {
					if err := collectDependencyRefs(condition, ids, gameID, refs); err != nil {
						return err
					}
					continue
				}
				if _, nested := condition["any"]; nested {
					if err := collectDependencyRefs(condition, ids, gameID, refs); err != nil {
						return err
					}
					continue
				}
				kind, _ := condition["type"].(string)
				switch kind {
				case "artifact":
					id, _ := condition["artifact_id"].(string)
					if _, exists := ids[id]; !exists {
						return fmt.Errorf("installation dependency references missing artifact %q", id)
					}
					*refs = append(*refs, "artifact:"+id)
				case "game":
					id, _ := condition["game_id"].(string)
					if id != gameID {
						return fmt.Errorf("installation dependency references game %q, expected %q", id, gameID)
					}
					*refs = append(*refs, "game:"+id)
				default:
					return fmt.Errorf("dependency type must be game or artifact")
				}
			}
		} else {
			return fmt.Errorf("unsupported dependency operator %q", operator)
		}
	}
	return nil
}

func detectCycles(edges map[string][]string, label string) error {
	const (
		white = 0
		gray  = 1
		black = 2
	)
	state := map[string]int{}
	var visit func(string) error
	visit = func(node string) error {
		if state[node] == gray {
			return fmt.Errorf("%s dependency cycle contains %s", label, node)
		}
		if state[node] == black {
			return nil
		}
		state[node] = gray
		for _, next := range edges[node] {
			if err := visit(next); err != nil {
				return err
			}
		}
		state[node] = black
		return nil
	}
	keys := make([]string, 0, len(edges))
	for key := range edges {
		keys = append(keys, key)
	}
	sort.Strings(keys)
	for _, key := range keys {
		if state[key] == white {
			if err := visit(key); err != nil {
				return err
			}
		}
	}
	return nil
}

func pathsConflict(left, right string) bool {
	left = strings.ToLower(left)
	right = strings.ToLower(right)
	return left == right || strings.HasPrefix(left, right+"/") || strings.HasPrefix(right, left+"/")
}

func validateBaseInstallConflicts(directory string, ids map[string]Artifact) error {
	type owner struct{ artifact, path string }
	seen := []owner{}
	for id, item := range ids {
		if item.Kind != "base_package" || !item.RequiredForGameInstall {
			continue
		}
		data, err := os.ReadFile(filepath.Join(directory, filepath.FromSlash(item.Install.WriteManifest)))
		if err != nil {
			return err
		}
		var manifest FileManifest
		if err := json.Unmarshal(data, &manifest); err != nil {
			return err
		}
		for _, entry := range manifest.Files {
			current := strings.ToLower(path.Clean(entry.Path))
			for _, previous := range seen {
				prior := strings.ToLower(path.Clean(previous.path))
				if current == prior || strings.HasPrefix(current, prior+"/") || strings.HasPrefix(prior, current+"/") {
					return fmt.Errorf("base packages %s and %s have conflicting output paths %s and %s", previous.artifact, id, previous.path, entry.Path)
				}
			}
			seen = append(seen, owner{id, entry.Path})
		}
	}
	return nil
}

func isSHA256(value string) bool {
	if len(value) != 64 {
		return false
	}
	for _, char := range value {
		if !(char >= '0' && char <= '9' || char >= 'a' && char <= 'f' || char >= 'A' && char <= 'F') {
			return false
		}
	}
	return true
}
