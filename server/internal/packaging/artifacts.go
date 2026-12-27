package packaging

import (
	"fmt"
	"os"
	"path/filepath"
	"regexp"
	"strings"
	"time"
)

var artifactIDPattern = regexp.MustCompile(`^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$`)

func BuildBase(directory string, maxPartSize int64) error {
	project, err := loadProject(directory)
	if err != nil {
		return err
	}
	sourceRoot := filepath.Join(directory, "source")
	files, err := listRegularFiles(sourceRoot)
	if err != nil {
		return err
	}
	groups, err := splitFiles(sourceRoot, files, maxPartSize)
	if err != nil {
		return err
	}

	stageRoot := filepath.Join(filepath.Dir(directory), fmt.Sprintf(".sapie-package-build-%s-%d", project.GameID, time.Now().UnixNano()))
	if err := os.MkdirAll(filepath.Join(stageRoot, "artifacts"), 0o750); err != nil {
		return err
	}
	if err := os.MkdirAll(filepath.Join(stageRoot, "manifests"), 0o750); err != nil {
		_ = os.RemoveAll(stageRoot)
		return err
	}
	defer os.RemoveAll(stageRoot)

	var newArtifacts []Artifact
	for index, group := range groups {
		sequence := index + 1
		id := fmt.Sprintf("base-%03d", sequence)
		file := fmt.Sprintf("game-package-%03d.tar.gz", sequence)
		install := Install{
			Method:      "extract",
			Destination: &Destination{Root: "game", Path: "."},
			DependsOn:   map[string]any{"all": []any{}},
		}
		item, err := writeArtifact(sourceRoot, stageRoot, id, "artifacts/"+file, "base_package", true, group, install, 100, maxPartSize)
		if err != nil {
			return fmt.Errorf("build %s: %w", id, err)
		}
		item.File = file
		newArtifacts = append(newArtifacts, item)
	}

	mergedRoot := filepath.Join(stageRoot, "merged")
	mergedArtifacts := filepath.Join(mergedRoot, "artifacts")
	mergedManifests := filepath.Join(mergedRoot, "manifests")
	if err := os.MkdirAll(mergedArtifacts, 0o750); err != nil {
		return err
	}
	if err := os.MkdirAll(mergedManifests, 0o750); err != nil {
		return err
	}

	var retained []Artifact
	for _, old := range project.Artifacts {
		if old.Kind == "base_package" {
			continue
		}
		retained = append(retained, old)
		if err := copyFile(filepath.Join(directory, "artifacts", filepath.FromSlash(old.File)), filepath.Join(mergedArtifacts, filepath.FromSlash(old.File))); err != nil {
			return fmt.Errorf("preserve artifact %s: %w", old.ID, err)
		}
		if err := copyFile(filepath.Join(directory, filepath.FromSlash(old.Install.WriteManifest)), filepath.Join(mergedManifests, filepath.Base(old.Install.WriteManifest))); err != nil {
			return fmt.Errorf("preserve manifest for artifact %s: %w", old.ID, err)
		}
	}
	for _, item := range newArtifacts {
		if err := copyFile(filepath.Join(stageRoot, "artifacts", item.File), filepath.Join(mergedArtifacts, item.File)); err != nil {
			return err
		}
		if err := copyFile(filepath.Join(stageRoot, filepath.FromSlash(item.Install.WriteManifest)), filepath.Join(mergedManifests, filepath.Base(item.Install.WriteManifest))); err != nil {
			return err
		}
	}

	configPath := filepath.Join(directory, "package-config.json")
	originalConfig, err := os.ReadFile(configPath)
	if err != nil {
		return err
	}
	backupRoot := filepath.Join(stageRoot, "backup")
	if err := os.MkdirAll(backupRoot, 0o750); err != nil {
		return err
	}
	artifactsPath := filepath.Join(directory, "artifacts")
	manifestsPath := filepath.Join(directory, "manifests")
	backupArtifacts := filepath.Join(backupRoot, "artifacts")
	backupManifests := filepath.Join(backupRoot, "manifests")
	hadArtifacts, hadManifests := false, false
	movedNewArtifacts, movedNewManifests := false, false
	rollback := func() {
		if movedNewArtifacts {
			_ = os.RemoveAll(artifactsPath)
		}
		if movedNewManifests {
			_ = os.RemoveAll(manifestsPath)
		}
		if hadArtifacts {
			_ = os.Rename(backupArtifacts, artifactsPath)
		}
		if hadManifests {
			_ = os.Rename(backupManifests, manifestsPath)
		}
		_ = atomicWrite(configPath, originalConfig, 0o640)
	}
	if _, err := os.Lstat(artifactsPath); err == nil {
		if err := os.Rename(artifactsPath, backupArtifacts); err != nil {
			return err
		}
		hadArtifacts = true
	} else if !os.IsNotExist(err) {
		return err
	}
	if _, err := os.Lstat(manifestsPath); err == nil {
		if err := os.Rename(manifestsPath, backupManifests); err != nil {
			if hadArtifacts {
				_ = os.Rename(backupArtifacts, artifactsPath)
			}
			return err
		}
		hadManifests = true
	} else if !os.IsNotExist(err) {
		if hadArtifacts {
			_ = os.Rename(backupArtifacts, artifactsPath)
		}
		return err
	}
	if err := os.Rename(mergedArtifacts, artifactsPath); err != nil {
		rollback()
		return fmt.Errorf("activate artifact files: %w", err)
	}
	movedNewArtifacts = true
	if err := os.Rename(mergedManifests, manifestsPath); err != nil {
		rollback()
		return fmt.Errorf("activate artifact manifests: %w", err)
	}
	movedNewManifests = true

	project.Artifacts = append(retained, newArtifacts...)
	if err := saveProject(directory, project); err != nil {
		rollback()
		return fmt.Errorf("save rebuilt package configuration: %w", err)
	}
	return nil
}

