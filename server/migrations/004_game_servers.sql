CREATE TABLE IF NOT EXISTS game_servers (
    steam_id INTEGER PRIMARY KEY REFERENCES accounts(steam_id) ON DELETE CASCADE,
    appid INTEGER NOT NULL,
    ip INTEGER NOT NULL,
    port INTEGER NOT NULL,
    query_port INTEGER NOT NULL,
    server_name TEXT NOT NULL DEFAULT '',
    map_name TEXT NOT NULL DEFAULT '',
    game_description TEXT NOT NULL DEFAULT '',
    product TEXT NOT NULL DEFAULT '',
    mod_dir TEXT NOT NULL DEFAULT '',
    region TEXT NOT NULL DEFAULT '',
    tags TEXT NOT NULL DEFAULT '',
    gamedata TEXT NOT NULL DEFAULT '',
    dedicated INTEGER NOT NULL DEFAULT 0,
    password_protected INTEGER NOT NULL DEFAULT 0,
    secure INTEGER NOT NULL DEFAULT 0,
    max_players INTEGER NOT NULL DEFAULT 0,
    num_players INTEGER NOT NULL DEFAULT 0,
    bot_players INTEGER NOT NULL DEFAULT 0,
    version INTEGER NOT NULL DEFAULT 0,
    updated_at INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS game_servers_appid_updated
    ON game_servers(appid, updated_at DESC);
