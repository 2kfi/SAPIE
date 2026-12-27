package packaging

import (
	"archive/tar"
	"archive/zip"
	"compress/gzip"
	"crypto/sha256"
	"encoding/hex"
	"errors"
	"fmt"
	"io"
	"os"
	"path"
	"path/filepath"
	"strings"
	"time"
)

const (
	maxSourceFiles       = 1_000_000
	maxExpandedBytes     = int64(1 << 40)
	maxCompressedArchive = int64(2_147_483_648)
)

func gameIDValid(value string) bool {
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

func cleanArchiveEntry(value string) (string, error) {
	for strings.HasPrefix(value, "./") {
		value = strings.TrimPrefix(value, "./")
	}
	if value == "" || value == "." {
		return ".", nil
	}
	return cleanRelative(value)
}

func cleanRelative(value string) (string, error) {
	if value == "" || strings.ContainsAny(value, "\\\x00:") || path.IsAbs(value) {
		return "", fmt.Errorf("unsafe relative path %q", value)
	}
	value = strings.TrimSuffix(value, "/")
	if value == "" {
		return ".", nil
	}
	clean := path.Clean(value)
	if clean != value || clean == "." || strings.HasPrefix(clean, "../") {
		return "", fmt.Errorf("unsafe relative path %q", value)
	}
	for _, part := range strings.Split(clean, "/") {
		if part == "" || part == "." || part == ".." || !validPortableSegment(part) {
			return "", fmt.Errorf("unsafe path segment in %q", value)
		}
	}
	return clean, nil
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

func shaFile(filePath string) (int64, string, error) {
	file, err := os.Open(filePath)
	if err != nil {
		return 0, "", err
	}
	defer file.Close()
	hash := sha256.New()
	size, err := io.Copy(hash, file)
	if err != nil {
		return 0, "", err
	}
	return size, hex.EncodeToString(hash.Sum(nil)), nil
}

func copyTree(source, destination string) error {
	root, err := filepath.Abs(source)
	if err != nil {
		return err
	}
	info, err := os.Lstat(root)
	if err != nil {
		return err
	}
	if !info.IsDir() {
		return fmt.Errorf("source %s is not a directory", source)
	}
	if info.Mode()&os.ModeSymlink != 0 {
		return fmt.Errorf("source directory must not be a symlink")
	}
	destinationAbs, err := filepath.Abs(destination)
	if err != nil {
		return err
	}
	relative, err := filepath.Rel(root, destinationAbs)
	if err != nil {
		return err
	}
	if relative == "." || (relative != ".." && !strings.HasPrefix(relative, ".."+string(filepath.Separator))) {
		return fmt.Errorf("destination must not be inside the imported source tree")
	}
	sourceRelative, err := filepath.Rel(destinationAbs, root)
	if err != nil {
		return err
	}
	if sourceRelative == "." || (sourceRelative != ".." && !strings.HasPrefix(sourceRelative, ".."+string(filepath.Separator))) {
		return fmt.Errorf("source must not be inside the destination tree")
	}
	if err := os.MkdirAll(destinationAbs, 0o750); err != nil {
		return err
	}
	count := 0
	return filepath.WalkDir(root, func(current string, entry os.DirEntry, walkErr error) error {
		if walkErr != nil {
			return walkErr
		}
		if current == root {
			return nil
		}
		count++
		if count > maxSourceFiles {
			return fmt.Errorf("source contains more than %d filesystem entries", maxSourceFiles)
		}
		info, err := entry.Info()
		if err != nil {
			return err
		}
		if info.Mode()&os.ModeSymlink != 0 {
			return fmt.Errorf("source contains a symlink: %s", current)
		}
		relative, err := filepath.Rel(root, current)
		if err != nil {
			return err
		}
		relative = filepath.ToSlash(relative)
		if _, err := cleanRelative(relative); err != nil {
			return err
		}
		target := filepath.Join(destination, filepath.FromSlash(relative))
		if entry.IsDir() {
			return os.MkdirAll(target, 0o750)
		}
		if !info.Mode().IsRegular() {
			return fmt.Errorf("unsupported source file type: %s", current)
		}
		if err := os.MkdirAll(filepath.Dir(target), 0o750); err != nil {
			return err
		}
		if err := copyFile(current, target); err != nil {
			return err
		}
		return os.Chmod(target, info.Mode().Perm())
	})
}

func importSource(source, destination string) error {
	extension := strings.ToLower(filepath.Ext(source))
	switch extension {
	case ".exe", ".msi", ".7z", ".rar", ".iso":
		return fmt.Errorf("source format %s is not parsed by SAPIE-package; extract it with the vendor's installer/tool first, then import the resulting directory", extension)
	}
	info, err := os.Stat(source)
	if err != nil {
		return err
	}
	if info.IsDir() {
		return copyTree(source, destination)
	}
	switch extension {
	case ".zip":
		return importZIP(source, destination)
	case ".tar":
		return importTAR(source, destination, false)
	case ".gz", ".tgz":
		if strings.HasSuffix(strings.ToLower(source), ".tar.gz") || extension == ".tgz" {
			return importTAR(source, destination, true)
		}
		return fmt.Errorf("unsupported .gz source; use a .tar.gz archive")
	default:
		return fmt.Errorf("unsupported source file %s; supported formats are directories, ZIP, TAR and TAR.GZ", source)
	}
}

func importZIP(source, destination string) error {
	reader, err := zip.OpenReader(source)
	if err != nil {
		return fmt.Errorf("open ZIP: %w", err)
	}
	defer reader.Close()
	if err := os.MkdirAll(destination, 0o750); err != nil {
		return err
	}
	var expanded int64
	count := 0
	for _, entry := range reader.File {
		count++
		if count > maxSourceFiles {
			return fmt.Errorf("ZIP contains more than %d entries", maxSourceFiles)
		}
		name, err := cleanArchiveEntry(filepath.ToSlash(entry.Name))
		if err != nil {
			return fmt.Errorf("ZIP entry %q: %w", entry.Name, err)
		}
		if name == "." {
			continue
		}
		mode := entry.Mode()
		if mode&os.ModeSymlink != 0 || (!mode.IsRegular() && !mode.IsDir()) {
			return fmt.Errorf("ZIP entry %q has an unsupported file type", entry.Name)
		}
		target := filepath.Join(destination, filepath.FromSlash(name))
		if mode.IsDir() || strings.HasSuffix(entry.Name, "/") {
			if err := os.MkdirAll(target, 0o750); err != nil {
				return err
			}
			continue
		}
		if entry.UncompressedSize64 > uint64(maxExpandedBytes) {
			return fmt.Errorf("ZIP entry %q is too large", entry.Name)
		}
		expanded += int64(entry.UncompressedSize64)
		if expanded > maxExpandedBytes {
			return fmt.Errorf("ZIP expands beyond the %d byte safety limit", maxExpandedBytes)
		}
		if err := os.MkdirAll(filepath.Dir(target), 0o750); err != nil {
			return err
		}
		in, err := entry.Open()
		if err != nil {
			return err
		}
		out, err := os.OpenFile(target, os.O_CREATE|os.O_EXCL|os.O_WRONLY, mode.Perm())
		if err != nil {
			in.Close()
			return err
		}
		written, copyErr := io.Copy(out, io.LimitReader(in, int64(entry.UncompressedSize64)+1))
		in.Close()
		closeErr := out.Close()
		if copyErr != nil {
			return copyErr
		}
		if closeErr != nil {
			return closeErr
		}
		if uint64(written) != entry.UncompressedSize64 {
			return fmt.Errorf("ZIP entry %q size does not match its header", entry.Name)
		}
		if err := os.Chmod(target, mode.Perm()); err != nil {
			return err
		}
	}
	return nil
}

func importTAR(source, destination string, compressed bool) error {
	file, err := os.Open(source)
	if err != nil {
		return err
	}
	defer file.Close()
	var input io.Reader = file
	var gzipReader *gzip.Reader
	if compressed {
		gzipReader, err = gzip.NewReader(file)
		if err != nil {
			return fmt.Errorf("open TAR.GZ: %w", err)
		}
		defer gzipReader.Close()
		input = gzipReader
	}
	reader := tar.NewReader(input)
	if err := os.MkdirAll(destination, 0o750); err != nil {
		return err
	}
	var expanded int64
	count := 0
	for {
		header, err := reader.Next()
		if errors.Is(err, io.EOF) {
			break
		}
		if err != nil {
			return fmt.Errorf("read TAR: %w", err)
		}
		count++
		if count > maxSourceFiles {
			return fmt.Errorf("TAR contains more than %d entries", maxSourceFiles)
		}
		name, err := cleanArchiveEntry(header.Name)
		if err != nil {
			return fmt.Errorf("TAR entry %q: %w", header.Name, err)
		}
		target := filepath.Join(destination, filepath.FromSlash(name))
		switch header.Typeflag {
		case tar.TypeDir:
			if err := os.MkdirAll(target, 0o750); err != nil {
				return err
			}
		case tar.TypeReg, tar.TypeRegA:
			if header.Size < 0 {
				return fmt.Errorf("TAR entry %q has a negative size", header.Name)
			}
			expanded += header.Size
			if expanded > maxExpandedBytes {
				return fmt.Errorf("TAR expands beyond the %d byte safety limit", maxExpandedBytes)
			}
			if err := os.MkdirAll(filepath.Dir(target), 0o750); err != nil {
				return err
			}
			out, err := os.OpenFile(target, os.O_CREATE|os.O_EXCL|os.O_WRONLY, os.FileMode(header.Mode)&0o777)
			if err != nil {
				return err
			}
			written, copyErr := io.CopyN(out, reader, header.Size)
			closeErr := out.Close()
			if copyErr != nil {
				return copyErr
			}
			if closeErr != nil {
				return closeErr
			}
			if written != header.Size {
				return fmt.Errorf("TAR entry %q is truncated", header.Name)
			}
		default:
			return fmt.Errorf("TAR entry %q uses unsupported type %d (links and special files are rejected)", header.Name, header.Typeflag)
		}
	}
	return nil
}

func listRegularFiles(root string) ([]string, error) {
	var files []string
	var total int64
	err := filepath.WalkDir(root, func(current string, entry os.DirEntry, walkErr error) error {
		if walkErr != nil {
			return walkErr
		}
		if current == root {
			return nil
		}
		info, err := entry.Info()
		if err != nil {
			return err
		}
		if info.Mode()&os.ModeSymlink != 0 {
			return fmt.Errorf("symlink is not permitted in a game source: %s", current)
		}
		if entry.IsDir() {
			return nil
		}
		if !info.Mode().IsRegular() {
			return fmt.Errorf("unsupported source entry: %s", current)
		}
		relative, err := filepath.Rel(root, current)
		if err != nil {
			return err
		}
		value := filepath.ToSlash(relative)
		if _, err := cleanRelative(value); err != nil {
			return err
		}
		total++
		if total > maxSourceFiles {
			return fmt.Errorf("source contains more than %d files", maxSourceFiles)
		}
		files = append(files, value)
		return nil
	})
	if err != nil {
		return nil, err
	}
	if len(files) == 0 {
		return nil, fmt.Errorf("source directory contains no files")
	}
	// WalkDir already sorts, but the explicit sort is part of the package format.
	sortStrings(files)
	return files, nil
}

func sortStrings(values []string) {
	for i := 1; i < len(values); i++ {
		for j := i; j > 0 && values[j] < values[j-1]; j-- {
			values[j], values[j-1] = values[j-1], values[j]
		}
	}
}

func fileEntry(sourceRoot, archivePath, outputPath string) (FileEntry, error) {
	size, digest, err := shaFile(filepath.Join(sourceRoot, filepath.FromSlash(archivePath)))
	if err != nil {
		return FileEntry{}, err
	}
	info, err := os.Stat(filepath.Join(sourceRoot, filepath.FromSlash(archivePath)))
	if err != nil {
		return FileEntry{}, err
	}
	return FileEntry{Path: outputPath, ArchivePath: archivePath, Type: "file", Size: size, SHA256: digest, Mode: uint32(info.Mode().Perm())}, nil
}

func isOldEnough(info os.FileInfo) bool {
	return !info.ModTime().After(time.Unix(0, 0))
}
