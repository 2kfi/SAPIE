package state

import (
	"errors"
	"path/filepath"
	"testing"
)

func TestGameServerDirectoryPersistenceAndLifecycle(t *testing.T) {
	path := filepath.Join(t.TempDir(), "sapie.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	steamID, err := store.CreateAccount("server", "hash", "Dedicated Server")
	if err != nil {
		t.Fatal(err)
	}
	record := GameServer{
		SteamID: steamID, AppID: 480, IP: 0x7f000001, Port: 27015, QueryPort: 27016,
		ServerName: "  Test Server  ", MapName: "de_test", Dedicated: true,
		MaxPlayers: 16, NumPlayers: 4, BotPlayers: 1, Secure: true,
	}
	if err := store.UpsertGameServer(record); err != nil {
		t.Fatal(err)
	}
	servers, err := store.GameServers(480)
	if err != nil || len(servers) != 1 {
		t.Fatalf("servers = %+v, %v; want one record", servers, err)
	}
	got := servers[0]
	if got.SteamID != steamID || got.IP != record.IP || got.Port != record.Port ||
		got.QueryPort != record.QueryPort || got.ServerName != "Test Server" ||
		got.NumPlayers != 4 || !got.Dedicated || !got.Secure {
		t.Fatalf("stored server = %+v", got)
	}

	record.NumPlayers = 7
	record.ServerName = "Updated Server"
	if err := store.UpsertGameServer(record); err != nil {
		t.Fatal(err)
	}
	servers, err = store.GameServers(480)
	if err != nil || len(servers) != 1 || servers[0].NumPlayers != 7 ||
		servers[0].ServerName != "Updated Server" {
		t.Fatalf("updated servers = %+v, %v", servers, err)
	}
	if err := store.Close(); err != nil {
		t.Fatal(err)
	}

	store, err = Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	servers, err = store.GameServers(480)
	if err != nil || len(servers) != 1 || servers[0].SteamID != steamID {
		t.Fatalf("servers after reopen = %+v, %v", servers, err)
	}
	if err := store.DeleteGameServer(steamID); err != nil {
		t.Fatal(err)
	}
	servers, err = store.GameServers(480)
	if err != nil || len(servers) != 0 {
		t.Fatalf("servers after delete = %+v, %v", servers, err)
	}
}

func TestGameServerDirectoryRejectsInvalidRecords(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	if _, err := store.CreateAccount("server", "hash", "Server"); err != nil {
		t.Fatal(err)
	}
	for _, record := range []GameServer{
		{SteamID: SteamIDBase + 99, AppID: 480, Port: 27015, QueryPort: 27016},
		{SteamID: SteamIDBase + 1, AppID: 0, Port: 27015, QueryPort: 27016},
		{SteamID: SteamIDBase + 1, AppID: 480, Port: 0, QueryPort: 27016},
		{SteamID: SteamIDBase + 1, AppID: 480, Port: 27015, QueryPort: 65536},
		{SteamID: SteamIDBase + 1, AppID: 480, Port: 27015, QueryPort: 27016, ServerName: string(make([]byte, 1025))},
	} {
		if err := store.UpsertGameServer(record); !errors.Is(err, ErrInvalidGameServer) {
			t.Fatalf("UpsertGameServer(%+v) = %v, want ErrInvalidGameServer", record, err)
		}
	}
}
