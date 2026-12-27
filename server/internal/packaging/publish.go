package packaging

import (
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"sort"
	"time"

	"github.com/sapie/sapie/server/internal/library"
	"github.com/sapie/sapie/server/internal/schema"
)

func PublishGame(libraryRoot, gameDirectory, id string, update bool) error {
	if !gameIDValid(id) {
		return fmt.Errorf("game ID must be exactly six decimal digits")
	}
	if err := ValidateGameDir(gameDirectory, id); err != nil {
		return fmt.Errorf("refusing to publish invalid game: %w", err)
	}
	root, err := filepath.Abs(libraryRoot)
	if err != nil {
		return err
	}
	if err := os.MkdirAll(root, 0o750); err != nil {
		return err
	}
	root, err = filepath.EvalSymlinks(root)
	if err != nil {
		return err
	}
	if err := library.EnsureCatalog(root); err != nil {
		return fmt.Errorf("prepare library catalogue: %w", err)
	}
	stage := filepath.Join(root, fmt.Sprintf(".publish-%s-%d", id, time.Now().UnixNano()))
	if err := copyTree(gameDirectory, stage); err != nil {
		_ = os.RemoveAll(stage)
		return fmt.Errorf("stage game files: %w", err)
	}
	stageReady := false
	defer func() {
		if !stageReady {
			_ = os.RemoveAll(stage)
		}
	}()
	if err := ValidateGameDir(stage, id); err != nil {
		return fmt.Errorf("staged package validation failed: %w", err)
	}
	metadataBytes, err := os.ReadFile(filepath.Join(stage, "metadata.json"))
	if err != nil {
		return err
	}
	var metadata rawMetadata
	if err := json.Unmarshal(metadataBytes, &metadata); err != nil {
		return err
	}
	poster := ""
	if asset, ok := decodeAssets(metadata.MetadataArt.Assets); ok == nil {
		if cover, exists := asset["poster"]; exists {
			poster = id + "/" + cover.Path
		}
	}
	indexPath := filepath.Join(root, "library.json")
	var catalog Catalog
	indexBytes, readErr := os.ReadFile(indexPath)
	previousIndex := append([]byte(nil), indexBytes...)
	indexExisted := readErr == nil
	switch {
	case readErr == nil:
		if err := schema.Validate("library-v1", indexBytes); err != nil {
			return fmt.Errorf("existing library.json is invalid: %w", err)
		}
		if err := json.Unmarshal(indexBytes, &catalog); err != nil {
			return err
		}
	case os.IsNotExist(readErr):
		return fmt.Errorf("%s disappeared after initialization; retry the publish", filepath.Base(indexPath))
	default:
		return readErr
	}
	found := -1
	for position, game := range catalog.Games {
		if game.ID == id {
			found = position
			break
		}
	}
	if found >= 0 && !update {
		return fmt.Errorf("game ID %s is already published; pass --update to replace it", id)
	}
	entry := CatalogGame{ID: id, Name: metadata.Game.FriendlyName, Metadata: id + "/metadata.json", Poster: poster}
	if found >= 0 {
		catalog.Games[found] = entry
	} else {
		catalog.Games = append(catalog.Games, entry)
	}
	sort.Slice(catalog.Games, func(i, j int) bool { return catalog.Games[i].ID < catalog.Games[j].ID })
	catalog.LibraryRevision++
	catalog.UpdatedAt = time.Now().UTC().Format(time.RFC3339)
	nextIndex, err := marshalJSON(catalog)
	if err != nil {
		return err
	}
	if err := schema.Validate("library-v1", nextIndex); err != nil {
		return fmt.Errorf("new catalog is invalid: %w", err)
	}

	destination := filepath.Join(root, id)
	backup := filepath.Join(root, fmt.Sprintf(".previous-%s-%d", id, time.Now().UnixNano()))
	hadPrevious := false
	if _, err := os.Lstat(destination); err == nil {
		if !update {
			return fmt.Errorf("game directory %s already exists; pass --update to replace it", destination)
		}
		if err := os.Rename(destination, backup); err != nil {
			return fmt.Errorf("move existing game aside: %w", err)
		}
		hadPrevious = true
	} else if !os.IsNotExist(err) {
		return err
	}
	if err := os.Rename(stage, destination); err != nil {
		if hadPrevious {
			_ = os.Rename(backup, destination)
		}
		return fmt.Errorf("install staged game directory: %w", err)
	}
	stageReady = true
	if err := atomicWrite(indexPath, nextIndex, 0o640); err != nil {
		_ = os.RemoveAll(destination)
		if hadPrevious {
			_ = os.Rename(backup, destination)
		}
		if indexExisted {
			_ = atomicWrite(indexPath, previousIndex, 0o640)
		} else {
			_ = os.Remove(indexPath)
		}
		return fmt.Errorf("publish catalog index: %w", err)
	}
	if hadPrevious {
		_ = os.RemoveAll(backup)
	}
	return nil
}
