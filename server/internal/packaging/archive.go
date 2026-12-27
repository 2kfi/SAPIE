package packaging

import (
	"archive/tar"
	"compress/gzip"
	"fmt"
	"io"
	"os"
	"path"
	"path/filepath"
	"strings"
	"time"
)

const archiveReserveFloor = int64(128 * 1024)

type fileGroup struct {
	files []string
	size  int64
}

func splitFiles(sourceRoot string, files []string, limit int64) ([][]string, error) {
	if limit <= 0 || limit > maxCompressedArchive {
		return nil, fmt.Errorf("maximum package size must be between 1 byte and 2 GiB")
	}
	reserve := limit/100 + archiveReserveFloor
	if limit < archiveReserveFloor*4 {
		reserve = limit / 16
	}
	budget := limit - reserve
	if budget <= 0 {
		return nil, fmt.Errorf("maximum package size is too small")
	}
	var groups []fileGroup
	current := fileGroup{}
	for _, name := range files {
		info, err := os.Stat(filepath.Join(sourceRoot, filepath.FromSlash(name)))
		if err != nil {
			return nil, err
		}
		estimate := info.Size() + 512 // one USTAR header per file
		if estimate > budget {
			if len(current.files) > 0 {
				groups = append(groups, current)
				current = fileGroup{}
			}
			// Files are never split. Give an oversized source file its own archive
			// and enforce the real compressed limit after gzip has completed.
			groups = append(groups, fileGroup{files: []string{name}, size: estimate})
			continue
		}
		if current.size > 0 && current.size+estimate > budget {
			groups = append(groups, current)
			current = fileGroup{}
		}
		current.files = append(current.files, name)
		current.size += estimate
	}
	if len(current.files) > 0 {
		groups = append(groups, current)
	}
	result := make([][]string, 0, len(groups))
	for _, group := range groups {
		result = append(result, group.files)
	}
	return result, nil
}

func writeArchive(sourceRoot, output string, files []string) (int64, string, error) {
	if len(files) == 0 {
		return 0, "", fmt.Errorf("cannot create an empty artifact")
	}
	if err := os.MkdirAll(filepath.Dir(output), 0o750); err != nil {
		return 0, "", err
	}
	temp := output + ".tmp"
	_ = os.Remove(temp)
	file, err := os.OpenFile(temp, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0o640)
	if err != nil {
		return 0, "", err
	}
	compressed, err := gzip.NewWriterLevel(file, gzip.DefaultCompression)
	if err != nil {
		file.Close()
		os.Remove(temp)
		return 0, "", err
	}
	compressed.Header.ModTime = time.Unix(0, 0)
	compressed.Header.Name = ""
	compressed.Header.Comment = ""
	compressed.Header.OS = 255
	writer := tar.NewWriter(compressed)
	for _, name := range files {
		clean, err := cleanRelative(name)
		if err != nil {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", err
		}
		source := filepath.Join(sourceRoot, filepath.FromSlash(clean))
		info, err := os.Lstat(source)
		if err != nil {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", err
		}
		if !info.Mode().IsRegular() || info.Mode()&os.ModeSymlink != 0 {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", fmt.Errorf("refusing to archive non-regular file %q", clean)
		}
		header := &tar.Header{
			Name: clean, Mode: int64(info.Mode().Perm()), Size: info.Size(),
			ModTime: time.Unix(0, 0), AccessTime: time.Unix(0, 0), ChangeTime: time.Unix(0, 0),
			Typeflag: tar.TypeReg, Format: tar.FormatPAX,
		}
		if err := writer.WriteHeader(header); err != nil {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", err
		}
		input, err := os.Open(source)
		if err != nil {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", err
		}
		written, copyErr := io.CopyN(writer, input, info.Size())
		closeErr := input.Close()
		if copyErr != nil {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", copyErr
		}
		if closeErr != nil {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", closeErr
		}
		if written != info.Size() {
			writer.Close()
			compressed.Close()
			file.Close()
			os.Remove(temp)
			return 0, "", fmt.Errorf("source file %q changed while packaging", clean)
		}
	}
	if err := writer.Close(); err != nil {
		compressed.Close()
		file.Close()
		os.Remove(temp)
		return 0, "", err
	}
	if err := compressed.Close(); err != nil {
		file.Close()
		os.Remove(temp)
		return 0, "", err
	}
	if err := file.Sync(); err != nil {
		file.Close()
		os.Remove(temp)
		return 0, "", err
	}
	if err := file.Close(); err != nil {
		os.Remove(temp)
		return 0, "", err
	}
	if err := os.Rename(temp, output); err != nil {
		os.Remove(temp)
		return 0, "", err
	}
	return shaFile(output)
}

