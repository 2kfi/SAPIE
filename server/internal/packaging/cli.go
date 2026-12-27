package packaging

import (
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"strconv"
	"strings"
)

const defaultPartSize = int64(2_147_483_648)

type stringList []string

func (s *stringList) String() string         { return strings.Join(*s, ",") }
func (s *stringList) Set(value string) error { *s = append(*s, value); return nil }

func Run(args []string, output io.Writer) error {
	if output == nil {
		output = os.Stdout
	}
	if len(args) == 0 {
		return usage(output)
	}
	switch args[0] {
	case "init":
		return runInit(args[1:], output)
	case "metadata":
		return runMetadata(args[1:], output)
	case "art":
		return runArt(args[1:], output)
	case "compatibility":
		return runCompatibility(args[1:], output)
	case "build-base":
		return runBuildBase(args[1:], output)
	case "add-addon":
		return runAddExtra(args[1:], "addon", output)
	case "add-patch":
		return runAddExtra(args[1:], "patch", output)
	case "validate":
		return runValidate(args[1:], output)
	case "build":
		return runBuild(args[1:], output)
	case "publish":
		return runPublish(args[1:], output)
	case "help", "--help", "-h":
		return usage(output)
	default:
		return fmt.Errorf("unknown command %q; run SAPIE-package help", args[0])
	}
}

func usage(output io.Writer) error {
	fmt.Fprintln(output, "SAPIE-package - build, validate and publish SAPIE game packages")
	fmt.Fprintln(output, "")
	fmt.Fprintln(output, "Commands:")
	fmt.Fprintln(output, "  init          Import a local directory, ZIP, TAR or TAR.GZ into a package project")
	fmt.Fprintln(output, "  metadata set  Set game identity and metadata")
	fmt.Fprintln(output, "  art add       Add poster, header, logo, icon, screenshots and Markdown description")
	fmt.Fprintln(output, "  compatibility set  Add or replace an evidence-backed per-build compatibility profile")
	fmt.Fprintln(output, "  build-base    Partition source files into independently extractable base packages")
	fmt.Fprintln(output, "  add-addon     Create an optional addon artifact")
	fmt.Fprintln(output, "  add-patch     Create an optional patch artifact")
	fmt.Fprintln(output, "  validate      Validate a built game package, its archives and dependency graph")
	fmt.Fprintln(output, "  build         Build a publishable game directory")
	fmt.Fprintln(output, "  publish       Build and atomically publish a game into the configured library")
	fmt.Fprintln(output, "")
	fmt.Fprintln(output, "Configuration:")
	fmt.Fprintln(output, "  SAPIE_PACKAGE_WORKDIR  Working project root (default ./sapie-package-work)")
	fmt.Fprintln(output, "  SAPIE_LIBRARY_DIR      Published library root (default ./game-lib)")
	fmt.Fprintln(output, "")
	fmt.Fprintln(output, "Examples:")
	fmt.Fprintln(output, "  SAPIE-package init --id 123456 --name 'Example Game' --source ./game/")
	fmt.Fprintln(output, "  SAPIE-package metadata set --id 123456 --steam-appid 42680 --developer 'Studio'")
	fmt.Fprintln(output, "  SAPIE-package art add --id 123456 --poster ./poster.webp")
	fmt.Fprintln(output, "  SAPIE-package compatibility set --id 123456 --profile ./compatibility-profile.json")
	fmt.Fprintln(output, "  SAPIE-package build-base --id 123456 --max-part-size 2GiB")
	fmt.Fprintln(output, "  SAPIE-package add-addon --id 123456 --artifact addon-001 --source ./addon/ --destination zone/maps --requires game:installed")
	fmt.Fprintln(output, "  SAPIE-package validate --id 123456")
	fmt.Fprintln(output, "  SAPIE-package publish --id 123456 --library-dir ./game-lib")
	return nil
}

func parseFlags(name string, args []string, configure func(*flag.FlagSet)) (*flag.FlagSet, error) {
	set := flag.NewFlagSet(name, flag.ContinueOnError)
	set.SetOutput(io.Discard)
	configure(set)
	if err := set.Parse(args); err != nil {
		return nil, err
	}
	if set.NArg() > 0 {
		return nil, fmt.Errorf("unexpected arguments: %s", strings.Join(set.Args(), " "))
	}
	return set, nil
}

