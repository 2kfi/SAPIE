package state

import (
	"database/sql"
	"encoding/json"
	"errors"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"github.com/sapie/sapie/server/internal/auth"
)

func TestAdminTokenPersists(t *testing.T) {
	path := filepath.Join(t.TempDir(), "sapie.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	if token, err := store.AdminToken(); err != nil || token != "" {
		t.Fatalf("fresh token = %q, %v; want empty", token, err)
	}
	if err := store.SetAdminToken("token-a"); err != nil {
		t.Fatal(err)
	}
	if err := store.Close(); err != nil {
		t.Fatal(err)
	}

	store, err = Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	token, err := store.AdminToken()
	if err != nil || token != "token-a" {
		t.Fatalf("reopened token = %q, %v; want token-a", token, err)
	}
	if err := store.SetAdminToken("token-b"); err != nil {
		t.Fatal(err)
	}
	token, err = store.AdminToken()
	if err != nil || token != "token-b" {
		t.Fatalf("overwritten token = %q, %v; want token-b", token, err)
	}
}

func TestAccounts(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()

	ids := make([]uint64, 0, 2)
	for _, name := range []string{"alice", "bob"} {
		id, err := store.CreateAccount(name, "hashed-"+name, name)
		if err != nil {
			t.Fatal(err)
		}
		if id <= SteamIDBase {
			t.Fatalf("steam id %d not above base %d", id, SteamIDBase)
		}
		ids = append(ids, id)
	}
	if ids[0] == ids[1] {
		t.Fatalf("duplicate steam id %d", ids[0])
	}

	accounts, err := store.ListAccounts()
	if err != nil {
		t.Fatal(err)
	}
	if len(accounts) != 2 {
		t.Fatalf("got %d accounts, want 2", len(accounts))
	}
	for _, a := range accounts {
		if strings.Contains(a.Username, "hashed") {
			t.Fatal("password hash leaked into public account")
		}
	}

	auth, err := store.AccountByUsername("alice")
	if err != nil {
		t.Fatal(err)
	}
	if auth.PasswordHash != "hashed-alice" || auth.SteamID != ids[0] {
		t.Fatalf("unexpected auth account: %+v", auth)
	}

	if err := store.CreateSession(ids[0], "token-hash", time.Now().Add(time.Hour)); err != nil {
		t.Fatal(err)
	}
	if err := store.DeleteAccount(ids[0]); err != nil {
		t.Fatal(err)
	}
	if err := store.DeleteAccount(ids[0]); !errors.Is(err, sql.ErrNoRows) {
		t.Fatalf("got %v, want sql.ErrNoRows", err)
	}
	var sessions int
	if err := store.db.QueryRow(`SELECT COUNT(*) FROM sessions`).Scan(&sessions); err != nil {
		t.Fatal(err)
	}
	if sessions != 0 {
		t.Fatalf("session survived account deletion: %d", sessions)
	}
}

func TestAchievementStore(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()

	alice, err := store.CreateAccount("alice", "h1", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	bob, err := store.CreateAccount("bob", "h2", "Bob")
	if err != nil {
		t.Fatal(err)
	}
	want := Achievement{
		Appid: 480, ID: "first_kill", DisplayName: "First Kill",
		Description: "Kill one opponent", Hidden: true, Icon: "first.png",
	}
	first, err := store.UnlockAchievement(alice, want)
	if err != nil {
		t.Fatal(err)
	}
	if first.UnlockTime <= 0 || !first.Achieved || first.DisplayName != want.DisplayName ||
		first.Description != want.Description || !first.Hidden || first.Icon != want.Icon {
		t.Fatalf("stored unlock = %+v", first)
	}

	if _, err := store.db.Exec(`UPDATE achievements SET unlock_time = 1000 WHERE steam_id = ?`, alice); err != nil {
		t.Fatal(err)
	}
	changed := want
	changed.DisplayName = "Renamed"
	changed.UnlockTime = 9999
	again, err := store.UnlockAchievement(alice, changed)
	if err != nil {
		t.Fatal(err)
	}
	if again.UnlockTime != 1000 || again.DisplayName != "Renamed" {
		t.Fatalf("repeat unlock = %+v", again)
	}

	stats, err := store.StatsOf(alice)
	if err != nil {
		t.Fatal(err)
	}
	if stats.SteamID != alice || len(stats.Achievements) != 1 ||
		stats.Achievements[0].UnlockTime != 1000 || stats.Achievements[0].ID != "first_kill" {
		t.Fatalf("stats = %+v", stats)
	}
	other, err := store.StatsOf(bob)
	if err != nil || len(other.Achievements) != 0 {
		t.Fatalf("bob stats = %+v, %v", other, err)
	}

	lobbyID, err := store.CreateLobby(alice, 480, LobbyTypePublic, 2)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, bob, 480); err != nil {
		t.Fatal(err)
	}
	for _, id := range []uint64{alice, bob} {
		lobbies, err := store.LobbiesOf(id)
		if err != nil || len(lobbies) != 1 || lobbies[0] != lobbyID {
			t.Fatalf("lobbies of %d = %v, %v", id, lobbies, err)
		}
	}
}