func destinationPaths(archivePath string, install Install) ([]string, error) {
	if install.Method == "extract" {
		if install.Destination == nil {
			return nil, fmt.Errorf("extract artifact has no destination")
		}
		dest, err := cleanDestination(install.Destination.Path)
		if err != nil {
			return nil, err
		}
		combined := dest
		if dest == "." {
			combined = archivePath
		} else {
			combined = path.Join(dest, archivePath)
		}
		clean, err := cleanRelative(combined)
		if err != nil {
			return nil, err
		}
		return []string{clean}, nil
	}
	if install.Method != "steps" {
		return nil, fmt.Errorf("unsupported installation method %q", install.Method)
	}
	var outputs []string
	for _, step := range install.Steps {
		source, err := cleanDestination(step.Source)
		if err != nil {
			return nil, err
		}
		archivePath = path.Clean(archivePath)
		matches := source == "." || archivePath == source || strings.HasPrefix(archivePath, source+"/")
		if !matches {
			continue
		}
		relative := archivePath
		if source != "." {
			relative = strings.TrimPrefix(strings.TrimPrefix(archivePath, source), "/")
		}
		destination, err := cleanDestination(step.Destination.Path)
		if err != nil {
			return nil, err
		}
		combined := relative
		if destination != "." {
			combined = path.Join(destination, relative)
		}
		clean, err := cleanRelative(combined)
		if err != nil {
			return nil, err
		}
		outputs = append(outputs, clean)
	}
	if len(outputs) == 0 {
		return nil, fmt.Errorf("archive path %q is not selected by any installation step", archivePath)
	}
	return outputs, nil
}

func cleanDestination(value string) (string, error) {
	if value == "." {
		return ".", nil
	}
	return cleanRelative(value)
}

func writeArtifact(sourceRoot, packageRoot, id, file, kind string, required bool, files []string, install Install, priority int, maxSize int64) (Artifact, error) {
	archivePath, err := cleanRelative(file)
	if err != nil {
		return Artifact{}, err
	}
	manifestPath := "manifests/" + id + ".files.json"
	if _, err := cleanRelative(manifestPath); err != nil {
		return Artifact{}, err
	}
	manifest := FileManifest{SchemaVersion: 1, ArtifactID: id}
	for _, sourcePath := range files {
		outputPaths, err := destinationPaths(sourcePath, install)
		if err != nil {
			return Artifact{}, fmt.Errorf("artifact %s file %s: %w", id, sourcePath, err)
		}
		if len(outputPaths) == 0 {
			return Artifact{}, fmt.Errorf("artifact %s file %s is not selected by any installation step", id, sourcePath)
		}
		for _, outputPath := range outputPaths {
			entry, err := fileEntry(sourceRoot, sourcePath, outputPath)
			if err != nil {
				return Artifact{}, err
			}
			manifest.Files = append(manifest.Files, entry)
		}
	}
	sortFileEntries(manifest.Files)
	artifactPath := filepath.Join(packageRoot, filepath.FromSlash(archivePath))
	archiveSize, archiveHash, err := writeArchive(sourceRoot, artifactPath, files)
	if err != nil {
		return Artifact{}, err
	}
	if maxSize > 0 && archiveSize > maxSize {
		_ = os.Remove(artifactPath)
		return Artifact{}, fmt.Errorf("artifact %s compressed to %d bytes, exceeding the %d byte limit", id, archiveSize, maxSize)
	}
	manifestBytes, err := marshalJSON(manifest)
	if err != nil {
		return Artifact{}, err
	}
	manifestOutput := filepath.Join(packageRoot, filepath.FromSlash(manifestPath))
	if err := atomicWrite(manifestOutput, manifestBytes, 0o640); err != nil {
		return Artifact{}, err
	}
	item := Artifact{
		ID: id, File: archivePath, Kind: kind, RequiredForGameInstall: required,
		Archive:  Archive{Format: "tar.gz", SizeBytes: archiveSize, SHA256: archiveHash, MaxSizeBytes: maxSize},
		Download: Download{Priority: priority, DependsOn: []DownloadDependency{}},
		Install:  install,
	}
	if item.Install.DependsOn == nil {
		item.Install.DependsOn = map[string]any{"all": []any{}}
	}
	item.Install.WriteManifest = manifestPath
	return item, nil
}

func sortFileEntries(entries []FileEntry) {
	for i := 1; i < len(entries); i++ {
		for j := i; j > 0 && entries[j].Path < entries[j-1].Path; j-- {
			entries[j], entries[j-1] = entries[j-1], entries[j]
		}
	}
}