func require(value, name string) error {
	if strings.TrimSpace(value) == "" {
		return fmt.Errorf("--%s is required", name)
	}
	return nil
}

func runInit(args []string, out io.Writer) error {
	var id, name, source, work string
	_, err := parseFlags("init", args, func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit SAPIE game ID")
		f.StringVar(&name, "name", "", "Game display name")
		f.StringVar(&source, "source", "", "Directory, ZIP, TAR or TAR.GZ source")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	if err = require(name, "name"); err != nil {
		return err
	}
	if err = require(source, "source"); err != nil {
		return err
	}
	directory, err := InitProject(work, id, name, source)
	if err != nil {
		return err
	}
	fmt.Fprintf(out, "Initialized SAPIE package %s at %s\n", id, directory)
	return nil
}

func runMetadata(args []string, out io.Writer) error {
	if len(args) == 0 || args[0] != "set" {
		return fmt.Errorf("usage: SAPIE-package metadata set --id ID [metadata flags]")
	}
	var id, work, release, shortDescription, description, ageRating, officialWebsite, requirementsPath string
	var steam uint
	var nonSteam bool
	var developers, publishers, genres, categories, platforms, gameModes, sources stringList
	_, err := parseFlags("metadata set", args[1:], func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&release, "release-date", "", "ISO release date (YYYY-MM-DD)")
		f.UintVar(&steam, "steam-appid", 0, "Steam App ID")
		f.BoolVar(&nonSteam, "non-steam", false, "Explicitly mark the game as non-Steam")
		f.Var(&developers, "developer", "Developer name (repeatable)")
		f.Var(&publishers, "publisher", "Publisher name (repeatable)")
		f.Var(&genres, "genre", "Genre (repeatable)")
		f.Var(&categories, "category", "Category (repeatable)")
		f.Var(&platforms, "platform", "Supported platform (repeatable)")
		f.Var(&gameModes, "game-mode", "Game mode (repeatable)")
		f.StringVar(&shortDescription, "short-description", "", "Short game description")
		f.StringVar(&description, "description", "", "Game description text")
		f.StringVar(&ageRating, "age-rating", "", "Age-rating classification")
		f.StringVar(&officialWebsite, "official-website", "", "Official game website URL")
		f.StringVar(&requirementsPath, "system-requirements", "", "Path to a JSON object containing system requirements")
		f.Var(&sources, "metadata-source", "Source as provider|URL|RFC3339-timestamp (repeatable)")
	})
	if err != nil {
		return err
	}
	if err := require(id, "id"); err != nil {
		return err
	}
	if uint64(steam) > uint64(4294967295) {
		return fmt.Errorf("--steam-appid exceeds uint32")
	}
	details := MetadataDetails{
		ReleaseDate:      release,
		SteamAppID:       uint32(steam),
		NonSteam:         nonSteam,
		Developers:       developers,
		Publishers:       publishers,
		Genres:           genres,
		Categories:       categories,
		Platforms:        platforms,
		GameModes:        gameModes,
		ShortDescription: shortDescription,
		Description:      description,
		AgeRating:        ageRating,
		OfficialWebsite:  officialWebsite,
	}
	if requirementsPath != "" {
		data, err := os.ReadFile(requirementsPath)
		if err != nil {
			return fmt.Errorf("read system requirements: %w", err)
		}
		if err := json.Unmarshal(data, &details.SystemRequirements); err != nil {
			return fmt.Errorf("decode system requirements JSON: %w", err)
		}
		if details.SystemRequirements == nil {
			return fmt.Errorf("system requirements JSON must contain an object")
		}
	}
	for _, raw := range sources {
		parts := strings.SplitN(raw, "|", 3)
		if len(parts) != 3 {
			return fmt.Errorf("invalid --metadata-source %q: expected provider|URL|RFC3339-timestamp", raw)
		}
		details.MetadataSources = append(details.MetadataSources, MetadataSource{
			Provider:    parts[0],
			URL:         parts[1],
			RetrievedAt: parts[2],
		})
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	if err := SetMetadataDetails(directory, details); err != nil {
		return err
	}
	fmt.Fprintf(out, "Updated metadata for %s\n", id)
	return nil
}