func TestLobbySteamIDLayout(t *testing.T) {
	const accountID uint32 = 424242
	id := LobbySteamID(accountID)
	if !IsLobbySteamID(id) {
		t.Fatalf("LobbySteamID(%d) = %#x is not a server lobby ID", accountID, id)
	}
	if uint32(id) != accountID {
		t.Fatalf("low 32 bits = %d, want %d", uint32(id), accountID)
	}
	if id>>56 != steamUniversePublic || (id>>52)&0xF != steamAccountTypeChat ||
		(id>>32)&0xFFFFF != steamChatInstanceFlags {
		t.Fatalf("universe/type/instance of %#x do not match the Chat Lobby|MMSLobby layout", id)
	}
	if IsLobbySteamID(SteamIDBase+1) || IsLobbySteamID(1) || IsLobbySteamID(LobbySteamID(0)) {
		t.Fatal("user and non-lobby IDs must not pass the lobby check")
	}
}

func TestCreateLobbyUsesServerLobbySteamID(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()

	owner, err := store.CreateAccount("owner", "hashed", "Owner")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("guest", "hashed", "Guest"); err != nil {
		t.Fatal(err)
	}
	ids := make([]uint64, 0, 3)
	for i := 0; i < 3; i++ {
		id, err := store.CreateLobby(owner, 480, LobbyTypePublic, 4)
		if err != nil {
			t.Fatal(err)
		}
		if !IsLobbySteamID(id) {
			t.Fatalf("create %d: %#x is not a server lobby ID", i, id)
		}
		ids = append(ids, id)
	}
	for i := 1; i < len(ids); i++ {
		if ids[i] == ids[i-1] || uint32(ids[i]) <= uint32(ids[i-1]) {
			t.Fatalf("account IDs are not monotonic: %v", ids)
		}
	}
	lobby, err := store.Lobby(ids[0])
	if err != nil || lobby.LobbyID != ids[0] || lobby.Owner != owner {
		t.Fatalf("stored lobby = %+v, %v", lobby, err)
	}
	if err := store.JoinLobby(ids[0], owner+1, 480); err != nil {
		t.Fatal(err)
	}
	members, err := store.LobbyMembers(ids[0])
	if err != nil || len(members) != 2 {
		t.Fatalf("members = %v, %v", members, err)
	}
}

func TestLobbyAccountIDSurvivesReopen(t *testing.T) {
	path := filepath.Join(t.TempDir(), "sapie.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	owner, err := store.CreateAccount("owner", "hashed", "Owner")
	if err != nil {
		t.Fatal(err)
	}
	first, err := store.CreateLobby(owner, 480, LobbyTypePublic, 4)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.Close(); err != nil {
		t.Fatal(err)
	}
	store, err = Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	second, err := store.CreateLobby(owner, 480, LobbyTypePublic, 4)
	if err != nil {
		t.Fatal(err)
	}
	if second == first || uint32(second) <= uint32(first) {
		t.Fatalf("reopened account IDs collide: %#x then %#x", first, second)
	}
}

func TestLegacyAchievementSchemaUpgrade(t *testing.T) {
	path := filepath.Join(t.TempDir(), "legacy.db")
	legacy, err := sql.Open("sqlite", "file:"+path)
	if err != nil {
		t.Fatal(err)
	}
	_, err = legacy.Exec(`CREATE TABLE accounts (steam_id INTEGER PRIMARY KEY, username TEXT NOT NULL UNIQUE,
		password_hash TEXT NOT NULL, persona_name TEXT NOT NULL, created_at INTEGER NOT NULL DEFAULT 0);
		CREATE TABLE achievements (steam_id INTEGER NOT NULL REFERENCES accounts(steam_id),
		appid INTEGER NOT NULL, name TEXT NOT NULL, achieved INTEGER NOT NULL DEFAULT 0,
		unlock_time INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (steam_id, appid, name));`)
	if err != nil {
		t.Fatal(err)
	}
	legacy.Close()

	for i := 0; i < 2; i++ {
		store, err := Open(path)
		if err != nil {
			t.Fatalf("open %d: %v", i, err)
		}
		accountID := uint64(0)
		if i == 0 {
			accountID, err = store.CreateAccount("alice", "h", "Alice")
		} else {
			var account *AuthAccount
			account, err = store.AccountByUsername("alice")
			if err == nil {
				accountID = account.SteamID
			}
		}
		if err != nil {
			t.Fatalf("account on open %d: %v", i, err)
		}
		unlock, err := store.UnlockAchievement(accountID, Achievement{Appid: 480, ID: "first_kill"})
		if err != nil || unlock.UnlockTime <= 0 {
			t.Fatalf("unlock on legacy schema = %+v, %v", unlock, err)
		}
		store.Close()
	}
}

func TestSetStatsPersistsAndScopesByAppID(t *testing.T) {
	path := filepath.Join(t.TempDir(), "stats.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	id, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	want := []Stat{
		{Name: "kills", Value: []byte{0, 1, 2, 255}},
		{Name: "deaths", Value: []byte{0, 1, 2, 255}},
	}
	if err := store.SetStats(id, 480, want); err != nil {
		t.Fatal(err)
	}
	if err := store.SetStats(id, 900, []Stat{{Name: "wins", Value: []byte("3")}}); err != nil {
		t.Fatal(err)
	}
	if err := store.SetStats(id, 480, []Stat{{Name: "kills", Value: []byte("9")}}); err != nil {
		t.Fatal(err)
	}
	if err := store.Close(); err != nil {
		t.Fatal(err)
	}

	store, err = Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	got, err := store.StatsOf(id)
	if err != nil {
		t.Fatal(err)
	}
	values := map[string]string{}
	apps := map[string]uint32{}
	for _, stat := range got.Stats {
		values[stat.Name] = string(stat.Value)
		apps[stat.Name] = stat.Appid
	}
	if values["kills"] != "9" || values["deaths"] != string([]byte{0, 1, 2, 255}) || values["wins"] != "3" {
		t.Fatalf("persisted stat values = %#v", values)
	}
	if apps["kills"] != 480 || apps["wins"] != 900 {
		t.Fatalf("stat app IDs = %#v", apps)
	}
}

func TestSetStatsRejectsInvalidBatchAtomically(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	id, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.SetStats(id, 480, []Stat{{Name: "kills", Value: []byte("1")}}); err != nil {
		t.Fatal(err)
	}
	for _, tc := range []struct {
		name string
		appid uint32
		stats []Stat
	}{
		{"zero app", 0, []Stat{{Name: "kills", Value: []byte("2")}}},
		{"empty batch", 480, nil},
		{"empty name", 480, []Stat{{Name: "", Value: []byte("2")}}},
		{"duplicate name", 480, []Stat{{Name: "kills"}, {Name: "kills"}}},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if err := store.SetStats(id, tc.appid, tc.stats); err == nil {
				t.Fatal("SetStats accepted invalid batch")
			}
		})
	}
	got, err := store.StatsOf(id)
	if err != nil {
		t.Fatal(err)
	}
	if len(got.Stats) != 1 || string(got.Stats[0].Value) != "1" {
		t.Fatalf("invalid batch partially changed stored stats: %+v", got.Stats)
	}
}

