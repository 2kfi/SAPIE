package packaging

import (
	"sort"
	"strings"
	"time"
)

type Game struct {
	FriendlyName       string         `json:"friendly_name"`
	ReleaseDate        string         `json:"release_date,omitempty"`
	IsSteamGame        bool           `json:"is_steam_game"`
	Steam              *SteamID       `json:"steam,omitempty"`
	Developers         []string       `json:"developers,omitempty"`
	Publishers         []string       `json:"publishers,omitempty"`
	Genres             []string       `json:"genres,omitempty"`
	Categories         []string       `json:"categories,omitempty"`
	Platforms          []string       `json:"platforms,omitempty"`
	GameModes          []string       `json:"game_modes,omitempty"`
	ShortDescription   string         `json:"short_description,omitempty"`
	Description        string         `json:"description,omitempty"`
	DescriptionPath    string         `json:"description_path,omitempty"`
	AgeRating          string         `json:"age_rating,omitempty"`
	OfficialWebsite    string         `json:"official_website,omitempty"`
	SystemRequirements map[string]any `json:"system_requirements,omitempty"`
}

type SteamID struct {
	AppID    uint32 `json:"appid"`
	StoreURL string `json:"store_url,omitempty"`
}

type MetadataSource struct {
	Provider    string `json:"provider"`
	URL         string `json:"url"`
	RetrievedAt string `json:"retrieved_at"`
}

// CompatibilityProfile is evidence for one exact executable build. It is
// published as part of metadata.json and bound to the artifact containing the
// verified executable bytes.
type CompatibilityProfile struct {
	ProfileID           string                    `json:"profile_id"`
	Status              string                    `json:"status"`
	GameBuild           string                    `json:"game_build"`
	TestedAt            string                    `json:"tested_at"`
	OperatingSystem     string                    `json:"operating_system"`
	ClientArchitecture  string                    `json:"client_architecture"`
	ServerArchitecture  string                    `json:"server_architecture"`
	InterfaceVersions   []string                  `json:"interface_versions"`
	Executable          CompatibilityExecutable    `json:"executable"`
	Features            []CompatibilityFeature     `json:"features"`
	Authentication      string                    `json:"authentication"`
	Statistics          string                    `json:"statistics"`
	Discovery           string                    `json:"discovery"`
	Networking          string                    `json:"networking"`
	Limitations         []string                  `json:"limitations"`
	ReproductionSteps   []string                  `json:"reproduction_steps"`
}

type CompatibilityExecutable struct {
	Path       string `json:"path"`
	SHA256     string `json:"sha256"`
	ArtifactID string `json:"artifact_id"`
}

type CompatibilityFeature struct {
	Name     string   `json:"name"`
	Status   string   `json:"status"`
	Evidence []string `json:"evidence"`
}

type MetadataDetails struct {
	ReleaseDate        string
	SteamAppID         uint32
	NonSteam           bool
	Developers         []string
	Publishers         []string
	Genres             []string
	Categories         []string
	Platforms          []string
	GameModes          []string
	ShortDescription   string
	Description        string
	AgeRating          string
	OfficialWebsite    string
	SystemRequirements map[string]any
	MetadataSources    []MetadataSource
}

type Asset struct {
	Path     string `json:"path"`
	MIMEType string `json:"mime_type"`
	Size     int64  `json:"size_bytes"`
	SHA256   string `json:"sha256"`
}

type Destination struct {
	Root string `json:"root"`
	Path string `json:"path"`
}

type InstallStep struct {
	Method      string      `json:"method"`
	Source      string      `json:"source"`
	Destination Destination `json:"destination"`
}

type Archive struct {
	Format       string `json:"format"`
	SizeBytes    int64  `json:"size_bytes"`
	SHA256       string `json:"sha256"`
	MaxSizeBytes int64  `json:"max_size_bytes,omitempty"`
}

type DownloadDependency struct {
	ArtifactID string `json:"artifact_id"`
	Status     string `json:"status"`
}

type Download struct {
	Priority  int                  `json:"priority"`
	DependsOn []DownloadDependency `json:"depends_on"`
}

type Install struct {
	Method        string         `json:"method"`
	Destination   *Destination   `json:"destination,omitempty"`
	Steps         []InstallStep  `json:"steps,omitempty"`
	DependsOn     map[string]any `json:"depends_on"`
	WriteManifest string         `json:"write_manifest"`
	Overwrite     bool           `json:"overwrite"`
}

type Artifact struct {
	ID                     string   `json:"id"`
	File                   string   `json:"file"`
	Kind                   string   `json:"kind"`
	RequiredForGameInstall bool     `json:"required_for_game_install"`
	Archive                Archive  `json:"archive"`
	Download               Download `json:"download"`
	Install                Install  `json:"install"`
}

