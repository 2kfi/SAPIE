package state

import (
	"database/sql"
	"errors"
)

var ErrInvalidGameServer = errors.New("invalid game server registration")

// GameServer contains the directory fields accepted from an authenticated
// game-server session. SteamID is assigned from the session, not the payload.
type GameServer struct {
	SteamID           uint64
	AppID             uint32
	IP                uint32
	Port              uint32
	QueryPort         uint32
	Name              string
	Map               string
	Description       string
	Product           string
	ModDir            string
	Region            string
	Tags              string
	GameData          string
	Dedicated         bool
	PasswordProtected bool
	Secure            bool
	MaxPlayers        uint32
	Players           uint32
	BotPlayers        uint32
	Version           uint32
}

func (g GameServer) Validate() error {
	if g.SteamID == 0 || g.AppID == 0 || g.IP == 0 ||
		g.Port == 0 || g.Port > 65535 || g.QueryPort == 0 || g.QueryPort > 65535 ||
		g.MaxPlayers > 65535 || g.Players > 65535 || g.BotPlayers > 65535 ||
		len(g.Name) > 128 || len(g.Map) > 128 || len(g.Description) > 256 ||
		len(g.Product) > 128 || len(g.ModDir) > 128 || len(g.Region) > 64 ||
		len(g.Tags) > 256 || len(g.GameData) > 256 {
		return ErrInvalidGameServer
	}
	for _, value := range []string{g.Name, g.Map, g.Description, g.Product, g.ModDir, g.Region, g.Tags, g.GameData} {
		for _, r := range value {
			if r == 0 {
				return ErrInvalidGameServer
			}
		}
	}
	if g.MaxPlayers > 0 && g.Players > g.MaxPlayers+g.BotPlayers {
		return ErrInvalidGameServer
	}
	return nil
}

// UpsertGameServer replaces the authenticated account's directory entry.
func (s *Store) UpsertGameServer(g GameServer) error {
	if err := g.Validate(); err != nil {
		return err
	}
	_, err := s.db.Exec(`INSERT INTO game_servers (
		steam_id, appid, ip, port, query_port, server_name, map_name,
		game_description, product, mod_dir, region, tags, gamedata, dedicated,
		password_protected, secure, max_players, num_players, bot_players, version, updated_at
	) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?,
		CAST(strftime('%s', 'now') AS INTEGER))
	ON CONFLICT(steam_id) DO UPDATE SET
		appid=excluded.appid, ip=excluded.ip, port=excluded.port,
		query_port=excluded.query_port, server_name=excluded.server_name,
		map_name=excluded.map_name, game_description=excluded.game_description,
		product=excluded.product, mod_dir=excluded.mod_dir, region=excluded.region,
		tags=excluded.tags, gamedata=excluded.gamedata, dedicated=excluded.dedicated,
		password_protected=excluded.password_protected, secure=excluded.secure,
		max_players=excluded.max_players, num_players=excluded.num_players,
		bot_players=excluded.bot_players, version=excluded.version, updated_at=excluded.updated_at`,
		g.SteamID, g.AppID, g.IP, g.Port, g.QueryPort, g.Name, g.Map, g.Description, g.Product,
		g.ModDir, g.Region, g.Tags, g.GameData, g.Dedicated, g.PasswordProtected, g.Secure,
		g.MaxPlayers, g.Players, g.BotPlayers, g.Version)
	return err
}

// RemoveGameServer removes only the entry belonging to the authenticated account.
func (s *Store) RemoveGameServer(steamID uint64) error {
	result, err := s.db.Exec(`DELETE FROM game_servers WHERE steam_id = ?`, steamID)
	if err != nil {
		return err
	}
	n, err := result.RowsAffected()
	if err != nil {
		return err
	}
	if n == 0 {
		return sql.ErrNoRows
	}
	return nil
}

// GameServerBySteamID returns the directory entry for one authenticated server.
func (s *Store) GameServerBySteamID(steamID uint64) (GameServer, error) {
	var g GameServer
	err := s.db.QueryRow(`SELECT steam_id, appid, ip, port, query_port, server_name,
		map_name, game_description, product, mod_dir, region, tags, gamedata,
		dedicated, password_protected, secure, max_players, num_players, bot_players, version
		FROM game_servers WHERE steam_id = ?`, steamID).Scan(
		&g.SteamID, &g.AppID, &g.IP, &g.Port, &g.QueryPort, &g.Name,
		&g.Map, &g.Description, &g.Product, &g.ModDir, &g.Region, &g.Tags,
		&g.GameData, &g.Dedicated, &g.PasswordProtected, &g.Secure,
		&g.MaxPlayers, &g.Players, &g.BotPlayers, &g.Version)
	return g, err
}

// GameServerCount returns the number of currently registered servers.
func (s *Store) GameServerCount() (int, error) {
	var count int
	err := s.db.QueryRow(`SELECT COUNT(*) FROM game_servers`).Scan(&count)
	return count, err
}


// GameServersByAppID returns the live directory entries for one title.
// Registrations are refreshed by the authenticated game-server session; entries
// older than 30 seconds are excluded so a crashed process does not remain listed.
func (s *Store) GameServersByAppID(appID uint32) ([]GameServer, error) {
	if appID == 0 {
		return nil, ErrInvalidGameServer
	}
	rows, err := s.db.Query(`SELECT steam_id, appid, ip, port, query_port, server_name,
		map_name, game_description, product, mod_dir, region, tags, gamedata,
		dedicated, password_protected, secure, max_players, num_players, bot_players, version
		FROM game_servers
		WHERE appid = ? AND updated_at >= CAST(strftime('%s', 'now') AS INTEGER) - 30
		ORDER BY updated_at DESC, steam_id ASC
		LIMIT 1000`, appID)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	servers := make([]GameServer, 0)
	for rows.Next() {
		var g GameServer
		if err := rows.Scan(
			&g.SteamID, &g.AppID, &g.IP, &g.Port, &g.QueryPort, &g.Name,
			&g.Map, &g.Description, &g.Product, &g.ModDir, &g.Region, &g.Tags,
			&g.GameData, &g.Dedicated, &g.PasswordProtected, &g.Secure,
			&g.MaxPlayers, &g.Players, &g.BotPlayers, &g.Version,
		); err != nil {
			return nil, err
		}
		servers = append(servers, g)
	}
	return servers, rows.Err()
}