func TestStatsOfIncludesAppid(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	id, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	for _, row := range []struct {
		appid uint32
		name  string
	}{
		{480, "kills"}, {900, "wins"},
	} {
		if _, err := store.db.Exec(`INSERT INTO stats (steam_id, appid, name, value) VALUES (?, ?, ?, ?)`,
			id, row.appid, row.name, []byte("1")); err != nil {
			t.Fatal(err)
		}
	}
	stats, err := store.StatsOf(id)
	if err != nil {
		t.Fatal(err)
	}
	if len(stats.Stats) != 2 || stats.Stats[0].Appid != 480 || stats.Stats[1].Appid != 900 {
		t.Fatalf("stats appids = %+v", stats.Stats)
	}
	body, err := json.Marshal(stats)
	if err != nil {
		t.Fatal(err)
	}
	if strings.Contains(string(body), "appid") {
		t.Fatalf("admin stats JSON changed: %s", body)
	}
}

func TestPresenceMutationsAreAtomic(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	id, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.UpsertPresence(Presence{SteamID: id, Appid: 1, LobbyID: 1,
		RichPresence: map[string][]byte{"map": []byte("de_dust2")}}); err != nil {
		t.Fatal(err)
	}
	if err := store.SetConnectStr(id, "connect=127.0.0.1:27015"); err != nil {
		t.Fatal(err)
	}
	p, err := store.PresenceOf(id)
	if err != nil {
		t.Fatal(err)
	}
	if p.Appid != 1 || p.LobbyID != 1 || p.ConnectStr != "connect=127.0.0.1:27015" {
		t.Fatalf("connect write clobbered presence: %+v", p)
	}

	if err := store.UpdatePresence(id, "", 480, 42, map[string][]byte{"map": []byte("de_nuke")}); err != nil {
		t.Fatal(err)
	}
	p, err = store.PresenceOf(id)
	if err != nil {
		t.Fatal(err)
	}
	if p.Appid != 480 || p.LobbyID != 42 || p.ConnectStr != "connect=127.0.0.1:27015" ||
		string(p.RichPresence["map"]) != "de_nuke" {
		t.Fatalf("presence update clobbered connect string: %+v", p)
	}

	store.mu.Lock()
	done := make(chan error, 1)
	go func() { done <- store.SetConnectStr(id, "connect=late") }()
	select {
	case err := <-done:
		store.mu.Unlock()
		t.Fatalf("SetConnectStr ran while the store lock was held: %v", err)
	case <-time.After(20 * time.Millisecond):
	}
	store.mu.Unlock()
	if err := <-done; err != nil {
		t.Fatal(err)
	}
}

