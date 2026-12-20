# Game metadata and artwork

SAPIE retrieves optional game metadata directly from public provider endpoints on each installation. Provider access is read-only and credential-free. SAPIE does not distribute API keys, OAuth credentials, client secrets, bot passwords or provider tokens, and it does not proxy metadata requests through the SAPIE server.

Metadata is supplemental to the locally saved game record. A provider is queried only with the exact non-zero Steam AppID already assigned to that record. SAPIE never derives an AppID from an executable name or silently associates a title based on approximate matching.

## Supported providers

| Provider | Role | Endpoint | Credentials |
| --- | --- | --- | --- |
| Steam Storefront | Primary metadata and artwork | `https://store.steampowered.com/api/appdetails?appids={appid}&l=english` | None |
| Wikidata Query Service v2 | Supplemental descriptive facts | `https://query-next.wikidata.org/sparql` | None |

### Steam Storefront

The App Details endpoint is an undocumented, best-effort Storefront integration. SAPIE keeps the HTTP and response parser isolated in `SteamStorefrontProvider`; a Valve response or endpoint change must not affect the normalized metadata model or cache reader.

The parser reads available fields only: name, short and detailed descriptions, developers, publishers, release date, genres, categories, supported operating systems, the Steam required-age value, website, system requirements, screenshots and trailer metadata. Missing fields remain absent. The Steam required-age value is not represented as an ESRB, PEGI or other formal age-rating classification.

Artwork candidates include the Storefront `header_image`, background image URLs and screenshot URLs, together with legacy Steam CDN paths for `library_600x900.jpg`, `library_hero.jpg` and `library_logo.png`. These CDN paths are candidates, not guarantees. A candidate is only cached after a successful HTTPS response with an allowed Steam host, a bounded response size and a recognized image file signature. Missing legacy variants are ignored. Video URLs are retained as metadata; video files are not downloaded.

The endpoint has no documented public rate guarantee. SAPIE therefore refreshes records sequentially, keeps successful metadata cached indefinitely, limits artwork downloads per game, uses request timeouts and backs off after temporary failures or HTTP 429 responses. Existing records are revalidated only when the user explicitly requests a recache. The endpoint is not a contractual API and may omit games, delisted entries or region-specific data.

### Wikidata

SAPIE uses the public v2 SPARQL endpoint with the exact Steam application identifier property `P1733`. The query is bounded to one identifier and at most 32 result rows. It does not perform full-database scans, title searches or broad regular-expression queries.

Wikidata is used only when the identifier resolves to exactly one distinct entity. Ambiguous results are discarded rather than merged. Available English labels/descriptions, release date, official website, developer, publisher, genre and platform statements supplement the Steam record; an existing Steam value is not overwritten by supplemental values.

The endpoint is public and does not require an API key. SAPIE sends one query at a time, includes a descriptive User-Agent and uses a 15-second query timeout. The WDQS operator publishes service limits and asks clients to avoid expensive queries; SAPIE's exact-identifier query, indefinite local cache and explicit-only revalidation are designed to keep traffic low. The current published anonymous-client limit is about 4 queries per second, no more than 240 requests per minute, with about 18 concurrent queries. SAPIE currently makes only one provider request at a time.

