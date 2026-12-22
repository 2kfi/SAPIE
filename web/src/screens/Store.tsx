import type { Session } from '../api'
import type { Route } from '../routes'
import { useEffect, useMemo, useState } from 'react'
import {
  artifactDownloadUrl,
  fetchStoreCatalog,
  fetchStoreGame,
  formatBytes,
  formatCatalogDate,
  formatReleaseDate,
  gameAssetUrl,
  libraryAssetUrl,
  type StoreArtifact,
  type StoreCatalog,
  type StoreGame,
  type StoreGameDetails,
} from '../storeApi'

function Artwork({ src, title, variant = 'cover' }: {
  src: string | null
  title: string
  variant?: 'cover' | 'banner'
}) {
  const [failed, setFailed] = useState(false)
  return (
    <div className={'store-artwork store-artwork--' + variant + (failed || !src ? ' is-empty' : '')}>
      {src && !failed ? (
        <img src={src} alt={title + ' artwork'} loading="lazy" onError={() => setFailed(true)} />
      ) : (
        <span className="store-artwork__fallback" aria-label="Artwork unavailable">
          <span aria-hidden="true">SAPIE</span>
          <small>ARTWORK UNAVAILABLE</small>
        </span>
      )}
    </div>
  )
}

function safeExternalUrl(value: string | undefined): string | null {
  if (!value) return null
  try {
    const url = new URL(value)
    return url.protocol === 'https:' || url.protocol === 'http:' ? url.toString() : null
  } catch {
    return null
  }
}

function DownloadIcon() {
  return (
    <svg viewBox="0 0 16 16" width="15" height="15" aria-hidden="true">
      <path d="M8 1.75v8m0 0 3-3m-3 3-3-3M2.5 11.25v2.25h11v-2.25" />
    </svg>
  )
}

function RefreshIcon() {
  return (
    <svg viewBox="0 0 16 16" width="15" height="15" aria-hidden="true">
      <path d="M13.2 6A5.4 5.4 0 0 0 3.7 4.1L2.5 5.3M2.5 5.3V2.8m0 2.5H5M2.8 10a5.4 5.4 0 0 0 9.5 1.9l1.2-1.2m0 0v2.5m0-2.5H11" />
    </svg>
  )
}

function SearchIcon() {
  return (
    <svg viewBox="0 0 16 16" width="16" height="16" aria-hidden="true">
      <circle cx="7" cy="7" r="4.5" />
      <path d="m10.5 10.5 3 3" />
    </svg>
  )
}

function GameCard({ game, selected, onSelect }: {
  game: StoreGame
  selected: boolean
  onSelect: () => void
}) {
  return (
    <button
      type="button"
      className={'store-game' + (selected ? ' is-selected' : '')}
      aria-pressed={selected}
      aria-label={'View details for ' + game.name}
      onClick={onSelect}
    >
      <Artwork src={libraryAssetUrl(game.poster)} title={game.name} />
      <span className="store-game__caption">
        <strong>{game.name}</strong>
        <small className="store-game__id">ID {game.id}</small>
      </span>
    </button>
  )
}

function PackageRow({ artifact, gameId }: { artifact: StoreArtifact; gameId: string }) {
  const url = artifactDownloadUrl(gameId, artifact.file)
  const label = artifact.kind === 'base_package'
    ? 'Base package'
    : artifact.kind === 'addon'
      ? 'Add-on'
      : 'Patch'

  return (
    <article className="store-package">
      <div className="store-package__main">
        <div className="store-package__title">
          <strong>{label}</strong>
          <span className="store-package__id">{artifact.id}</span>
        </div>
        <div className="store-package__meta">
          <span>{artifact.archive.format.toUpperCase()}</span>
          <span>{formatBytes(artifact.archive.size_bytes)}</span>
          <span>{artifact.required_for_game_install ? 'Required' : 'Optional'}</span>
        </div>
      </div>
      {url ? (
        <a className="store-download" href={url} download aria-label={'Download ' + label.toLowerCase()}>
          <DownloadIcon />
          <span>Download</span>
        </a>
      ) : (
        <span className="store-package__unavailable">Unavailable</span>
      )}
    </article>
  )
}