func TestSocialStore(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()

	alice, err := store.CreateAccount("alice", "h1", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	bob, err := store.CreateAccount("bob", "h2", "Bob")
	if err != nil {
		t.Fatal(err)
	}
	carol, err := store.CreateAccount("carol", "h3", "Carol")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.AddFriend(alice, bob); err != nil {
		t.Fatal(err)
	}
	friends, err := store.FriendsOf(alice)
	if err != nil || len(friends) != 1 || friends[0] != bob {
		t.Fatalf("friends of alice = %v, %v", friends, err)
	}
	friends, err = store.FriendsOf(bob)
	if err != nil || len(friends) != 1 || friends[0] != alice {
		t.Fatalf("friends of bob = %v, %v", friends, err)
	}

	err = store.UpsertPresence(Presence{
		SteamID: bob, PersonaName: "Bob", Appid: 480, LobbyID: 42,
		RichPresence: map[string][]byte{"map": []byte("de_dust2")},
	})
	if err != nil {
		t.Fatal(err)
	}
	if err := store.SetConnectStr(bob, "connect=127.0.0.1:27015"); err != nil {
		t.Fatal(err)
	}
	roster, err := store.FriendsPresence(alice)
	if err != nil || len(roster) != 1 {
		t.Fatalf("roster = %v, %v", roster, err)
	}
	friend := roster[0]
	if friend.SteamID != bob || friend.PersonaName != "Bob" || friend.Appid != 480 ||
		friend.LobbyID != 42 || friend.ConnectStr != "connect=127.0.0.1:27015" ||
		string(friend.RichPresence["map"]) != "de_dust2" {
		t.Fatalf("unexpected friend presence: %+v", friend)
	}
	if _, ok := friend.RichPresence[ConnectStrKey]; ok {
		t.Fatal("reserved connect_str leaked into rich presence")
	}

	if err := store.CreateSession(alice, "hash-alice", time.Now().Add(time.Hour)); err != nil {
		t.Fatal(err)
	}
	id, err := store.ResolveSession("hash-alice")
	if err != nil || id != alice {
		t.Fatalf("resolve session = %d, %v", id, err)
	}
	if _, err := store.ResolveSession("missing"); !errors.Is(err, sql.ErrNoRows) {
		t.Fatalf("resolve missing = %v", err)
	}

	lobbyID, err := store.CreateLobby(alice, 480, LobbyTypePublic, 2)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, bob, 480); err != nil {
		t.Fatal(err)
	}
	lobby, err := store.Lobby(lobbyID)
	if err != nil || !lobby.Joinable || lobby.Owner != alice {
		t.Fatalf("lobby = %+v, %v", lobby, err)
	}
	if len(lobby.Members) != 2 || lobby.Members[0] != alice || lobby.Members[1] != bob {
		t.Fatalf("lobby members = %v", lobby.Members)
	}
	if err := store.JoinLobby(lobbyID, carol, 480); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("over-limit join = %v", err)
	}
	if err := store.JoinLobby(999, carol, 480); !errors.Is(err, ErrLobbyNotFound) {
		t.Fatalf("missing lobby join = %v", err)
	}
	lobbies, err := store.Lobbies()
	if err != nil || len(lobbies) != 1 || len(lobbies[0].Members) != 2 {
		t.Fatalf("lobbies = %+v, %v", lobbies, err)
	}
}

func TestLobbyJoinRules(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	alice, err := store.CreateAccount("alice", "h1", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	bob, err := store.CreateAccount("bob", "h2", "Bob")
	if err != nil {
		t.Fatal(err)
	}
	carol, err := store.CreateAccount("carol", "h3", "Carol")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.AddFriend(alice, bob); err != nil {
		t.Fatal(err)
	}

	lobbyID, err := store.CreateLobby(alice, 480, LobbyTypePublic, 2)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, bob, 900); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("wrong appid join = %v", err)
	}
	if err := store.JoinLobby(lobbyID, bob, 480); err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, bob, 480); err != nil {
		t.Fatalf("repeat join = %v", err)
	}
	if err := store.JoinLobby(lobbyID, carol, 480); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("over-limit join = %v", err)
	}
	snapshot, err := store.Lobby(lobbyID)
	if err != nil {
		t.Fatal(err)
	}
	snapshot.Joinable = false
	if err := store.UpsertLobby(alice, snapshot); err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, carol, 480); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("unjoinable lobby join = %v", err)
	}

	private, err := store.CreateLobby(alice, 480, LobbyTypePrivate, 4)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(private, bob, 480); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("private lobby join = %v", err)
	}
	friends, err := store.CreateLobby(alice, 480, LobbyTypeFriendsOnly, 4)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(friends, bob, 480); err != nil {
		t.Fatalf("friend-only join = %v", err)
	}
	if err := store.JoinLobby(friends, carol, 480); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("stranger friends-only join = %v", err)
	}
}