func runArt(args []string, out io.Writer) error {
	if len(args) == 0 || args[0] != "add" {
		return fmt.Errorf("usage: SAPIE-package art add --id ID [artwork flags]")
	}
	var id, work, poster, header, logo, icon, description string
	var screenshots stringList
	_, err := parseFlags("art add", args[1:], func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&poster, "poster", "", "Poster image")
		f.StringVar(&header, "header", "", "Header image")
		f.StringVar(&logo, "logo", "", "Logo image")
		f.StringVar(&icon, "icon", "", "Icon image")
		f.StringVar(&description, "description", "", "Markdown description file")
		f.Var(&screenshots, "screenshot", "Screenshot image (repeatable)")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	assets := []struct{ kind, source string }{{"poster", poster}, {"header", header}, {"logo", logo}, {"icon", icon}, {"description", description}}
	added := 0
	for _, asset := range assets {
		if asset.source != "" {
			if err := AddArtwork(directory, asset.kind, asset.source); err != nil {
				return err
			}
			added++
		}
	}
	for _, source := range screenshots {
		if err := AddArtwork(directory, "screenshot", source); err != nil {
			return err
		}
		added++
	}
	if added == 0 {
		return fmt.Errorf("provide at least one of --poster, --header, --logo, --icon, --description or --screenshot")
	}
	fmt.Fprintf(out, "Added %d artwork asset(s) to %s\n", added, id)
	return nil
}

func parseSize(value string) (int64, error) {
	trimmed := strings.TrimSpace(strings.ToLower(value))
	multiplier := int64(1)
	suffixes := []struct {
		name   string
		factor int64
	}{
		{"gib", 1 << 30}, {"mib", 1 << 20}, {"kib", 1 << 10},
		{"gb", 1000 * 1000 * 1000}, {"mb", 1000 * 1000}, {"kb", 1000}, {"b", 1},
	}
	for _, suffix := range suffixes {
		if strings.HasSuffix(trimmed, suffix.name) {
			multiplier = suffix.factor
			trimmed = strings.TrimSpace(strings.TrimSuffix(trimmed, suffix.name))
			break
		}
	}
	number, err := strconv.ParseInt(trimmed, 10, 64)
	if err != nil {
		return 0, fmt.Errorf("invalid size %q", value)
	}
	if number <= 0 || number > maxCompressedArchive/multiplier {
		return 0, fmt.Errorf("size must be positive and at most 2 GiB")
	}
	return number * multiplier, nil
}