function EmptyInspector() {
  return (
    <section className="store-inspector store-inspector--empty" aria-label="Game details">
      <div className="store-inspector__empty-mark" aria-hidden="true"><img src="/mark.svg" alt="" /></div>
      <h2>Select a game</h2>
      <p>Choose a title from the catalog to view its details and published packages.</p>
    </section>
  )
}

function GameInspector({
  game, details, loading, error, onRetry,
}: {
  game: StoreGame
  details: StoreGameDetails | null
  loading: boolean
  error: string | null
  onRetry: () => void
}) {
  if (loading) {
    return (
      <section className="store-inspector" aria-label="Game details" aria-live="polite">
        <div className="store-detail-skeleton" />
        <p className="store-muted">Loading game details…</p>
      </section>
    )
  }

  if (error || !details) {
    return (
      <section className="store-inspector" aria-label="Game details">
        <h2>{game.name}</h2>
        <div className="store-inline-error" role="alert">
          <p>{error || 'Game details are unavailable.'}</p>
          <button type="button" className="store-text-button" onClick={onRetry}>Retry</button>
        </div>
      </section>
    )
  }

  const gameInfo = details.game
  const assets = details.metadata_art.assets
  const poster = game.poster ? libraryAssetUrl(game.poster) : gameAssetUrl(game.id, assets.poster?.path)
  const header = gameAssetUrl(game.id, assets.header?.path)
  const description = gameInfo.short_description || gameInfo.description
  const releaseDate = formatReleaseDate(gameInfo.release_date)
  const externalStore = safeExternalUrl(gameInfo.steam?.store_url)
  const website = safeExternalUrl(gameInfo.official_website)
  const requiredIds = new Set(details.installation.required_artifacts)
  const artifacts = [...details.installation.artifacts].sort((left, right) => {
    const leftRequired = left.required_for_game_install || requiredIds.has(left.id)
    const rightRequired = right.required_for_game_install || requiredIds.has(right.id)
    return Number(rightRequired) - Number(leftRequired)
  })
  const metadataRows: { label: string; value: string }[] = [
    { label: 'Developer', value: gameInfo.developers?.join(', ') || '' },
    { label: 'Publisher', value: gameInfo.publishers?.join(', ') || '' },
    { label: 'Release date', value: releaseDate || '' },
    { label: 'Genres', value: gameInfo.genres?.join(', ') || '' },
    { label: 'Platforms', value: gameInfo.platforms?.join(', ') || '' },
    { label: 'Game modes', value: gameInfo.game_modes?.join(', ') || '' },
    { label: 'Age rating', value: gameInfo.age_rating || '' },
    { label: 'Steam App ID', value: gameInfo.steam?.appid ? String(gameInfo.steam.appid) : '' },
  ].filter((item) => item.value)

  return (
    <section className="store-inspector" aria-label="Game details">
      <div className="store-inspector__hero">
        {header ? (
          <Artwork src={header} title={gameInfo.friendly_name} variant="banner" />
        ) : (
          <Artwork src={poster} title={gameInfo.friendly_name} variant="cover" />
        )}
        <div className="store-inspector__title">
          <span className="store-eyebrow">{gameInfo.is_steam_game ? 'STEAM TITLE' : 'STANDALONE TITLE'}</span>
          <h2>{gameInfo.friendly_name}</h2>
          <p>{description || 'No description has been published for this title.'}</p>
          <div className="store-detail-links">
            {externalStore ? <a href={externalStore} target="_blank" rel="noreferrer">Steam page <span aria-hidden="true">↗</span></a> : null}
            {website ? <a href={website} target="_blank" rel="noreferrer">Official website <span aria-hidden="true">↗</span></a> : null}
          </div>
        </div>
      </div>

      {metadataRows.length > 0 ? (
        <dl className="store-metadata">
          {metadataRows.map((item) => (
            <div className="store-metadata__row" key={item.label}>
              <dt>{item.label}</dt>
              <dd>{item.value}</dd>
            </div>
          ))}
        </dl>
      ) : null}

      {assets.screenshots?.length ? (
        <section className="store-section">
          <div className="store-section__heading">
            <h3>Screenshots</h3>
            <span>{assets.screenshots.length}</span>
          </div>
          <div className="store-screenshots">
            {assets.screenshots.map((asset) => {
              const src = gameAssetUrl(game.id, asset.path)
              return src ? (
                <a href={src} target="_blank" rel="noreferrer" key={asset.path}>
                  <img src={src} alt={gameInfo.friendly_name + ' screenshot'} loading="lazy" />
                </a>
              ) : null
            })}
          </div>
        </section>
      ) : null}

      <section className="store-section">
        <div className="store-section__heading">
          <h3>Available downloads</h3>
          <span>{artifacts.length}</span>
        </div>
        {artifacts.length ? (
          <div className="store-packages">
            {artifacts.map((artifact) => (
              <PackageRow artifact={artifact} gameId={game.id} key={artifact.id} />
            ))}
          </div>
        ) : (
          <p className="store-muted">No downloadable packages are listed for this game.</p>
        )}
      </section>
      <p className="store-integrity-note">
        Packages are served by this SAPIE server. The desktop launcher verifies package integrity before installation.
      </p>
    </section>
  )
}