func TestLobbySnapshotAndOwnership(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	alice, err := store.CreateAccount("alice", "h1", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	bob, err := store.CreateAccount("bob", "h2", "Bob")
	if err != nil {
		t.Fatal(err)
	}
	carol, err := store.CreateAccount("carol", "h3", "Carol")
	if err != nil {
		t.Fatal(err)
	}

	lobbyID := uint64(9001)
	snapshot := Lobby{
		LobbyID: lobbyID, Owner: alice, Appid: 480, Type: LobbyTypePublic,
		MemberLimit: 3, Joinable: true, Members: []uint64{alice},
	}
	if err := store.UpsertLobby(bob, snapshot); !errors.Is(err, ErrLobbyNotOwner) {
		t.Fatalf("non-owner snapshot = %v", err)
	}
	if err := store.UpsertLobby(alice, snapshot); err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, bob, 480); err != nil {
		t.Fatal(err)
	}
	snapshot.Members = []uint64{alice, bob}
	if err := store.UpsertLobby(alice, snapshot); err != nil {
		t.Fatal(err)
	}
	lobby, err := store.Lobby(lobbyID)
	if err != nil || len(lobby.Members) != 2 || lobby.Owner != alice {
		t.Fatalf("synced lobby = %+v, %v", lobby, err)
	}
	if err := store.ChangeLobbyOwner(lobbyID, bob, carol); !errors.Is(err, ErrLobbyNotOwner) {
		t.Fatalf("non-owner change = %v", err)
	}
	if err := store.ChangeLobbyOwner(lobbyID, alice, carol); !errors.Is(err, ErrLobbyUnavailable) {
		t.Fatalf("change to non-member = %v", err)
	}
	if err := store.ChangeLobbyOwner(lobbyID, alice, bob); err != nil {
		t.Fatal(err)
	}
	if err := store.LeaveLobby(lobbyID, alice); err != nil {
		t.Fatal(err)
	}
	lobby, err = store.Lobby(lobbyID)
	if err != nil || lobby.Owner != bob || len(lobby.Members) != 1 || lobby.Members[0] != bob {
		t.Fatalf("after owner left = %+v, %v", lobby, err)
	}
	if err := store.LeaveLobby(lobbyID, bob); err != nil {
		t.Fatal(err)
	}
	if _, err := store.Lobby(lobbyID); !errors.Is(err, ErrLobbyNotFound) {
		t.Fatalf("empty lobby survived: %v", err)
	}
	if err := store.UpsertLobby(alice, snapshot); err != nil {
		t.Fatal(err)
	}
	if err := store.DeleteLobby(lobbyID, bob); !errors.Is(err, ErrLobbyNotOwner) {
		t.Fatalf("non-owner delete = %v", err)
	}
	if err := store.DeleteLobby(lobbyID, alice); err != nil {
		t.Fatal(err)
	}
	if _, err := store.Lobby(lobbyID); !errors.Is(err, ErrLobbyNotFound) {
		t.Fatalf("deleted lobby survived: %v", err)
	}
}

func TestRotateSessionCapsExpiry(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	id, err := store.CreateAccount("alice", hash, "Alice")
	if err != nil {
		t.Fatal(err)
	}
	oldHash := auth.HashToken("old-token")
	if err := store.CreateSession(id, oldHash, time.Now().Add(72*time.Hour)); err != nil {
		t.Fatal(err)
	}
	cap := time.Now().Add(time.Hour)
	_, expiresAt, err := store.RotateSession(oldHash, auth.HashToken("new-token"), cap)
	if err != nil {
		t.Fatal(err)
	}
	if expiresAt > cap.Unix() {
		t.Fatalf("rotated expiry = %d, want <= %d", expiresAt, cap.Unix())
	}
	if _, err := store.ResolveSession(oldHash); err == nil {
		t.Fatal("old token survived rotation")
	}
	if got, err := store.ResolveSession(auth.HashToken("new-token")); err != nil || got != id {
		t.Fatalf("new token resolves to %d, %v", got, err)
	}
}

func TestJoinLobbyRejectsBlockedPair(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	alice, _ := store.CreateAccount("alice", hash, "Alice")
	bob, _ := store.CreateAccount("bob", hash, "Bob")
	carol, _ := store.CreateAccount("carol", hash, "Carol")
	dave, _ := store.CreateAccount("dave", hash, "Dave")

	ownerBlocked, err := store.CreateLobby(alice, 480, LobbyTypePublic, 4)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.BlockUser(alice, bob); err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(ownerBlocked, bob, 480); !errors.Is(err, ErrPairBlocked) {
		t.Fatalf("join blocked by owner = %v, want ErrPairBlocked", err)
	}
	if err := store.JoinLobby(ownerBlocked, carol, 480); err != nil {
		t.Fatalf("unblocked join = %v", err)
	}

	memberBlocked, err := store.CreateLobby(alice, 480, LobbyTypePublic, 4)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(memberBlocked, dave, 480); err != nil {
		t.Fatal(err)
	}
	if err := store.BlockUser(dave, carol); err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(memberBlocked, carol, 480); !errors.Is(err, ErrPairBlocked) {
		t.Fatalf("join blocked by member = %v, want ErrPairBlocked", err)
	}
}

