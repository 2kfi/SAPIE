package state

import (
	"database/sql"
	"errors"
	"testing"
	"time"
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


func TestGameServersByAppIDReturnsOnlyFreshMatchingTitle(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil { t.Fatal(err) }
	defer store.Close()

	first, err := store.CreateAccount("first", "hash", "First")
	if err != nil { t.Fatal(err) }
	second, err := store.CreateAccount("second", "hash", "Second")
	if err != nil { t.Fatal(err) }
	other, err := store.CreateAccount("other", "hash", "Other")
	if err != nil { t.Fatal(err) }

	for _, server := range []GameServer{
		{SteamID:first, AppID:480, IP:0xcb007101, Port:27015, QueryPort:27016, Name:"First"},
		{SteamID:second, AppID:480, IP:0xcb007102, Port:27015, QueryPort:27016, Name:"Second"},
		{SteamID:other, AppID:730, IP:0xcb007103, Port:27015, QueryPort:27016, Name:"Other title"},
	} {
		if err := store.UpsertGameServer(server); err != nil { t.Fatal(err) }
	}

	// Normalize timestamps so the secondary SteamID ordering assertion is
	// deterministic even if the test crosses a wall-clock second boundary.
	if _, err := store.db.Exec(`UPDATE game_servers SET updated_at = ?`, time.Now().Unix()); err != nil {
		t.Fatal(err)
	}
	servers, err := store.GameServersByAppID(480)
	if err != nil { t.Fatal(err) }
	if len(servers) != 2 {
		t.Fatalf("got %d title-480 servers, want 2: %+v", len(servers), servers)
	}
	if servers[0].SteamID != first || servers[1].SteamID != second {
		t.Fatalf("unexpected deterministic server order: %+v", servers)
	}
	if _, err := store.GameServersByAppID(0); !errors.Is(err, ErrInvalidGameServer) {
		t.Fatalf("zero AppID error = %v, want ErrInvalidGameServer", err)
	}
}


func TestGameServersByAppIDExcludesExpiredRegistrations(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil { t.Fatal(err) }
	defer store.Close()
	id, err := store.CreateAccount("expired-server", "hash", "Expired")
	if err != nil { t.Fatal(err) }
	server := GameServer{SteamID:id, AppID:480, IP:0xcb00710a, Port:27015, QueryPort:27016}
	if err := store.UpsertGameServer(server); err != nil { t.Fatal(err) }
	if _, err := store.db.Exec(`UPDATE game_servers SET updated_at = 1 WHERE steam_id = ?`, id); err != nil {
		t.Fatal(err)
	}
	servers, err := store.GameServersByAppID(480)
	if err != nil { t.Fatal(err) }
	if len(servers) != 0 {
		t.Fatalf("expired registrations returned %d servers, want none", len(servers))
	}
}