type Props = {
  onNavigate: (route: Route) => void
  session: Session | null
  onSignOut: () => void
}

export default function Store({ onNavigate, session, onSignOut }: Props) {
  const [catalog, setCatalog] = useState<StoreCatalog | null>(null)
  const [catalogLoading, setCatalogLoading] = useState(true)
  const [catalogError, setCatalogError] = useState<string | null>(null)
  const [reloadKey, setReloadKey] = useState(0)
  const [selectedId, setSelectedId] = useState<string | null>(null)
  const [metadata, setMetadata] = useState<StoreGameDetails | null>(null)
  const [metadataLoading, setMetadataLoading] = useState(false)
  const [metadataError, setMetadataError] = useState<string | null>(null)
  const [metadataReloadKey, setMetadataReloadKey] = useState(0)
  const [query, setQuery] = useState('')

  useEffect(() => {
    document.title = 'SAPIE Store'
  }, [])

  useEffect(() => {
    const controller = new AbortController()
    setCatalogLoading(true)
    setCatalogError(null)
    fetchStoreCatalog(controller.signal)
      .then((result) => {
        setCatalog(result)
        setSelectedId((current) => current && result.games.some((game) => game.id === current) ? current : null)
      })
      .catch((reason: unknown) => {
        if (!controller.signal.aborted) {
          setCatalogError(reason instanceof Error ? reason.message : 'The Store catalog could not be loaded.')
        }
      })
      .finally(() => {
        if (!controller.signal.aborted) setCatalogLoading(false)
      })
    return () => controller.abort()
  }, [reloadKey])

  const selectedGame = useMemo(
    () => catalog?.games.find((game) => game.id === selectedId) ?? null,
    [catalog, selectedId],
  )

  useEffect(() => {
    if (!selectedGame) {
      setMetadata(null)
      setMetadataError(null)
      setMetadataLoading(false)
      return
    }

    const controller = new AbortController()
    setMetadata(null)
    setMetadataError(null)
    setMetadataLoading(true)
    fetchStoreGame(selectedGame.id, selectedGame.metadata, controller.signal)
      .then((result) => setMetadata(result))
      .catch((reason: unknown) => {
        if (!controller.signal.aborted) {
          setMetadataError(reason instanceof Error ? reason.message : 'Game details could not be loaded.')
        }
      })
      .finally(() => {
        if (!controller.signal.aborted) setMetadataLoading(false)
      })
    return () => controller.abort()
  }, [selectedGame?.id, selectedGame?.metadata, metadataReloadKey])

  const visibleGames = useMemo(() => {
    const term = query.trim().toLocaleLowerCase()
    if (!term) return catalog?.games ?? []
    return (catalog?.games ?? []).filter((game) =>
      game.name.toLocaleLowerCase().includes(term) || game.id.includes(term),
    )
  }, [catalog, query])

  return (
    <div className="store-app">
      <header className="store-topbar">
        <a className="store-brand" href="/" aria-label="SAPIE Store">
          <span className="store-brand__mark" aria-hidden="true"><img src="/mark.svg" alt="" /></span>
          <span className="store-brand__name">SAPIE</span>
        </a>
        <span className="store-topbar__divider" aria-hidden="true" />
        <span className="store-topbar__section">STORE</span>
        <div className="store-topbar__spacer" />
        <span className="store-topbar__context">YOUR SERVER CATALOG</span>
        <div className="store-topbar__actions">
          {session ? (
            <>
              <span className="store-topbar__user">{session.personaName || session.username}</span>
              <button type="button" onClick={() => onNavigate('friends')}>Friends</button>
              <button type="button" onClick={() => onNavigate('account')}>Profile</button>
              <button type="button" onClick={onSignOut}>Sign out</button>
            </>
          ) : (
            <button type="button" className="store-sign-in" onClick={() => onNavigate('login')}>Sign in</button>
          )}
        </div>
      </header>

      <main className="store-main">
        <div className="store-page-heading">
          <div>
            <span className="store-eyebrow">SAPIE STORE</span>
            <h1>Browse games</h1>
            <p>Games published by this SAPIE server, ready to download.</p>
          </div>
          <button
            type="button"
            className="store-refresh"
            onClick={() => setReloadKey((value) => value + 1)}
            disabled={catalogLoading}
          >
            <RefreshIcon />
            <span>{catalogLoading ? 'Refreshing…' : 'Refresh catalog'}</span>
          </button>
        </div>

        <div className="store-toolbar">
          <label className="store-search">
            <SearchIcon />
            <span className="visually-hidden">Search games</span>
            <input
              type="search"
              value={query}
              onChange={(event) => setQuery(event.target.value)}
              placeholder="Search games or IDs"
              aria-label="Search games"
            />
            {query ? (
              <button type="button" className="store-search__clear" onClick={() => setQuery('')} aria-label="Clear search">×</button>
            ) : null}
          </label>
          <div className="store-catalog-meta" aria-live="polite">
            {catalogLoading ? 'Loading catalog…' : catalog ? visibleGames.length + ' of ' + catalog.games.length + ' games' : 'Catalog'}
            {catalog ? <span>Revision {catalog.library_revision}</span> : null}
            {catalog && formatCatalogDate(catalog.updated_at) ? <span>Updated {formatCatalogDate(catalog.updated_at)}</span> : null}
          </div>
        </div>

        {catalogError ? (
          <section className="store-state store-state--error" role="alert">
            <div>
              <h2>Store catalog unavailable</h2>
              <p>{catalogError}</p>
            </div>
            <button type="button" className="store-refresh" onClick={() => setReloadKey((value) => value + 1)}>
              <RefreshIcon />
              <span>Try again</span>
            </button>
          </section>
        ) : catalogLoading && !catalog ? (
          <section className="store-state" aria-live="polite">
            <div className="store-loading-mark" aria-hidden="true"><img src="/mark.svg" alt="" /></div>
            <p>Loading this server’s published games…</p>
          </section>
        ) : catalog && catalog.games.length === 0 ? (
          <section className="store-state">
            <div className="store-loading-mark" aria-hidden="true"><img src="/mark.svg" alt="" /></div>
            <h2>No games published</h2>
            <p>This server’s catalog is valid, but no games have been published yet.</p>
          </section>
        ) : catalog && visibleGames.length === 0 ? (
          <section className="store-state store-state--compact">
            <h2>No matching games</h2>
            <p>Try another title or game ID.</p>
          </section>
        ) : (
          <div className="store-layout">
            <section className="store-catalog" aria-label="Published games">
              <div className="store-grid">
                {visibleGames.map((game) => (
                  <GameCard
                    game={game}
                    key={game.id}
                    selected={game.id === selectedId}
                    onSelect={() => setSelectedId(game.id)}
                  />
                ))}
              </div>
            </section>
            <aside className="store-detail-pane">
              {selectedGame ? (
                <GameInspector
                  game={selectedGame}
                  details={metadata}
                  loading={metadataLoading}
                  error={metadataError}
                  onRetry={() => setMetadataReloadKey((value) => value + 1)}
                />
              ) : (
                <EmptyInspector />
              )}
            </aside>
          </div>
        )}

        <footer className="store-footer">
          <span>Your games. Your server.</span>
          <span>Downloads are provided by the server hosting this catalog.</span>
        </footer>
      </main>
    </div>
  )
}