type Project struct {
	SchemaVersion         int                    `json:"schema_version"`
	GameID                string                 `json:"game_id"`
	Game                  Game                   `json:"game"`
	MetadataSources       []MetadataSource       `json:"metadata_sources,omitempty"`
	CompatibilityProfiles []CompatibilityProfile `json:"compatibility_profiles,omitempty"`
	Assets                map[string]Asset       `json:"metadata_art_assets"`
	Artifacts             []Artifact             `json:"artifacts"`
}

type FileEntry struct {
	Path        string `json:"path"`
	ArchivePath string `json:"archive_path,omitempty"`
	Type        string `json:"type"`
	Size        int64  `json:"size_bytes"`
	SHA256      string `json:"sha256"`
	Mode        uint32 `json:"mode,omitempty"`
}

type FileManifest struct {
	SchemaVersion int         `json:"schema_version"`
	ArtifactID    string      `json:"artifact_id"`
	Files         []FileEntry `json:"files"`
}

type Catalog struct {
	SchemaVersion   int           `json:"schema_version"`
	LibraryRevision uint64        `json:"library_revision"`
	UpdatedAt       string        `json:"updated_at"`
	Games           []CatalogGame `json:"games"`
}

type CatalogGame struct {
	ID       string `json:"id"`
	Name     string `json:"name"`
	Metadata string `json:"metadata"`
	Poster   string `json:"poster,omitempty"`
}

type GameMetadata struct {
	SchemaVersion         int                    `json:"schema_version"`
	GameID                string                 `json:"game_id"`
	Game                  Game                   `json:"game"`
	MetadataSources       []MetadataSource       `json:"metadata_sources,omitempty"`
	CompatibilityProfiles []CompatibilityProfile `json:"compatibility_profiles,omitempty"`
	MetadataArt           struct {
		Assets map[string]any `json:"assets"`
	} `json:"metadata_art"`
	Installation struct {
		GameRoot          string     `json:"game_root"`
		RequiredArtifacts []string   `json:"required_artifacts"`
		Artifacts         []Artifact `json:"artifacts"`
	} `json:"installation"`
	ExecutionPolicy map[string]any `json:"execution_policy"`
}

type ReceiptArtifact struct {
	ID            string `json:"id"`
	File          string `json:"file"`
	SizeBytes     int64  `json:"size_bytes"`
	SHA256        string `json:"sha256"`
	WriteManifest string `json:"write_manifest"`
}

type PackageReceipt struct {
	SchemaVersion  int               `json:"schema_version"`
	GameID         string            `json:"game_id"`
	MetadataSHA256 string            `json:"metadata_sha256"`
	Artifacts      []ReceiptArtifact `json:"artifacts"`
	BuiltAt        string            `json:"built_at"`
}

func newGameMetadata(project Project) GameMetadata {
	result := GameMetadata{SchemaVersion: 1, GameID: project.GameID, Game: project.Game, MetadataSources: project.MetadataSources,
		CompatibilityProfiles: append([]CompatibilityProfile(nil), project.CompatibilityProfiles...)}
	sort.Slice(result.CompatibilityProfiles, func(i, j int) bool {
		return result.CompatibilityProfiles[i].ProfileID < result.CompatibilityProfiles[j].ProfileID
	})
	result.Installation.GameRoot = "${GAME_ROOT}"
	result.MetadataArt.Assets = make(map[string]any, len(project.Assets))
	var screenshots []Asset
	keys := make([]string, 0, len(project.Assets))
	for key := range project.Assets {
		keys = append(keys, key)
	}
	sort.Strings(keys)
	for _, key := range keys {
		asset := project.Assets[key]
		if strings.HasPrefix(key, "screenshot_") {
			screenshots = append(screenshots, asset)
		} else {
			result.MetadataArt.Assets[key] = asset
		}
	}
	if len(screenshots) > 0 {
		result.MetadataArt.Assets["screenshots"] = screenshots
	}
	result.Installation.Artifacts = append([]Artifact(nil), project.Artifacts...)
	for _, artifact := range project.Artifacts {
		if artifact.RequiredForGameInstall {
			result.Installation.RequiredArtifacts = append(result.Installation.RequiredArtifacts, artifact.ID)
		}
	}
	result.ExecutionPolicy = map[string]any{
		"max_base_artifact_size_bytes":                         int64(2_147_483_648),
		"download_dependencies_gate_download_only":             true,
		"download_artifacts_without_dependencies_concurrently": true,
		"verify_sha256_before_install":                         true,
		"parallel_install_requires_disjoint_write_manifests":   true,
		"unknown_write_manifests_must_install_serially":        true,
		"reject_absolute_archive_paths":                        true,
		"reject_parent_directory_traversal":                    true,
		"reject_paths_resolving_outside_install_root":          true,
		"reject_dependency_cycles":                             true,
	}
	return result
}

func nowRFC3339() string { return time.Now().UTC().Format(time.RFC3339) }