func TestPersistentLimiterSurvivesRestart(t *testing.T) {
	path := filepath.Join(t.TempDir(), "sapie.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	limiter := auth.NewPersistentLimiter(store, nil)
	for i := 0; i < auth.MaxFailures; i++ {
		allowed, err := limiter.AllowBucket(auth.IPBucket("1.2.3.4"), auth.MaxFailures, auth.FailureWindow)
		if err != nil || !allowed {
			t.Fatalf("IP blocked after %d failures: %v, %v", i, allowed, err)
		}
		limiter.RecordFailure("1.2.3.4")
	}
	account := auth.AccountBucket(42)
	social := auth.SocialBucket(42)
	for i := 0; i < auth.MaxFailures; i++ {
		if err := limiter.RecordBucket(account); err != nil {
			t.Fatal(err)
		}
	}
	for i := 0; i < 3; i++ {
		if err := limiter.RecordBucket(social); err != nil {
			t.Fatal(err)
		}
	}
	if err := store.Close(); err != nil {
		t.Fatal(err)
	}

	store, err = Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	limiter = auth.NewPersistentLimiter(store, nil)
	if allowed, err := limiter.AllowBucket(auth.IPBucket("1.2.3.4"), auth.MaxFailures, auth.FailureWindow); err != nil || allowed {
		t.Fatalf("login lockout after restart = %v, %v", allowed, err)
	}
	if allowed, err := limiter.AllowBucket(account, auth.MaxFailures, auth.FailureWindow); err != nil || allowed {
		t.Fatalf("account lockout after restart = %v, %v", allowed, err)
	}
	if allowed, err := limiter.AllowBucket(social, 3, time.Hour); err != nil || allowed {
		t.Fatalf("social limit after restart = %v, %v", allowed, err)
	}
	if allowed, err := limiter.AllowBucket(auth.IPBucket("5.6.7.8"), auth.MaxFailures, auth.FailureWindow); err != nil || !allowed {
		t.Fatalf("unrelated IP after restart = %v, %v", allowed, err)
	}
}

func TestDeleteExpiredRates(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	now := time.Now()
	if err := store.AddRateEvent("old", now.Add(-2*time.Hour).Unix()); err != nil {
		t.Fatal(err)
	}
	if err := store.AddRateEvent("fresh", now.Unix()); err != nil {
		t.Fatal(err)
	}
	if _, err := store.DeleteExpiredRates(now.Add(-time.Hour).Unix()); err != nil {
		t.Fatal(err)
	}
	old, err := store.RateCount("old", 0)
	if err != nil || old != 0 {
		t.Fatalf("old rate count = %d, %v", old, err)
	}
	fresh, err := store.RateCount("fresh", 0)
	if err != nil || fresh != 1 {
		t.Fatalf("fresh rate count = %d, %v", fresh, err)
	}
}

func TestSyncLobbyIssuesAuthoritativeID(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	owner, err := store.CreateAccount("alice", hash, "Alice")
	if err != nil {
		t.Fatal(err)
	}

	snapshot := Lobby{
		Appid:           480,
		Type:            LobbyTypePublic,
		MemberLimit:     4,
		Joinable:        true,
		Members:         []uint64{owner},
		AssignRequestID: 77,
		Values:          map[string]string{"map": "derail"},
	}
	id, created, err := store.SyncLobby(owner, snapshot)
	if err != nil || !created {
		t.Fatalf("first sync = %d, %v, %v", id, created, err)
	}
	if !IsLobbySteamID(id) || uint32(id) == 0 {
		t.Fatalf("issued id = %#x, want server lobby SteamID", id)
	}
	again, created, err := store.SyncLobby(owner, snapshot)
	if err != nil || created || again != id {
		t.Fatalf("retry sync = %d, %v, %v; want %d, false, nil", again, created, err, id)
	}

	values, err := store.LobbyMetadata(id)
	if err != nil || string(values["map"]) != "derail" {
		t.Fatalf("metadata = %q, %v", values, err)
	}
	if _, _, err := store.SyncLobby(owner, Lobby{LobbyID: LobbySteamID(999), Owner: owner}); !errors.Is(err, ErrLobbyNotAuthoritative) {
		t.Fatalf("unissued id accepted: %v", err)
	}
}

func TestSearchLobbiesFiltersMetadataAndBlocks(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	owner, _ := store.CreateAccount("alice", hash, "Alice")
	viewer, _ := store.CreateAccount("bob", hash, "Bob")
	blocked, _ := store.CreateAccount("carol", hash, "Carol")

	match, _, err := store.SyncLobby(owner, Lobby{
		Appid: 480, Type: LobbyTypePublic, MemberLimit: 4, Joinable: true,
		Members: []uint64{owner}, AssignRequestID: 1,
		Values: map[string]string{"map": "derail", "round": "12"},
	})
	if err != nil {
		t.Fatal(err)
	}
	_, _, err = store.SyncLobby(owner, Lobby{
		Appid: 480, Type: LobbyTypePublic, MemberLimit: 4, Joinable: true,
		Members: []uint64{owner}, AssignRequestID: 2,
		Values: map[string]string{"map": "sandstorm", "round": "12"},
	})
	if err != nil {
		t.Fatal(err)
	}
	_, _, err = store.SyncLobby(owner, Lobby{
		Appid: 620, Type: LobbyTypePublic, MemberLimit: 4, Joinable: true,
		Members: []uint64{owner}, AssignRequestID: 3,
		Values: map[string]string{"map": "derail", "round": "12"},
	})
	if err != nil {
		t.Fatal(err)
	}
	_, _, err = store.SyncLobby(owner, Lobby{
		Appid: 480, Type: LobbyTypePrivate, MemberLimit: 4, Joinable: true,
		Members: []uint64{owner}, AssignRequestID: 4,
		Values: map[string]string{"map": "derail", "round": "12"},
	})
	if err != nil {
		t.Fatal(err)
	}

	mapValue := "derail"
	roundValue := int64(10)
	query := LobbySearch{
		Requester: viewer,
		Appid:     480,
		Joinable:  true,
		Filters: []LobbyFilter{
			{Key: "map", String: &mapValue, Compare: CompareEqual},
			{Key: "round", Numeric: &roundValue, Compare: CompareGreater},
		},
	}
	ids, err := store.SearchLobbies(query)
	if err != nil || len(ids) != 1 || ids[0] != match {
		t.Fatalf("search = %v, %v; want [%d]", ids, err, match)
	}
	if err := store.JoinLobby(match, viewer, 480); err != nil {
		t.Fatal(err)
	}
	if err := store.LeaveLobby(match, viewer); err != nil {
		t.Fatal(err)
	}
	values, err := store.LobbyMetadata(match)
	if err != nil || string(values["map"]) != "derail" {
		t.Fatalf("metadata after leave = %q, %v", values, err)
	}

	if err := store.BlockUser(viewer, owner); err != nil {
		t.Fatal(err)
	}
	ids, err = store.SearchLobbies(query)
	if err != nil || len(ids) != 0 {
		t.Fatalf("blocked search = %v, %v; want empty", ids, err)
	}
	if err := store.JoinLobby(match, blocked, 480); err != nil {
		t.Fatal(err)
	}
	if err := store.BlockUser(viewer, blocked); err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(match, viewer, 480); !errors.Is(err, ErrPairBlocked) {
		t.Fatalf("blocked join = %v, want ErrPairBlocked", err)
	}
}

func issueTicketForTest(t *testing.T, store *Store, steamID uint64, appid, number uint32, expiresAt time.Time) []byte {
	t.Helper()
	nonce := make([]byte, ticketNonceSize)
	for i := range nonce {
		nonce[i] = byte(i + 1)
	}
	if err := store.IssueTicket(steamID, appid, number, nonce, expiresAt); err != nil {
		t.Fatal(err)
	}
	return TicketHash(steamID, appid, nonce)
}

func TestValidateTicketConsumesSingleUse(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	alice, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	bob, err := store.CreateAccount("bob", "h", "Bob")
	if err != nil {
		t.Fatal(err)
	}
	ticket := issueTicketForTest(t, store, alice, 480, 1, time.Now().Add(10*time.Minute))

	if valid, err := store.VerifyTicket(ticket, alice, 480, 1); err != nil || !valid {
		t.Fatalf("fresh ticket verify = %v, %v; want true", valid, err)
	}
	for _, tc := range []struct {
		name       string
		ticket     []byte
		steamID    uint64
		appid      uint32
		number     uint32
	}{
		{"wrong user", ticket, bob, 480, 1},
		{"wrong app", ticket, alice, 900, 1},
		{"wrong number", ticket, alice, 480, 2},
		{"zero app", ticket, alice, 0, 1},
		{"empty ticket", nil, alice, 480, 1},
		{"short ticket", ticket[:31], alice, 480, 1},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if valid, err := store.VerifyTicket(tc.ticket, tc.steamID, tc.appid, tc.number); err != nil || valid {
				t.Fatalf("verify = %v, %v; want false", valid, err)
			}
		})
	}
	tampered := append([]byte(nil), ticket...)
	tampered[10] ^= 0xff
	if valid, err := store.VerifyTicket(tampered, alice, 480, 1); err != nil || valid {
		t.Fatalf("tampered verify = %v, %v; want false", valid, err)
	}

	if valid, err := store.ValidateTicket(ticket, alice, 480, 1); err != nil || !valid {
		t.Fatalf("first validate = %v, %v; want true", valid, err)
	}
	if valid, err := store.ValidateTicket(ticket, alice, 480, 1); err != nil || valid {
		t.Fatalf("replay validate = %v, %v; want false", valid, err)
	}
	if valid, err := store.VerifyTicket(ticket, alice, 480, 1); err != nil || valid {
		t.Fatalf("consumed verify = %v, %v; want false", valid, err)
	}
	if cancelled, err := store.CancelTicket(ticket, alice, 480, 1); err != nil || cancelled {
		t.Fatalf("cancel consumed ticket = %v, %v; want false", cancelled, err)
	}
}