func runBuildBase(args []string, out io.Writer) error {
	var id, work, size, format string
	_, err := parseFlags("build-base", args, func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&size, "max-part-size", "2GiB", "Maximum compressed size per base package")
		f.StringVar(&format, "format", "tar.gz", "Archive format (tar.gz only)")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	if format != "tar.gz" {
		return fmt.Errorf("unsupported archive format %q; SAPIE schema v1 supports tar.gz only", format)
	}
	limit, err := parseSize(size)
	if err != nil {
		return err
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	if err := BuildBase(directory, limit); err != nil {
		return err
	}
	fmt.Fprintf(out, "Built base packages for %s (maximum compressed size %d bytes)\n", id, limit)
	return nil
}

func runAddExtra(args []string, kind string, out io.Writer) error {
	var id, artifact, source, destination, work string
	var requires, downloadRequires, steps stringList
	var overwrite bool
	_, err := parseFlags("add-"+kind, args, func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&artifact, "artifact", "", "Stable artifact ID")
		f.StringVar(&source, "source", "", "Directory, ZIP, TAR or TAR.GZ source")
		f.StringVar(&destination, "destination", ".", "Install destination below the game root")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.Var(&requires, "requires", "Install dependency (game:installed or artifact:ID:installed)")
		f.Var(&downloadRequires, "download-requires", "Download dependency (artifact:ID:verified; repeatable)")
		f.Var(&steps, "step", "Multi-location extraction mapping ARCHIVE-SOURCE=DESTINATION (repeatable)")
		f.BoolVar(&overwrite, "overwrite", false, "Allow this artifact to intentionally overwrite existing game files")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	if err = require(artifact, "artifact"); err != nil {
		return err
	}
	if err = require(source, "source"); err != nil {
		return err
	}
	if len(requires) == 0 {
		requires = append(requires, "game:installed")
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	if err := AddExtraArtifact(directory, kind, artifact, source, destination, steps, requires, downloadRequires, overwrite); err != nil {
		return err
	}
	fmt.Fprintf(out, "Added %s artifact %s to %s\n", kind, artifact, id)
	return nil
}

func runCompatibility(args []string, out io.Writer) error {
	if len(args) == 0 || args[0] != "set" {
		return fmt.Errorf("usage: SAPIE-package compatibility set --id ID --profile FILE")
	}
	var id, work, profilePath string
	_, err := parseFlags("compatibility set", args[1:], func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&profilePath, "profile", "", "JSON compatibility profile")
	})
	if err != nil {
		return err
	}
	if err := require(id, "id"); err != nil {
		return err
	}
	if err := require(profilePath, "profile"); err != nil {
		return err
	}
	info, err := os.Lstat(profilePath)
	if err != nil {
		return fmt.Errorf("inspect compatibility profile: %w", err)
	}
	if !info.Mode().IsRegular() || info.Size() <= 0 || info.Size() > 1<<20 {
		return fmt.Errorf("compatibility profile must be a regular JSON file no larger than 1 MiB")
	}
	data, err := os.ReadFile(profilePath)
	if err != nil {
		return fmt.Errorf("read compatibility profile: %w", err)
	}
	var profile CompatibilityProfile
	decoder := json.NewDecoder(strings.NewReader(string(data)))
	decoder.DisallowUnknownFields()
	if err := decoder.Decode(&profile); err != nil {
		return fmt.Errorf("decode compatibility profile: %w", err)
	}
	var trailing any
	if err := decoder.Decode(&trailing); err != io.EOF {
		return fmt.Errorf("compatibility profile must contain exactly one JSON object")
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	project, err := loadProject(directory)
	if err != nil {
		return err
	}
	if strings.TrimSpace(profile.ProfileID) == "" {
		return fmt.Errorf("profile_id is required")
	}
	updated := false
	for index := range project.CompatibilityProfiles {
		if project.CompatibilityProfiles[index].ProfileID == profile.ProfileID {
			project.CompatibilityProfiles[index] = profile
			updated = true
			break
		}
	}
	if !updated {
		project.CompatibilityProfiles = append(project.CompatibilityProfiles, profile)
	}
	if err := validateCompatibilityProfiles(directory, project.CompatibilityProfiles, project.Artifacts); err != nil {
		return fmt.Errorf("compatibility profile is invalid: %w", err)
	}
	if err := saveProject(directory, project); err != nil {
		return err
	}
	fmt.Fprintf(out, "Saved compatibility profile %s for game %s\n", profile.ProfileID, id)
	return nil
}

func runValidate(args []string, out io.Writer) error {
	var id, work, output string
	_, err := parseFlags("validate", args, func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&output, "output", "", "Built game package directory")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	if output == "" {
		output = filepath.Join(directory, "dist", id)
	}
	if err := ValidateGameDir(output, id); err != nil {
		return err
	}
	fmt.Fprintf(out, "Package %s is valid: %s\n", id, output)
	return nil
}

func runBuild(args []string, out io.Writer) error {
	var id, work, output, size string
	_, err := parseFlags("build", args, func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&output, "output", "", "Output game package directory")
		f.StringVar(&size, "max-part-size", "2GiB", "Maximum compressed size per base package")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	limit, err := parseSize(size)
	if err != nil {
		return err
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	output, err = BuildProject(directory, output, limit)
	if err != nil {
		return err
	}
	fmt.Fprintf(out, "Built and validated package %s: %s\n", id, output)
	return nil
}

func runPublish(args []string, out io.Writer) error {
	var id, work, library, output, size string
	var update bool
	_, err := parseFlags("publish", args, func(f *flag.FlagSet) {
		f.StringVar(&id, "id", "", "Six-digit game ID")
		f.StringVar(&work, "work-dir", defaultWorkDir(), "Package working root")
		f.StringVar(&library, "library-dir", defaultLibraryDir(), "Published game library root")
		f.StringVar(&output, "output", "", "Built game package directory")
		f.StringVar(&size, "max-part-size", "2GiB", "Maximum compressed size per base package")
		f.BoolVar(&update, "update", false, "Replace an existing published game with this ID")
	})
	if err != nil {
		return err
	}
	if err = require(id, "id"); err != nil {
		return err
	}
	limit, err := parseSize(size)
	if err != nil {
		return err
	}
	directory, err := projectDir(work, id)
	if err != nil {
		return err
	}
	output, err = BuildProject(directory, output, limit)
	if err != nil {
		return err
	}
	if err := PublishGame(library, output, id, update); err != nil {
		return err
	}
	fmt.Fprintf(out, "Published SAPIE game %s to %s\n", id, library)
	return nil
}
