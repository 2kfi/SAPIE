package state

import (
	"database/sql"
	"errors"
	"strings"
	"time"
)

// GameServer is the server-directory record accepted from an authenticated
// game-server session. Network identity and AppID are assigned by session
// handling, not trusted from the client payload.
type GameServer struct {
	SteamID           uint64 `json:"steam_id"`
	AppID             uint32 `json:"appid"`
	IP                uint32 `json:"ip"`
	Port              uint32 `json:"port"`
	QueryPort         uint32 `json:"query_port"`
	ServerName        string `json:"server_name"`
	MapName           string `json:"map_name"`
	GameDescription   string `json:"game_description"`
	Product           string `json:"product"`
	ModDir            string `json:"mod_dir"`
	Region            string `json:"region"`
	Tags              string `json:"tags"`
	GameData          string `json:"gamedata"`
	Dedicated         bool   `json:"dedicated"`
	PasswordProtected bool   `json:"password_protected"`
	Secure            bool   `json:"secure"`
	MaxPlayers        uint32 `json:"max_players"`
	NumPlayers        uint32 `json:"num_players"`
	BotPlayers        uint32 `json:"bot_players"`
	Version           uint32 `json:"version"`
	UpdatedAt         int64  `json:"updated_at"`
}

var ErrInvalidGameServer = errors.New("invalid game server record")

// UpsertGameServer persists the latest advertisement for one authenticated
// server identity. A server can advertise only one endpoint per AppID/SteamID.
func (s *Store) UpsertGameServer(server GameServer) error {
	if server.SteamID == 0 || server.AppID == 0 ||
		server.Port == 0 || server.Port > 65535 ||
		server.QueryPort == 0 || server.QueryPort > 65535 ||
		server.MaxPlayers > 65535 || server.NumPlayers > 65535 ||
		server.BotPlayers > 65535 {
		return ErrInvalidGameServer
	}
	for _, value := range []string{server.ServerName, server.MapName, server.GameDescription,
		server.Product, server.ModDir, server.Region, server.Tags, server.GameData} {
		if len(value) > 1024 {
			return ErrInvalidGameServer
		}
	}
	server.ServerName = strings.TrimSpace(server.ServerName)
	server.MapName = strings.TrimSpace(server.MapName)
	server.GameDescription = strings.TrimSpace(server.GameDescription)
	if server.UpdatedAt == 0 {
		server.UpdatedAt = time.Now().Unix()
	}
	_, err := s.db.Exec(`INSERT INTO game_servers (
		steam_id, appid, ip, port, query_port, server_name, map_name,
		game_description, product, mod_dir, region, tags, gamedata,
		dedicated, password_protected, secure, max_players, num_players,
		bot_players, version, updated_at
	) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
	ON CONFLICT(steam_id) DO UPDATE SET
		appid=excluded.appid, ip=excluded.ip, port=excluded.port,
		query_port=excluded.query_port, server_name=excluded.server_name,
		map_name=excluded.map_name, game_description=excluded.game_description,
		product=excluded.product, mod_dir=excluded.mod_dir, region=excluded.region,
		tags=excluded.tags, gamedata=excluded.gamedata, dedicated=excluded.dedicated,
		password_protected=excluded.password_protected, secure=excluded.secure,
		max_players=excluded.max_players, num_players=excluded.num_players,
		bot_players=excluded.bot_players, version=excluded.version, updated_at=excluded.updated_at`,
		server.SteamID, server.AppID, server.IP, server.Port, server.QueryPort,
		server.ServerName, server.MapName, server.GameDescription, server.Product,
		server.ModDir, server.Region, server.Tags, server.GameData, server.Dedicated,
		server.PasswordProtected, server.Secure, server.MaxPlayers, server.NumPlayers,
		server.BotPlayers, server.Version, server.UpdatedAt)
	return err
}

// DeleteGameServer removes the advertisement when its authenticated owner logs off.
func (s *Store) DeleteGameServer(steamID uint64) error {
	_, err := s.db.Exec(`DELETE FROM game_servers WHERE steam_id = ?`, steamID)
	return err
}

// GameServers returns persisted advertisements for an AppID, newest updates first.
func (s *Store) GameServers(appID uint32) ([]GameServer, error) {
	rows, err := s.db.Query(`SELECT steam_id, appid, ip, port, query_port, server_name,
		map_name, game_description, product, mod_dir, region, tags, gamedata,
		dedicated, password_protected, secure, max_players, num_players,
		bot_players, version, updated_at
		FROM game_servers WHERE appid = ? ORDER BY updated_at DESC, steam_id`, appID)
	if err != nil {
		return nil, err
	}
	defer rows.Close()
	servers := make([]GameServer, 0)
	for rows.Next() {
		var server GameServer
		if err := rows.Scan(&server.SteamID, &server.AppID, &server.IP, &server.Port,
			&server.QueryPort, &server.ServerName, &server.MapName, &server.GameDescription,
			&server.Product, &server.ModDir, &server.Region, &server.Tags, &server.GameData,
			&server.Dedicated, &server.PasswordProtected, &server.Secure, &server.MaxPlayers,
			&server.NumPlayers, &server.BotPlayers, &server.Version, &server.UpdatedAt); err != nil {
			return nil, err
		}
		servers = append(servers, server)
	}
	return servers, rows.Err()
}

var _ = sql.ErrNoRows