References:
- [Wikidata Query Service API and current v2 endpoint](https://www.wikidata.org/wiki/Wikidata:SPARQL_query_service/API)
- [Wikidata Query Service usage limits](https://www.wikidata.org/wiki/Wikidata:SPARQL_query_service/API#Rate_limits)

### PCGamingWiki

PCGamingWiki was evaluated but is not enabled as a provider. Its documentation describes the built-in MediaWiki API and Cargo extensions, but the structured Cargo query endpoint is the useful path for the technical compatibility fields SAPIE would need. PCGamingWiki's API documentation states that anonymous access to `cargoquery` was disabled on August 30, 2026 and that the endpoint requires a bot password with the relevant Cargo permission. An anonymous request to a suitable PCGamingWiki technical-data endpoint could not be independently verified for this implementation, so SAPIE does not call any PCGamingWiki endpoint. The same documentation currently specifies a limit of 60 requests per minute and a 60-second IP block after rate-limit violations, and asks API clients to use a descriptive User-Agent.

SAPIE will not add bot credentials or scrape pages to work around that restriction. No Cargo requests are made. A future integration would require a stable, useful anonymous endpoint that meets SAPIE's no-credentials requirement.

Reference: [PCGamingWiki API requirements and changelog](https://www.pcgamingwiki.com/wiki/PCGamingWiki:API).

## Normalized metadata

The provider-neutral `GameMetadata` model is keyed by the saved Steam AppID. All descriptive values are optional; list fields are empty when the provider supplies no values.

The model includes title, short and long descriptions, developers, publishers, release date, genres, categories, supported platforms, available game modes, age information, official website, per-platform system requirements, screenshots, video metadata, and typed artwork assets (cover, hero, logo, header and screenshot). Each source record retains its provider ID, source URL, attribution, optional license and last successful fetch/validation timestamps.

Steam and Wikidata responses are normalized independently. A provider error does not discard another provider's record. Metadata returned by a provider for a different AppID is rejected.

## Local artwork and precedence

The launcher resolves cover artwork in this order:

1. Existing user-selected local cover path from `GameRecord.cover_path`.
2. Existing validated remote cover file in the metadata artwork cache.
3. The existing deterministic AppID monogram.
4. The launcher's honest missing-art surface when there is no real AppID.

Automatic metadata refresh never changes `GameRecord.cover_path`, moves the user's image or replaces their selected artwork. If the selected image is no longer available, SAPIE can fall back to a cached remote cover without modifying the saved path.

Only HTTPS Steam Storefront/CDN artwork hosts are downloaded by the Steam provider. Automatic redirects are disabled for artwork requests, so a redirect target is never contacted. Downloads are bounded to 20 MiB, limited to 12 candidate files per game refresh, and accepted only when their bytes match a supported PNG, JPEG, WebP, GIF or BMP signature. HTML error pages and unknown payloads are never saved as images.

Artwork is saved as actual files. Cache filenames are stable hashes of the AppID, artwork kind and source URL; writes use a temporary file and atomic replacement. No fake covers or generated artwork are introduced.

## Cache layout and refresh

The root is SAPIE's existing per-user application data directory, returned by `dirs::data_dir()` and joined with `com.sapie.launcher`. The metadata cache is deliberately separate from `launcher-state.json`; the state schema and Steamworks ABI are unchanged.

The relevant layout is:

```text
com.sapie.launcher/
├── launcher-state.json
└── cache/
    ├── metadata/
    │   ├── steam/<stable-hash>.json
    │   └── wikidata/<stable-hash>.json
    └── artwork/
        ├── covers/
        ├── heroes/
        ├── logos/
        ├── headers/
        └── screenshots/
```

Metadata records contain the normalized values, provider identifier and source URL, attribution/licensing fields, last successful fetch and validation timestamps, ETag and Last-Modified validators when supplied, retry/backoff state and cached artwork file paths. Legacy `expires_at` values in existing cache files are ignored; the metadata cache does not expire automatically.

The cache policy is:

- Successfully cached metadata and artwork metadata are retained indefinitely; there is no time-based expiry.
- A cache-first local read happens during launcher initialization; it does not wait for a provider.
- Automatic background fetches are limited to AppIDs that have no successful provider cache yet. Established records are not refreshed on a schedule.
- Users can force a recache for all games from Settings or for an individual game from its Library three-dots menu. These actions run on the metadata worker, never in the Rune render path or input callback.
- Explicit recache requests send stored ETag and Last-Modified validators. HTTP 304 updates the validation timestamp without replacing metadata or re-downloading existing artwork.
- A changed provider response refreshes normalized metadata. Existing artwork files are reused when the artwork kind and source URL are unchanged; screenshot URLs remain metadata and are not downloaded until a UI feature needs them.
- Cached values remain usable during refresh and after offline/provider failures.
- Provider failures are isolated and logged. HTTP 429 Retry-After values are respected when supplied; other temporary failures use bounded exponential backoff, including for explicit recache requests.
- Image files are retained until their associated cache is removed or a changed source produces a new asset. They are not embedded in JSON or SQLite.

All provider and artwork requests are sequential in the current launcher worker. Timeouts and bounded payload sizes prevent one remote endpoint from blocking the Rune UI thread or consuming unbounded memory.

## Attribution, licensing and limitations

Steam Storefront content and artwork are attributed to Steam/Valve in the cache; SAPIE does not claim that Steam artwork is licensed for redistribution. Users remain responsible for rights to content they choose to use. No Steam license is inferred from an accessible image URL.

Wikidata data is marked CC0 1.0 and attributed to Wikidata contributors. PCGamingWiki content is not currently fetched or cached.

This integration is best-effort. Steam may return no data for an AppID, region-specific or delisted applications may differ, a provider can change its response format, and an artwork variant may not exist. SAPIE displays only fields it actually receives and validates. Offline library launch and local artwork continue to work without any metadata provider being reachable.