func AddExtraArtifact(directory, kind, id, source, destination string, steps []string, requires, downloadRequires []string, overwrite bool) error {
	if kind != "addon" && kind != "patch" {
		return fmt.Errorf("artifact kind must be addon or patch")
	}
	if !artifactIDPattern.MatchString(id) {
		return fmt.Errorf("artifact ID %q must use letters, digits, dot, underscore or hyphen", id)
	}
	project, err := loadProject(directory)
	if err != nil {
		return err
	}
	for _, existing := range project.Artifacts {
		if existing.ID == id {
			return fmt.Errorf("artifact ID %q already exists", id)
		}
	}
	workSource := filepath.Join(directory, ".import-"+id)
	_ = os.RemoveAll(workSource)
	if err := importSource(source, workSource); err != nil {
		return fmt.Errorf("import %s source: %w", kind, err)
	}
	defer os.RemoveAll(workSource)
	files, err := listRegularFiles(workSource)
	if err != nil {
		return err
	}
	install := Install{DependsOn: map[string]any{"all": []any{}}, Overwrite: overwrite}
	if len(steps) > 0 {
		install.Method = "steps"
		for index, stepValue := range steps {
			sourcePath, destinationPath, ok := strings.Cut(stepValue, "=")
			if !ok {
				return fmt.Errorf("--step %d must use archive-source=destination", index+1)
			}
			sourcePath, err = cleanDestination(strings.TrimSpace(sourcePath))
			if err != nil {
				return fmt.Errorf("--step %d source: %w", index+1, err)
			}
			destinationPath, err = cleanDestination(strings.TrimSpace(destinationPath))
			if err != nil {
				return fmt.Errorf("--step %d destination: %w", index+1, err)
			}
			install.Steps = append(install.Steps, InstallStep{Method: "extract", Source: sourcePath, Destination: Destination{Root: "game", Path: destinationPath}})
		}
	} else {
		install.Method = "extract"
		destination, err = cleanDestination(destination)
		if err != nil {
			return fmt.Errorf("destination: %w", err)
		}
		install.Destination = &Destination{Root: "game", Path: destination}
	}
	conditions, err := parseRequirements(project.GameID, requires)
	if err != nil {
		return err
	}
	install.DependsOn = map[string]any{"all": conditions}
	downloadDependencies, err := parseDownloadRequirements(downloadRequires)
	if err != nil {
		return err
	}
	priority := 80
	file := "game-addon-" + strings.TrimPrefix(id, "addon-") + ".tar.gz"
	if kind == "patch" {
		priority = 70
		file = "patch-" + strings.TrimPrefix(id, "patch-") + ".tar.gz"
	}
	item, err := writeArtifact(workSource, directory, id, "artifacts/"+file, kind, false, files, install, priority, 0)
	if err != nil {
		return err
	}
	item.Download.DependsOn = downloadDependencies
	item.File = file
	project.Artifacts = append(project.Artifacts, item)
	return saveProject(directory, project)
}

func parseDownloadRequirements(values []string) ([]DownloadDependency, error) {
	dependencies := make([]DownloadDependency, 0, len(values))
	seen := map[string]struct{}{}
	for _, value := range values {
		parts := strings.Split(value, ":")
		if len(parts) != 3 || parts[0] != "artifact" || parts[2] != "verified" || !artifactIDPattern.MatchString(parts[1]) {
			return nil, fmt.Errorf("invalid download dependency %q; use artifact:ID:verified", value)
		}
		if _, exists := seen[parts[1]]; exists {
			return nil, fmt.Errorf("duplicate download dependency %q", parts[1])
		}
		seen[parts[1]] = struct{}{}
		dependencies = append(dependencies, DownloadDependency{ArtifactID: parts[1], Status: parts[2]})
	}
	return dependencies, nil
}

func parseRequirements(gameID string, values []string) ([]any, error) {
	conditions := make([]any, 0, len(values))
	for _, value := range values {
		switch {
		case value == "game:installed":
			conditions = append(conditions, map[string]any{"type": "game", "game_id": gameID, "status": "installed"})
		case strings.HasPrefix(value, "artifact:"):
			parts := strings.Split(value, ":")
			if len(parts) != 3 || parts[2] != "installed" || !artifactIDPattern.MatchString(parts[1]) {
				return nil, fmt.Errorf("invalid dependency %q; use artifact:ID:installed", value)
			}
			conditions = append(conditions, map[string]any{"type": "artifact", "artifact_id": parts[1], "status": "installed"})
		default:
			return nil, fmt.Errorf("invalid dependency %q; use game:installed or artifact:ID:installed", value)
		}
	}
	return conditions, nil
}
