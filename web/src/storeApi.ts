const LIBRARY_API = '/api/v1/library'

export type StoreGame = { id: string; name: string; metadata: string; poster?: string }
export type StoreCatalog = {
  schema_version: 1
  library_revision: number
  updated_at: string
  games: StoreGame[]
}
export type StoreAsset = { path: string; mime_type: string; size_bytes: number; sha256: string }
export type StoreArtifact = {
  id: string
  file: string
  kind: 'base_package' | 'addon' | 'patch'
  required_for_game_install: boolean
  archive: { format: string; size_bytes: number; sha256: string; max_size_bytes?: number }
}
export type StoreGameDetails = {
  schema_version: 1
  game_id: string
  game: {
    friendly_name: string
    is_steam_game: boolean
    steam?: { appid: number; store_url?: string }
    release_date?: string
    developers?: string[]
    publishers?: string[]
    genres?: string[]
    categories?: string[]
    platforms?: string[]
    game_modes?: string[]
    short_description?: string
    description?: string
    age_rating?: string
    official_website?: string
  }
  metadata_art: {
    assets: {
      poster?: StoreAsset
      header?: StoreAsset
      logo?: StoreAsset
      icon?: StoreAsset
      description?: StoreAsset
      screenshots?: StoreAsset[]
    }
  }
  installation: { game_root: string; required_artifacts: string[]; artifacts: StoreArtifact[] }
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === 'object' && value !== null && !Array.isArray(value)
}

function isGameId(value: unknown): value is string {
  return typeof value === 'string' && /^[0-9]{6}$/.test(value)
}

async function fetchJson(url: string, signal?: AbortSignal): Promise<unknown> {
  const response = await fetch(url, {
    method: 'GET',
    headers: { Accept: 'application/json' },
    signal,
    cache: 'no-cache',
  })
  if (!response.ok) {
    const body = await response.text().catch(() => '')
    if (response.status === 503) {
      throw new Error('The published game library is not available on this server yet.')
    }
    if (response.status === 404) throw new Error('This game or package is no longer published.')
    throw new Error(body.trim().slice(0, 180) || 'The Store request could not be completed.')
  }
  const body = await response.text()
  try {
    return JSON.parse(body) as unknown
  } catch {
    throw new Error('The server returned invalid Store data.')
  }
}

export async function fetchStoreCatalog(signal?: AbortSignal): Promise<StoreCatalog> {
  const value = await fetchJson(LIBRARY_API, signal)
  if (
    !isRecord(value) ||
    value.schema_version !== 1 ||
    typeof value.library_revision !== 'number' ||
    typeof value.updated_at !== 'string' ||
    !Array.isArray(value.games)
  ) {
    throw new Error('The server returned an unsupported game catalog.')
  }

  const games: StoreGame[] = value.games.map((entry: unknown) => {
    if (
      !isRecord(entry) ||
      !isGameId(entry.id) ||
      typeof entry.name !== 'string' ||
      entry.name.trim() === '' ||
      entry.metadata !== entry.id + '/metadata.json' ||
      (entry.poster !== undefined && typeof entry.poster !== 'string')
    ) {
      throw new Error('The server returned an invalid game catalog entry.')
    }
    return {
      id: entry.id,
      name: entry.name,
      metadata: entry.metadata,
      ...(typeof entry.poster === 'string' && entry.poster ? { poster: entry.poster } : {}),
    }
  })

  return { schema_version: 1, library_revision: value.library_revision, updated_at: value.updated_at, games }
}

export async function fetchStoreGame(
  gameId: string,
  metadataPath: string,
  signal?: AbortSignal,
): Promise<StoreGameDetails> {
  if (!isGameId(gameId) || metadataPath !== gameId + '/metadata.json') {
    throw new Error('The game metadata path is invalid.')
  }
  const value = await fetchJson(LIBRARY_API + '/' + encodePath(metadataPath), signal)
  if (
    !isRecord(value) ||
    value.schema_version !== 1 ||
    value.game_id !== gameId ||
    !isRecord(value.game) ||
    typeof value.game.friendly_name !== 'string' ||
    !isRecord(value.metadata_art) ||
    !isRecord(value.metadata_art.assets) ||
    !isRecord(value.installation) ||
    !Array.isArray(value.installation.required_artifacts) ||
    !Array.isArray(value.installation.artifacts)
  ) {
    throw new Error('The server returned invalid metadata for this game.')
  }
  return value as unknown as StoreGameDetails
}

function encodePath(path: string): string {
  const segments = path.split('/')
  if (
    path.startsWith('/') ||
    path.includes('\\') ||
    path.includes(':') ||
    path.includes('\0') ||
    segments.some((part) => part === '' || part === '.' || part === '..')
  ) {
    throw new Error('The published file path is invalid.')
  }
  return segments.map((part) => encodeURIComponent(part)).join('/')
}

export function libraryAssetUrl(path: string | undefined): string | null {
  if (!path) return null
  try {
    return LIBRARY_API + '/' + encodePath(path)
  } catch {
    return null
  }
}

export function gameAssetUrl(gameId: string, relativePath: string | undefined): string | null {
  if (!isGameId(gameId) || !relativePath || !relativePath.startsWith('metadata_art/')) return null
  return libraryAssetUrl(gameId + '/' + relativePath)
}

export function artifactDownloadUrl(gameId: string, relativePath: string): string | null {
  if (!isGameId(gameId)) return null
  return libraryAssetUrl(gameId + '/' + relativePath)
}

export function formatBytes(bytes: number): string {
  if (!Number.isFinite(bytes) || bytes < 0) return 'Size unavailable'
  if (bytes < 1024) return bytes + ' B'
  const units = ['KiB', 'MiB', 'GiB', 'TiB']
  let amount = bytes / 1024
  let unit = 0
  while (amount >= 1024 && unit < units.length - 1) {
    amount /= 1024
    unit += 1
  }
  return amount.toFixed(amount >= 10 ? 0 : 1) + ' ' + units[unit]
}

export function formatReleaseDate(value: string | undefined): string | null {
  if (!value || !/^\d{4}-\d{2}-\d{2}$/.test(value)) return null
  const date = new Date(value + 'T00:00:00Z')
  if (Number.isNaN(date.getTime())) return null
  return new Intl.DateTimeFormat(undefined, {
    year: 'numeric', month: 'short', day: 'numeric', timeZone: 'UTC',
  }).format(date)
}

export function formatCatalogDate(value: string): string | null {
  const date = new Date(value)
  if (Number.isNaN(date.getTime())) return null
  return new Intl.DateTimeFormat(undefined, {
    year: 'numeric', month: 'short', day: 'numeric', timeZone: 'UTC',
  }).format(date)
}