func TestValidateTicketRejectsExpiredAndCancelled(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	alice, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}

	expired := issueTicketForTest(t, store, alice, 480, 1, time.Now().Add(-time.Minute))
	if valid, err := store.ValidateTicket(expired, alice, 480, 1); err != nil || valid {
		t.Fatalf("expired validate = %v, %v; want false", valid, err)
	}
	if valid, err := store.VerifyTicket(expired, alice, 480, 1); err != nil || valid {
		t.Fatalf("expired verify = %v, %v; want false", valid, err)
	}

	cancelledTicket := issueTicketForTest(t, store, alice, 480, 2, time.Now().Add(10*time.Minute))
	if cancelled, err := store.CancelTicket(cancelledTicket, alice, 480, 2); err != nil || !cancelled {
		t.Fatalf("cancel = %v, %v; want true", cancelled, err)
	}
	if valid, err := store.ValidateTicket(cancelledTicket, alice, 480, 2); err != nil || valid {
		t.Fatalf("cancelled validate = %v, %v; want false", valid, err)
	}

	// Cancelling with the wrong identity must not revoke the real owner's ticket.
	other := issueTicketForTest(t, store, alice, 480, 3, time.Now().Add(10*time.Minute))
	if cancelled, err := store.CancelTicket(other, alice+1, 480, 3); err != nil || cancelled {
		t.Fatalf("foreign cancel = %v, %v; want false", cancelled, err)
	}
	if valid, err := store.ValidateTicket(other, alice, 480, 3); err != nil || !valid {
		t.Fatalf("ticket after foreign cancel = %v, %v; want true", valid, err)
	}
}

