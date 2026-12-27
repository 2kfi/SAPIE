package state

import (
	"database/sql"
	"errors"
	"testing"
)

func TestGameServerRegistrationLifecycle(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	id, err := store.CreateAccount("server", "hash", "Server")
	if err != nil {
		t.Fatal(err)
	}

	server := GameServer{SteamID: id, AppID: 480, IP: 0xcb00710a, Port: 27015,
		QueryPort: 27016, Name: "Test server", Map: "de_dust2", Dedicated: true,
		MaxPlayers: 16, Players: 4, Tags: "classic"}
	if err := store.UpsertGameServer(server); err != nil {
		t.Fatal(err)
	}
	server.Name, server.Players = "Updated server", 5
	if err := store.UpsertGameServer(server); err != nil {
		t.Fatal(err)
	}

	var count, players int
	var name string
	if err := store.db.QueryRow(`SELECT COUNT(*), MAX(server_name), MAX(num_players)
		FROM game_servers WHERE steam_id = ?`, id).Scan(&count, &name, &players); err != nil {
		t.Fatal(err)
	}
	if count != 1 || name != "Updated server" || players != 5 {
		t.Fatalf("registration = count %d, name %q, players %d", count, name, players)
	}
	if err := store.RemoveGameServer(id); err != nil {
		t.Fatal(err)
	}
	if err := store.RemoveGameServer(id); !errors.Is(err, sql.ErrNoRows) {
		t.Fatalf("second removal = %v, want sql.ErrNoRows", err)
	}
}

func TestGameServerRejectsInvalidAdvertisement(t *testing.T) {
	for _, server := range []GameServer{
		{SteamID: 1, AppID: 480, IP: 1, Port: 0, QueryPort: 27016},
		{SteamID: 1, AppID: 480, IP: 1, Port: 27015, QueryPort: 65536},
		{SteamID: 1, AppID: 480, IP: 1, Port: 27015, QueryPort: 27016, Name: string(make([]byte, 129))},
	} {
		if err := server.Validate(); !errors.Is(err, ErrInvalidGameServer) {
			t.Fatalf("invalid server error = %v", err)
		}
	}
}
