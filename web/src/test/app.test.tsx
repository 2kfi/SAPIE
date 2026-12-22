import { beforeEach, describe, expect, it } from 'vitest'
import { fireEvent, render, screen } from '@testing-library/react'
import App from '../App'
import { mockFetch } from './fetch'

const catalog = {
  schema_version: 1,
  library_revision: 7,
  updated_at: '2026-12-20T18:00:00Z',
  games: [
    {
      id: '123456',
      name: 'Example Adventure',
      metadata: '123456/metadata.json',
      poster: '123456/metadata_art/poster.webp',
    },
    { id: '654321', name: 'Standalone Project', metadata: '654321/metadata.json' },
  ],
}

const metadata = {
  schema_version: 1,
  game_id: '123456',
  game: {
    friendly_name: 'Example Adventure',
    is_steam_game: true,
    steam: { appid: 123456, store_url: 'https://store.steampowered.com/app/123456' },
    developers: ['Example Studio'],
    publishers: ['Example Publisher'],
    genres: ['Adventure'],
    platforms: ['Windows', 'Linux'],
    release_date: '2024-04-05',
    short_description: 'A game published to this SAPIE server.',
  },
  metadata_art: {
    assets: {
      poster: {
        path: 'metadata_art/poster.webp',
        mime_type: 'image/webp',
        size_bytes: 100,
        sha256: 'a'.repeat(64),
      },
    },
  },
  installation: {
    game_root: 'GAME_ROOT',
    required_artifacts: ['base-001'],
    artifacts: [
      {
        id: 'base-001',
        file: 'game-package-001.tar.gz',
        kind: 'base_package',
        required_for_game_install: true,
        archive: { format: 'tar.gz', size_bytes: 1572864, sha256: 'b'.repeat(64) },
      },
      {
        id: 'hd-textures',
        file: 'game-package-hd.tar.gz',
        kind: 'addon',
        required_for_game_install: false,
        archive: { format: 'tar.gz', size_bytes: 524288, sha256: 'c'.repeat(64) },
      },
    ],
  },
}

function setupFetch() {
  return mockFetch((url) => {
    if (url.endsWith('/api/v1/config')) return { json: { allow_register: true } }
    if (url.endsWith('/api/v1/library')) return { json: catalog }
    if (url.endsWith('/api/v1/library/123456/metadata.json')) return { json: metadata }
    if (url.endsWith('/api/v1/library/654321/metadata.json')) {
      return {
        json: {
          ...metadata,
          game_id: '654321',
          game: { friendly_name: 'Standalone Project', is_steam_game: false },
          installation: { game_root: 'GAME_ROOT', required_artifacts: [], artifacts: [] },
        },
      }
    }
    return undefined
  })
}

describe('SAPIE Store', () => {
  beforeEach(() => {
    window.location.hash = ''
    setupFetch()
  })

  it('opens the branded login and registration screens from the public Store', async () => {
    render(<App />)
    expect(await screen.findByRole('heading', { name: 'Browse games' })).toBeInTheDocument()

    fireEvent.click(screen.getByRole('button', { name: 'Sign in' }))
    expect(await screen.findByRole('heading', { name: 'SAPIE' })).toBeInTheDocument()
    fireEvent.click(await screen.findByRole('button', { name: 'Create an account' }))
    expect(await screen.findByRole('heading', { name: 'Create an account' })).toBeInTheDocument()
  })

  it('loads the published catalog and presents the Store, not the desktop app shell', async () => {
    render(<App />)
    expect(await screen.findByRole('heading', { name: 'Browse games' })).toBeInTheDocument()
    expect(await screen.findByRole('button', { name: 'View details for Example Adventure' })).toBeInTheDocument()
    expect(screen.getByText('2 of 2 games')).toBeInTheDocument()
    expect(screen.getByText('STORE')).toBeInTheDocument()
    expect(screen.queryByRole('button', { name: 'Friends' })).not.toBeInTheDocument()
    expect(screen.queryByRole('button', { name: 'Sign out' })).not.toBeInTheDocument()
  })

  it('loads metadata and provides direct links for required and optional packages', async () => {
    const fetchMock = setupFetch()
    render(<App />)
    fireEvent.click(await screen.findByRole('button', { name: 'View details for Example Adventure' }))

    expect(await screen.findByRole('heading', { name: 'Example Adventure' })).toBeInTheDocument()
    expect(screen.getByText('A game published to this SAPIE server.')).toBeInTheDocument()
    expect(screen.getByText('Example Studio')).toBeInTheDocument()
    expect(screen.getByText('1.5 MiB')).toBeInTheDocument()

    const baseDownload = screen.getByRole('link', { name: 'Download base package' })
    expect(baseDownload).toHaveAttribute('href', '/api/v1/library/123456/game-package-001.tar.gz')
    expect(baseDownload).toHaveAttribute('download')
    const addonDownload = screen.getByRole('link', { name: 'Download add-on' })
    expect(addonDownload).toHaveAttribute('href', '/api/v1/library/123456/game-package-hd.tar.gz')

    expect(fetchMock.mock.calls.some(([url]) =>
      String(url).endsWith('/api/v1/library/123456/metadata.json'))).toBe(true)
    expect(screen.queryByRole('button', { name: /Install|Play/ })).not.toBeInTheDocument()
  })

  it('filters catalog titles by name and game ID', async () => {
    render(<App />)
    await screen.findByRole('button', { name: 'View details for Example Adventure' })
    fireEvent.change(screen.getByRole('searchbox', { name: 'Search games' }), {
      target: { value: '654321' },
    })
    expect(screen.getByRole('button', { name: 'View details for Standalone Project' })).toBeInTheDocument()
    expect(screen.queryByRole('button', { name: 'View details for Example Adventure' })).not.toBeInTheDocument()
    expect(screen.getByText('1 of 2 games')).toBeInTheDocument()
  })

  it('shows an honest empty state for a published empty catalog', async () => {
    mockFetch(() => ({ json: { ...catalog, games: [] } }))
    render(<App />)
    expect(await screen.findByRole('heading', { name: 'No games published' })).toBeInTheDocument()
  })

  it('offers retry when no catalog has been published yet', async () => {
    mockFetch((url) => url.endsWith('/api/v1/library')
      ? { status: 503, text: 'game library unavailable' }
      : undefined)
    render(<App />)
    expect(await screen.findByRole('heading', { name: 'Store catalog unavailable' })).toBeInTheDocument()
    expect(screen.getByText('The published game library is not available on this server yet.')).toBeInTheDocument()
    expect(screen.getByRole('button', { name: 'Try again' })).toBeInTheDocument()
  })

  it('does not create a download link for an unsafe package path', async () => {
    const unsafeMetadata = {
      ...metadata,
      installation: {
        ...metadata.installation,
        artifacts: [{
          ...metadata.installation.artifacts[0],
          file: '../../private/secret.tar.gz',
        }],
      },
    }
    mockFetch((url) => {
      if (url.endsWith('/api/v1/library')) return { json: catalog }
      if (url.endsWith('/api/v1/library/123456/metadata.json')) return { json: unsafeMetadata }
      return undefined
    })
    render(<App />)
    fireEvent.click(await screen.findByRole('button', { name: 'View details for Example Adventure' }))
    expect(await screen.findByRole('heading', { name: 'Example Adventure' })).toBeInTheDocument()
    expect(screen.getByText('Unavailable')).toBeInTheDocument()
  })
})