func TestTicketStorageDoesNotKeepRawNonce(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	alice, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	nonce := make([]byte, ticketNonceSize)
	for i := range nonce {
		nonce[i] = 0xAB
	}
	if err := store.IssueTicket(alice, 480, 1, nonce, time.Now().Add(10*time.Minute)); err != nil {
		t.Fatal(err)
	}
	var data []byte
	if err := store.db.QueryRow(`SELECT data FROM auth_tickets WHERE steam_id = ?`, alice).Scan(&data); err != nil {
		t.Fatal(err)
	}
	if len(data) != 4+1+32 || data[4] != ticketDataVersion {
		t.Fatalf("stored ticket record = %d bytes, want versioned hash record", len(data))
	}
	if string(data[5:]) == string(nonce) {
		t.Fatal("stored ticket record contains the raw nonce")
	}
}

func TestSetStatsRejectsOversizedAndEmptyValues(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	id, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.SetStats(id, 480, []Stat{{Name: "kills", Value: []byte{1, 0, 0, 0}}}); err != nil {
		t.Fatal(err)
	}
	for _, tc := range []struct {
		name  string
		stats []Stat
	}{
		{"empty value", []Stat{{Name: "deaths", Value: nil}}},
		{"long name", []Stat{{Name: strings.Repeat("x", 129), Value: []byte{1}}}},
		{"long value", []Stat{{Name: "deaths", Value: make([]byte, 1025)}}},
		{"oversized batch", func() []Stat {
			batch := make([]Stat, 2049)
			for i := range batch {
				batch[i] = Stat{Name: "s", Value: []byte{1}}
			}
			return batch
		}()},
		{"valid then invalid poisons nothing", []Stat{
			{Name: "deaths", Value: []byte{2, 0, 0, 0}},
			{Name: "kills", Value: nil},
		}},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if err := store.SetStats(id, 480, tc.stats); err == nil {
				t.Fatal("SetStats accepted invalid batch")
			}
		})
	}
	got, err := store.StatsOf(id)
	if err != nil {
		t.Fatal(err)
	}
	if len(got.Stats) != 1 || got.Stats[0].Name != "kills" || len(got.Stats[0].Value) != 4 || got.Stats[0].Value[0] != 1 {
		t.Fatalf("invalid batches changed stored stats: %+v", got.Stats)
	}
}

func TestIssueTicketRejectsInvalidArguments(t *testing.T) {
	store, err := Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	alice, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	nonce := make([]byte, ticketNonceSize)
	for _, tc := range []struct {
		name   string
		steam  uint64
		appid  uint32
		number uint32
		nonce  []byte
	}{
		{"zero steam", 0, 480, 1, nonce},
		{"zero app", alice, 0, 1, nonce},
		{"zero number", alice, 480, 0, nonce},
		{"short nonce", alice, 480, 1, nonce[:16]},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if err := store.IssueTicket(tc.steam, tc.appid, tc.number, tc.nonce, time.Now().Add(time.Minute)); err == nil {
				t.Fatal("IssueTicket accepted invalid arguments")
			}
		})
	}
}
