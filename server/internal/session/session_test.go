package session

import (
	"bytes"
	"context"
	"database/sql"
	"encoding/binary"
	"io"
	"net"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"github.com/sapie/sapie/server/internal/auth"
	"github.com/sapie/sapie/server/internal/protocol"
	"github.com/sapie/sapie/server/internal/state"
)

func TestLoginHandshake(t *testing.T) {
	store, err := state.Open(":memory:")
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

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	// A non-login first frame closes the connection.
	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Ping{Ping: true}}); err != nil {
		t.Fatal(err)
	}
	c.SetReadDeadline(time.Now().Add(2 * time.Second))
	if _, err := protocol.ReadFrame(c); err == io.EOF {
		// expected
	} else if err != nil {
		t.Fatalf("got %v, want EOF", err)
	} else {
		t.Fatal("server accepted a non-login first frame")
	}
	c.Close()

	// Bad credentials, then a successful login.
	c, err = net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	login := &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{Username: "alice", Password: "wrong"}}}
	if err := protocol.WriteFrame(c, login); err != nil {
		t.Fatal(err)
	}
	response := readLoginResponse(t, c)
	if response.Status != protocol.LoginResponse_BAD_CREDENTIALS {
		t.Fatalf("status = %v, want BAD_CREDENTIALS", response.Status)
	}

	c.Close()

	c, err = net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{Username: "alice", Password: "pw"}}}); err != nil {
		t.Fatal(err)
	}
	response = readLoginResponse(t, c)
	if response.Status != protocol.LoginResponse_OK || response.SteamId != id || len(response.SessionToken) == 0 {
		t.Fatalf("bad login response: %v", response)
	}
	if string(response.PersonaName) != "Alice" {
		t.Fatalf("persona = %q", response.PersonaName)
	}
	if peer, ok := srv.PeerFor(id); !ok || peer == nil {
		t.Fatal("authenticated session not registered")
	}
}

func TestGameLoginWithSessionToken(t *testing.T) {
	const validToken = "m16-valid-session-token"
	cases := []struct {
		name       string
		token      string
		expires    time.Duration
		wantOK     bool
		withStored bool
	}{
		{name: "valid token", token: validToken, expires: time.Hour, wantOK: true, withStored: true},
		{name: "wrong token", token: "m16-wrong-token", withStored: true},
		{name: "expired token", token: validToken, expires: -time.Hour, withStored: true},
		{name: "no token or password"},
	}
	for _, tc := range cases {
		t.Run(tc.name, func(t *testing.T) {
			store, err := state.Open(":memory:")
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
			if tc.withStored {
				if err := store.CreateSession(id, auth.HashToken(validToken), time.Now().Add(tc.expires)); err != nil {
					t.Fatal(err)
				}
			}

			ln, err := net.Listen("tcp", "127.0.0.1:0")
			if err != nil {
				t.Fatal(err)
			}
			ctx, cancel := context.WithCancel(context.Background())
			defer cancel()
			srv := New(store, auth.NewLimiter(nil))
			go srv.Serve(ctx, ln)

			c, err := net.Dial("tcp", ln.Addr().String())
			if err != nil {
				t.Fatal(err)
			}
			defer c.Close()
			login := &protocol.LoginRequest{Username: "alice"}
			if tc.name == "valid token" {
				// The token must bind identity even when the username is wrong.
				login.Username = "not-alice"
				login.Password = "wrong"
			}
			if tc.token != "" {
				login.SessionToken = tc.token
			}
			if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: login}}); err != nil {
				t.Fatal(err)
			}
			response := readLoginResponse(t, c)
			if tc.wantOK {
				if response.Status != protocol.LoginResponse_OK || response.SteamId != id ||
					string(response.PersonaName) != "Alice" || len(response.SessionToken) == 0 {
					t.Fatalf("bad token login response: %v", response)
				}
				if peer, ok := srv.PeerFor(id); !ok || peer == nil {
					t.Fatal("token-authenticated session not registered")
				}
			} else if response.Status != protocol.LoginResponse_BAD_CREDENTIALS {
				t.Fatalf("status = %v, want BAD_CREDENTIALS", response.Status)
			}
		})
	}
}

func TestTicketRequest(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	aliceID, err := store.CreateAccount("alice", hash, "Alice")
	if err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	login := &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{Username: "alice", Password: "pw"}}}
	if err := protocol.WriteFrame(c, login); err != nil {
		t.Fatal(err)
	}
	readLoginResponse(t, c)

	var previous []byte
	for want := uint32(1); want <= 2; want++ {
		req := &protocol.Frame{Payload: &protocol.Frame_TicketRequest{TicketRequest: &protocol.TicketRequest{Appid: 480}}}
		if err := protocol.WriteFrame(c, req); err != nil {
			t.Fatal(err)
		}
		c.SetReadDeadline(time.Now().Add(5 * time.Second))
		frame, err := protocol.ReadFrame(c)
		if err != nil {
			t.Fatal(err)
		}
		result, ok := frame.Payload.(*protocol.Frame_TicketResponse)
		if !ok {
			t.Fatalf("got %T, want TicketResponse", frame.Payload)
		}
		ticket := result.TicketResponse.GetTicket()
		if len(ticket) != 32 {
			t.Fatalf("ticket length = %d, want 32", len(ticket))
		}
		if got := result.TicketResponse.GetNumber(); got != want {
			t.Fatalf("ticket number = %d, want %d", got, want)
		}
		if bytes.Equal(ticket, previous) {
			t.Fatal("repeated ticket bytes")
		}
		previous = ticket

		valid, err := store.VerifyTicket(ticket, aliceID, 480, want)
		if err != nil || !valid {
			t.Fatalf("issued ticket did not verify: valid=%v err=%v", valid, err)
		}
		if valid, err := store.VerifyTicket(ticket, aliceID, 900, want); err != nil || valid {
			t.Fatalf("ticket verified for wrong appid: valid=%v err=%v", valid, err)
		}
		tampered := append([]byte(nil), ticket...)
		tampered[0] ^= 0xff
		if valid, err := store.VerifyTicket(tampered, aliceID, 480, want); err != nil || valid {
			t.Fatalf("tampered ticket verified: valid=%v err=%v", valid, err)
		}
	}
}

func TestHTTPOnGamePortGetsExplanation(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	go New(store, auth.NewLimiter(nil)).Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	if _, err := c.Write([]byte("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n")); err != nil {
		t.Fatal(err)
	}
	c.SetReadDeadline(time.Now().Add(2 * time.Second))
	reply, err := io.ReadAll(c)
	if err != nil {
		t.Fatal(err)
	}
	text := string(reply)
	if !strings.Contains(text, "400 Bad Request") || !strings.Contains(text, "8081") {
		t.Fatalf("bad HTTP refusal: %q", text)
	}
}

func testStore(t *testing.T) (*state.Store, uint64, uint64) {
	t.Helper()
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { store.Close() })
	alice, err := store.CreateAccount("alice", "h1", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	bob, err := store.CreateAccount("bob", "h2", "Bob")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.AddFriend(alice, bob); err != nil {
		t.Fatal(err)
	}
	return store, alice, bob
}

func TestLoginSnapshotsPersonaState(t *testing.T) {
	store, alice, bob := testStore(t)
	carol, err := store.CreateAccount("carol", "h3", "Carol")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.AddFriend(alice, carol); err != nil {
		t.Fatal(err)
	}
	if err := store.UpsertPresence(state.Presence{SteamID: bob, RichPresence: map[string][]byte{"map": []byte("de_dust2")}}); err != nil {
		t.Fatal(err)
	}
	if err := store.SetConnectStr(bob, "connect=127.0.0.1:27015"); err != nil {
		t.Fatal(err)
	}
	srv := New(store, nil)
	srv.peers[bob] = &Session{steamID: bob, personaName: "Bob"}

	snapshots := srv.friendSnapshots(alice)
	if len(snapshots) != 2 {
		t.Fatalf("got %d snapshots: %+v", len(snapshots), snapshots)
	}
	byID := map[uint64]*protocol.FriendSnapshot{}
	for _, snapshot := range snapshots {
		byID[snapshot.GetSteamId()] = snapshot
	}
	bobSnapshot, carolSnapshot := byID[bob], byID[carol]
	if bobSnapshot == nil || carolSnapshot == nil {
		t.Fatalf("missing snapshots: %+v", byID)
	}
	if got := string(bobSnapshot.RichPresence[state.PersonaStateKey]); got != "1" {
		t.Fatalf("online persona state = %q, want 1", got)
	}
	if got := string(carolSnapshot.RichPresence[state.PersonaStateKey]); got != "0" {
		t.Fatalf("offline persona state = %q, want 0", got)
	}
	if got := string(bobSnapshot.RichPresence["map"]); got != "de_dust2" {
		t.Fatalf("rich presence lost: %q", got)
	}
	if _, ok := bobSnapshot.RichPresence[state.ConnectStrKey]; ok {
		t.Fatal("connect_str leaked into login snapshot")
	}
}

func TestDisconnectSkipsStaleOfflinePush(t *testing.T) {
	store, alice, bob := testStore(t)
	srv := New(store, nil)
	observerConn, readerConn := net.Pipe()
	defer observerConn.Close()
	defer readerConn.Close()
	observer := &Session{steamID: bob, conn: observerConn}
	srv.peers[bob] = observer
	frames := make(chan *protocol.Frame, 4)
	go func() {
		for {
			frame, err := protocol.ReadFrame(readerConn)
			if err != nil {
				return
			}
			frames <- frame
		}
	}()

	old := &Session{steamID: alice, personaName: "Alice"}
	replacement := &Session{steamID: alice, personaName: "Alice"}
	srv.peers[alice] = replacement
	srv.disconnect(old)
	select {
	case frame := <-frames:
		t.Fatalf("stale offline push after replacement: %+v", frame.Payload)
	default:
	}

	srv.peers[alice] = old
	srv.disconnect(old)
	select {
	case frame := <-frames:
		friend := steamMessage(frame)
		if friend == nil || friend.GetFriend() == nil || friend.GetSourceId() != alice ||
			string(friend.GetFriend().GetRichPresence()[state.PersonaStateKey]) != "0" {
			t.Fatalf("bad offline push: %+v", frame.Payload)
		}
	case <-time.After(time.Second):
		t.Fatal("real disconnect did not push offline presence")
	}
}

func steamMessage(frame *protocol.Frame) *protocol.Common_Message {
	steam, ok := frame.Payload.(*protocol.Frame_Steam)
	if !ok {
		return nil
	}
	return steam.Steam
}

func TestStatsGetPrivacyAndAppid(t *testing.T) {
	store, alice, bob := testStore(t)
	for _, a := range []state.Achievement{
		{Appid: 480, ID: "public_480"},
		{Appid: 480, ID: "secret_480", Hidden: true},
		{Appid: 900, ID: "public_900"},
	} {
		if _, err := store.UnlockAchievement(alice, a); err != nil {
			t.Fatal(err)
		}
	}

	serverConn, clientConn := net.Pipe()
	defer serverConn.Close()
	defer clientConn.Close()
	srv := New(store, nil)
	session := &Session{steamID: bob, conn: serverConn}
	request := func(appid uint32, target uint64) *protocol.StatsResponse {
		t.Helper()
		done := make(chan struct{})
		go func() {
			srv.handleStatsGet(session, &protocol.StatsGet{Appid: appid, SteamId: target})
			close(done)
		}()
		clientConn.SetReadDeadline(time.Now().Add(2 * time.Second))
		frame, err := protocol.ReadFrame(clientConn)
		if err != nil {
			t.Fatal(err)
		}
		<-done
		response, ok := frame.Payload.(*protocol.Frame_StatsResponse)
		if !ok {
			t.Fatalf("got %T, want StatsResponse", frame.Payload)
		}
		return response.StatsResponse
	}
	names := func(resp *protocol.StatsResponse) map[string]bool {
		got := map[string]bool{}
		for _, a := range resp.GetAchievements() {
			got[a.GetName()] = true
		}
		return got
	}
	want := func(resp *protocol.StatsResponse, expected ...string) {
		t.Helper()
		got := names(resp)
		if len(got) != len(expected) {
			t.Fatalf("achievements = %v, want %v", got, expected)
		}
		for _, name := range expected {
			if !got[name] {
				t.Fatalf("achievements = %v, want %v", got, expected)
			}
		}
	}

	want(request(0, alice), "public_480", "public_900")
	want(request(900, alice), "public_900")
	session.steamID = alice
	want(request(0, 0), "public_480", "secret_480", "public_900")
	want(request(480, 0), "public_480", "secret_480")
}

func storeWithStats(t *testing.T) (*state.Store, uint64) {
	t.Helper()
	path := filepath.Join(t.TempDir(), "sapie.db")
	store, err := state.Open(path)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { store.Close() })
	id, err := store.CreateAccount("alice", "h", "Alice")
	if err != nil {
		t.Fatal(err)
	}
	db, err := sql.Open("sqlite", "file:"+path+"?_pragma=busy_timeout(5000)")
	if err != nil {
		t.Fatal(err)
	}
	defer db.Close()
	for _, row := range []struct {
		appid uint32
		name  string
	}{{480, "kills"}, {480, "deaths"}, {900, "wins"}} {
		if _, err := db.Exec(`INSERT INTO stats (steam_id, appid, name, value) VALUES (?, ?, ?, ?)`,
			id, row.appid, row.name, []byte("1")); err != nil {
			t.Fatal(err)
		}
	}
	return store, id
}

func TestStatsSetPersistsAuthenticatedAccount(t *testing.T) {
	store, alice, _ := testStore(t)
	srv := New(store, nil)
	session := &Session{steamID: alice}
	srv.handleStatsSet(session, &protocol.StatsSet{
		Appid: 480,
		Stats: []*protocol.StatValue{
			{Name: "kills", Value: []byte("12")},
			{Name: "rounds", Value: []byte{0, 1, 2}},
		},
	})
	got, err := store.StatsOf(alice)
	if err != nil {
		t.Fatal(err)
	}
	if len(got.Stats) != 2 || got.Stats[0].Name != "kills" || string(got.Stats[0].Value) != "12" {
		t.Fatalf("stats not persisted for authenticated account: %+v", got.Stats)
	}
}

func TestStatsSetRejectsMissingAppIDAndNilEntries(t *testing.T) {
	store, alice, _ := testStore(t)
	srv := New(store, nil)
	srv.handleStatsSet(&Session{steamID: alice}, &protocol.StatsSet{
		Appid: 0, Stats: []*protocol.StatValue{{Name: "kills", Value: []byte("1")}},
	})
	srv.handleStatsSet(&Session{steamID: alice}, &protocol.StatsSet{
		Appid: 480, Stats: []*protocol.StatValue{nil},
	})
	got, err := store.StatsOf(alice)
	if err != nil {
		t.Fatal(err)
	}
	if len(got.Stats) != 0 {
		t.Fatalf("invalid StatsSet persisted values: %+v", got.Stats)
	}
}

func TestStatsGetNamesFilter(t *testing.T) {
	store, alice := storeWithStats(t)
	srv := New(store, nil)
	serverConn, clientConn := net.Pipe()
	defer serverConn.Close()
	defer clientConn.Close()
	session := &Session{steamID: alice, conn: serverConn}
	request := func(appid uint32, names ...string) string {
		t.Helper()
		done := make(chan struct{})
		go func() {
			srv.handleStatsGet(session, &protocol.StatsGet{Appid: appid, Names: names})
			close(done)
		}()
		clientConn.SetReadDeadline(time.Now().Add(2 * time.Second))
		frame, err := protocol.ReadFrame(clientConn)
		if err != nil {
			t.Fatal(err)
		}
		<-done
		response, ok := frame.Payload.(*protocol.Frame_StatsResponse)
		if !ok {
			t.Fatalf("got %T, want StatsResponse", frame.Payload)
		}
		var got []string
		for _, stat := range response.StatsResponse.GetStats() {
			got = append(got, stat.GetName())
		}
		return strings.Join(got, ",")
	}
	if got, want := request(0), "deaths,kills,wins"; got != want {
		t.Fatalf("all stats = %q, want %q", got, want)
	}
	if got, want := request(0, "kills"), "kills"; got != want {
		t.Fatalf("named stats = %q, want %q", got, want)
	}
	if got, want := request(480, "kills", "wins"), "kills"; got != want {
		t.Fatalf("named stats with appid = %q, want %q", got, want)
	}
	if got := request(0, "missing"); got != "" {
		t.Fatalf("unknown name = %q, want empty", got)
	}
}

func TestHiddenUnlockNotPushedToFriends(t *testing.T) {
	store, alice, bob := testStore(t)
	srv := New(store, nil)
	observerConn, readerConn := net.Pipe()
	defer observerConn.Close()
	defer readerConn.Close()
	srv.peers[bob] = &Session{steamID: bob, conn: observerConn}
	frames := make(chan *protocol.Frame, 4)
	go func() {
		for {
			frame, err := protocol.ReadFrame(readerConn)
			if err != nil {
				return
			}
			frames <- frame
		}
	}()

	unlocker := &Session{steamID: alice}
	srv.handleAchievementUnlock(unlocker, &protocol.AchievementUnlock{
		Appid: 480,
		Def:   &protocol.AchievementDef{Id: "secret_relic", DisplayName: "Secret", Hidden: true},
	})
	select {
	case frame := <-frames:
		t.Fatalf("hidden unlock pushed to friend: %+v", frame.Payload)
	case <-time.After(150 * time.Millisecond):
	}

	stats, err := store.StatsOf(alice)
	if err != nil {
		t.Fatal(err)
	}
	if len(stats.Achievements) != 1 || stats.Achievements[0].ID != "secret_relic" || !stats.Achievements[0].Hidden {
		t.Fatalf("hidden unlock not stored canonically: %+v", stats.Achievements)
	}

	ownerServer, ownerClient := net.Pipe()
	defer ownerServer.Close()
	defer ownerClient.Close()
	ownerSession := &Session{steamID: alice, conn: ownerServer}
	go srv.handleStatsGet(ownerSession, &protocol.StatsGet{})
	ownerClient.SetReadDeadline(time.Now().Add(2 * time.Second))
	frame, err := protocol.ReadFrame(ownerClient)
	if err != nil {
		t.Fatal(err)
	}
	ownerView, ok := frame.Payload.(*protocol.Frame_StatsResponse)
	if !ok || len(ownerView.StatsResponse.GetAchievements()) != 1 ||
		ownerView.StatsResponse.GetAchievements()[0].GetName() != "secret_relic" {
		t.Fatalf("owner cannot see hidden unlock: %+v", frame.Payload)
	}

	srv.handleAchievementUnlock(unlocker, &protocol.AchievementUnlock{
		Appid: 480,
		Def:   &protocol.AchievementDef{Id: "public_win", DisplayName: "Public"},
	})
	select {
	case frame := <-frames:
		msg := steamMessage(frame)
		if msg == nil || msg.GetAchievementUnlock() == nil || msg.GetAchievementUnlock().GetDef().GetId() != "public_win" {
			t.Fatalf("bad public unlock push: %+v", frame.Payload)
		}
	case <-time.After(2 * time.Second):
		t.Fatal("public unlock not pushed to friend")
	}
}

func frameCollector(conn net.Conn) <-chan *protocol.Frame {
	frames := make(chan *protocol.Frame, 16)
	go func() {
		for {
			frame, err := protocol.ReadFrame(conn)
			if err != nil {
				return
			}
			frames <- frame
		}
	}()
	return frames
}

func waitSteam(t *testing.T, frames <-chan *protocol.Frame, match func(*protocol.Common_Message) bool) *protocol.Common_Message {
	t.Helper()
	timeout := time.NewTimer(2 * time.Second)
	defer timeout.Stop()
	for {
		select {
		case frame, ok := <-frames:
			if !ok {
				t.Fatal("frame channel closed")
			}
			if msg := steamMessage(frame); msg != nil && match(msg) {
				return msg
			}
		case <-timeout.C:
			t.Fatal("timed out waiting for steam frame")
		}
	}
}

func lobbyMessage(id uint64, typ protocol.Lobby_Messages_Types, dest uint64) *protocol.Common_Message {
	return &protocol.Common_Message{
		DestId: dest,
		Messages: &protocol.Common_Message_LobbyMessages{LobbyMessages: &protocol.Lobby_Messages{
			Id: id, Type: typ,
		}},
	}
}

func TestSocketLobbyJoinAndLeave(t *testing.T) {
	store, alice, bob := testStore(t)
	carol, err := store.CreateAccount("carol", "h3", "Carol")
	if err != nil {
		t.Fatal(err)
	}
	lobbyID, err := store.CreateLobby(alice, 480, state.LobbyTypePublic, 3)
	if err != nil {
		t.Fatal(err)
	}
	srv := New(store, nil)

	aliceServer, aliceClient := net.Pipe()
	defer aliceServer.Close()
	defer aliceClient.Close()
	aliceSession := &Session{steamID: alice, personaName: "Alice", appid: 480, conn: aliceServer}
	srv.peers[alice] = aliceSession
	aliceFrames := frameCollector(aliceClient)

	bobServer, bobClient := net.Pipe()
	defer bobServer.Close()
	defer bobClient.Close()
	bobSession := &Session{steamID: bob, personaName: "Bob", appid: 480, conn: bobServer}
	srv.peers[bob] = bobSession
	bobFrames := frameCollector(bobClient)

	srv.handleSteam(bobSession, lobbyMessage(lobbyID, protocol.Lobby_Messages_JOIN, alice))
	join := waitSteam(t, aliceFrames, func(msg *protocol.Common_Message) bool {
		return msg.GetLobbyMessages().GetType() == protocol.Lobby_Messages_JOIN
	})
	if join.GetSourceId() != bob || join.GetDestId() != alice {
		t.Fatalf("join frame = %+v", join)
	}
	lobby, err := store.Lobby(lobbyID)
	if err != nil || len(lobby.Members) != 2 || lobby.Members[1] != bob {
		t.Fatalf("lobby after socket join = %+v, %v", lobby, err)
	}

	// The owner's full snapshot must now reach the joiner through the router.
	srv.handleSteam(aliceSession, &protocol.Common_Message{
		Messages: &protocol.Common_Message_Lobby{Lobby: &protocol.Lobby{
			RoomId: lobbyID, Owner: alice, Appid: 480, MemberLimit: 3,
			Type: state.LobbyTypePublic, Joinable: true,
			Members: []*protocol.Lobby_Member{{Id: alice}, {Id: bob}},
		}},
	})
	snapshot := waitSteam(t, bobFrames, func(msg *protocol.Common_Message) bool { return msg.GetLobby() != nil })
	if snapshot.GetLobby().GetRoomId() != lobbyID || len(snapshot.GetLobby().GetMembers()) != 2 {
		t.Fatalf("routed lobby snapshot = %+v", snapshot.GetLobby())
	}

	srv.handleSteam(&Session{steamID: carol, appid: 900}, lobbyMessage(lobbyID, protocol.Lobby_Messages_JOIN, alice))
	lobby, err = store.Lobby(lobbyID)
	if err != nil || len(lobby.Members) != 2 {
		t.Fatalf("wrong-appid join changed roster: %+v, %v", lobby, err)
	}

	srv.handleSteam(bobSession, lobbyMessage(lobbyID, protocol.Lobby_Messages_LEAVE, alice))
	left := waitSteam(t, aliceFrames, func(msg *protocol.Common_Message) bool {
		return msg.GetLobbyMessages().GetType() == protocol.Lobby_Messages_LEAVE
	})
	if left.GetSourceId() != bob {
		t.Fatalf("leave frame = %+v", left)
	}
	lobby, err = store.Lobby(lobbyID)
	if err != nil || len(lobby.Members) != 1 || lobby.Members[0] != alice {
		t.Fatalf("lobby after socket leave = %+v, %v", lobby, err)
	}
}

func TestDisconnectUpdatesLobbyOwner(t *testing.T) {
	store, alice, bob := testStore(t)
	lobbyID, err := store.CreateLobby(alice, 480, state.LobbyTypePublic, 2)
	if err != nil {
		t.Fatal(err)
	}
	srv := New(store, nil)

	aliceServer, aliceClient := net.Pipe()
	defer aliceServer.Close()
	defer aliceClient.Close()
	aliceSession := &Session{steamID: alice, personaName: "Alice", appid: 480, conn: aliceServer}
	srv.peers[alice] = aliceSession
	_ = frameCollector(aliceClient)

	bobServer, bobClient := net.Pipe()
	defer bobServer.Close()
	defer bobClient.Close()
	bobSession := &Session{steamID: bob, personaName: "Bob", appid: 480, conn: bobServer}
	srv.peers[bob] = bobSession
	bobFrames := frameCollector(bobClient)

	srv.handleSteam(bobSession, lobbyMessage(lobbyID, protocol.Lobby_Messages_JOIN, alice))
	srv.disconnect(aliceSession)
	changed := waitSteam(t, bobFrames, func(msg *protocol.Common_Message) bool {
		lm := msg.GetLobbyMessages()
		return lm != nil && lm.GetType() == protocol.Lobby_Messages_CHANGE_OWNER && lm.GetIdata() == bob
	})
	if changed.GetSourceId() != alice {
		t.Fatalf("owner change frame = %+v", changed)
	}
	lobby, err := store.Lobby(lobbyID)
	if err != nil || lobby.Owner != bob || len(lobby.Members) != 1 {
		t.Fatalf("lobby after owner disconnect = %+v, %v", lobby, err)
	}
}

func TestStampSourceHint(t *testing.T) {
	ipv4 := net.ParseIP("203.0.113.7")
	realIP := binary.BigEndian.Uint32(ipv4.To4())
	for _, tc := range []struct {
		name         string
		remote       net.Addr
		suppliedIP   uint32
		suppliedPort uint32
		wantIP       uint32
		wantPort     uint32
	}{
		{"client UDP port preserved", &net.TCPAddr{IP: ipv4, Port: 27015}, 111, 47584, realIP, 47584},
		{"zero port falls back to TCP", &net.TCPAddr{IP: ipv4, Port: 27015}, 111, 0, realIP, 27015},
		{"out-of-range port falls back to TCP", &net.TCPAddr{IP: ipv4, Port: 27015}, 111, 70000, realIP, 27015},
		{"max port preserved", &net.TCPAddr{IP: ipv4, Port: 27015}, 111, 65535, realIP, 65535},
		{"ipv6 gets no hint", &net.TCPAddr{IP: net.ParseIP("2001:db8::1"), Port: 27015}, 111, 47584, 0, 0},
		{"non-tcp gets no hint", &net.UDPAddr{IP: ipv4, Port: 27015}, 111, 47584, 0, 0},
		{"nil gets no hint", nil, 111, 47584, 0, 0},
	} {
		t.Run(tc.name, func(t *testing.T) {
			msg := &protocol.Common_Message{SourceIp: tc.suppliedIP, SourcePort: tc.suppliedPort}
			stampSourceHint(tc.remote, msg)
			if msg.SourceIp != tc.wantIP || msg.SourcePort != tc.wantPort {
				t.Fatalf("hint = ip %d port %d, want ip %d port %d (client supplied ip %d port %d)",
					msg.SourceIp, msg.SourcePort, tc.wantIP, tc.wantPort, tc.suppliedIP, tc.suppliedPort)
			}
		})
	}
}

type addrConn struct {
	net.Conn
	addr net.Addr
}

func (c addrConn) RemoteAddr() net.Addr { return c.addr }

func TestHandleSteamStampsNetworkingSocketsSource(t *testing.T) {
	store, alice, bob := testStore(t)
	srv := New(store, nil)

	aliceServer, _ := net.Pipe()
	defer aliceServer.Close()
	remote := &net.TCPAddr{IP: net.ParseIP("203.0.113.7"), Port: 27015}
	aliceSession := &Session{steamID: alice, conn: addrConn{Conn: aliceServer, addr: remote}}

	bobServer, bobClient := net.Pipe()
	defer bobServer.Close()
	defer bobClient.Close()
	srv.peers[bob] = &Session{steamID: bob, conn: bobServer}
	bobFrames := frameCollector(bobClient)

	const declaredPort = 47584
	srv.handleSteam(aliceSession, &protocol.Common_Message{
		DestId: bob,
		Messages: &protocol.Common_Message_NetworkingSockets{
			NetworkingSockets: &protocol.Networking_Sockets{Type: protocol.Networking_Sockets_CONNECTION_REQUEST},
		},
		SourceIp: 111, SourcePort: declaredPort,
	})

	msg := waitSteam(t, bobFrames, func(m *protocol.Common_Message) bool { return m.GetNetworkingSockets() != nil })
	wantIP := binary.BigEndian.Uint32(remote.IP.To4())
	if msg.SourceIp != wantIP || msg.SourcePort != declaredPort {
		t.Fatalf("relayed hint = ip %d port %d, want ip %d port %d",
			msg.SourceIp, msg.SourcePort, wantIP, declaredPort)
	}
	if msg.GetSourceId() != alice {
		t.Fatalf("relayed source_id = %d, want %d", msg.GetSourceId(), alice)
	}
}

func waitEndpointSignal(t *testing.T, frames <-chan *protocol.Frame) *protocol.EndpointSignal {
	t.Helper()
	timeout := time.NewTimer(2 * time.Second)
	defer timeout.Stop()
	for {
		select {
		case frame, ok := <-frames:
			if !ok {
				t.Fatal("frame channel closed")
			}
			if signal := frame.GetEndpointSignal(); signal != nil {
				return signal
			}
		case <-timeout.C:
			t.Fatal("timed out waiting for endpoint signal")
		}
	}
}

func TestSetEndpointsRejectsForgedAddress(t *testing.T) {
	s := &Session{}
	remote := &net.TCPAddr{IP: net.ParseIP("203.0.113.9"), Port: 27015}
	v6 := net.ParseIP("2001:db8::5").To16()
	s.setEndpoints(&protocol.EndpointReport{
		Ipv4: []byte{9, 9, 9, 9}, Ipv4Port: 47584,
		Ipv6: v6, Ipv6Port: 47585,
	}, remote)

	got := s.reportedEndpoints()
	if !bytes.Equal(got.GetIpv4(), net.ParseIP("203.0.113.9").To4()) || got.GetIpv4Port() != 47584 {
		t.Fatalf("ipv4 endpoint = %v:%d, want authenticated IP with declared port", got.GetIpv4(), got.GetIpv4Port())
	}
	if !bytes.Equal(got.GetIpv6(), v6) || got.GetIpv6Port() != 47585 {
		t.Fatalf("ipv6 endpoint = %v:%d", got.GetIpv6(), got.GetIpv6Port())
	}

	s.setEndpoints(&protocol.EndpointReport{
		Ipv4: []byte{1, 2}, Ipv4Port: 47584,
		Ipv6: v6, Ipv6Port: 70000,
	}, remote)
	got = s.reportedEndpoints()
	if len(got.GetIpv4()) != 0 || len(got.GetIpv6()) != 0 {
		t.Fatalf("malformed endpoints were stored: %+v", got)
	}
}

func TestLobbyJoinExchangesEndpoints(t *testing.T) {
	store, alice, bob := testStore(t)
	srv := New(store, nil)
	lobbyID, err := store.CreateLobby(alice, 480, state.LobbyTypePublic, 2)
	if err != nil {
		t.Fatal(err)
	}
	if err := store.JoinLobby(lobbyID, alice, 480); err != nil {
		t.Fatal(err)
	}

	aliceServer, aliceClient := net.Pipe()
	defer aliceServer.Close()
	defer aliceClient.Close()
	aliceRemote := &net.TCPAddr{IP: net.ParseIP("203.0.113.1"), Port: 27015}
	aliceSession := &Session{steamID: alice, appid: 480, conn: addrConn{Conn: aliceServer, addr: aliceRemote}}
	aliceSession.setEndpoints(&protocol.EndpointReport{Ipv4: []byte{1, 1, 1, 1}, Ipv4Port: 40000}, aliceRemote)
	srv.peers[alice] = aliceSession
	aliceFrames := frameCollector(aliceClient)

	bobServer, bobClient := net.Pipe()
	defer bobServer.Close()
	defer bobClient.Close()
	bobRemote := &net.TCPAddr{IP: net.ParseIP("203.0.113.2"), Port: 27016}
	bobSession := &Session{steamID: bob, appid: 480, conn: addrConn{Conn: bobServer, addr: bobRemote}}
	bobSession.setEndpoints(&protocol.EndpointReport{
		Ipv4: []byte{2, 2, 2, 2}, Ipv4Port: 50000,
		Ipv6: net.ParseIP("2001:db8::2").To16(), Ipv6Port: 50001,
	}, bobRemote)
	srv.peers[bob] = bobSession
	bobFrames := frameCollector(bobClient)

	srv.handleSteam(bobSession, lobbyMessage(lobbyID, protocol.Lobby_Messages_JOIN, 0))

	toAlice := waitEndpointSignal(t, aliceFrames)
	if toAlice.GetSteamId() != bob || !bytes.Equal(toAlice.GetEndpoints().GetIpv4(), net.ParseIP("203.0.113.2").To4()) ||
		toAlice.GetEndpoints().GetIpv4Port() != 50000 {
		t.Fatalf("alice got %+v", toAlice)
	}
	toBob := waitEndpointSignal(t, bobFrames)
	if toBob.GetSteamId() != alice || !bytes.Equal(toBob.GetEndpoints().GetIpv4(), net.ParseIP("203.0.113.1").To4()) {
		t.Fatalf("bob got %+v", toBob)
	}
}

func TestContentServerRequestGetsNeutralAck(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("alice", hash, "Alice"); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	go New(store, auth.NewLimiter(nil)).Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{Username: "alice", Password: "pw"}}}); err != nil {
		t.Fatal(err)
	}
	readLoginResponse(t, c)

	req := &protocol.Frame{Payload: &protocol.Frame_ContentServerRequest{ContentServerRequest: &protocol.ContentServerRequest{Appid: 480}}}
	if err := protocol.WriteFrame(c, req); err != nil {
		t.Fatal(err)
	}
	c.SetReadDeadline(time.Now().Add(5 * time.Second))
	frame, err := protocol.ReadFrame(c)
	if err != nil {
		t.Fatal(err)
	}
	result, ok := frame.Payload.(*protocol.Frame_ContentServerResponse)
	if !ok {
		t.Fatalf("got %T, want ContentServerResponse", frame.Payload)
	}
	if !result.ContentServerResponse.GetOk() {
		t.Fatal("content server response ok = false, want true")
	}
}

func TestAccountLockoutAfterRepeatedBadPasswords(t *testing.T) {
	store, err := state.Open(":memory:")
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

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	login := func(password string) *protocol.LoginResponse {
		t.Helper()
		c, err := net.Dial("tcp", ln.Addr().String())
		if err != nil {
			t.Fatal(err)
		}
		defer c.Close()
		req := &protocol.LoginRequest{Username: "alice", Password: password}
		if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
			t.Fatal(err)
		}
		return readLoginResponse(t, c)
	}

	for i := 0; i < auth.MaxFailures; i++ {
		if got := login("wrong").GetStatus(); got != protocol.LoginResponse_BAD_CREDENTIALS {
			t.Fatalf("failure %d status = %v, want BAD_CREDENTIALS", i+1, got)
		}
	}
	// Clear the IP counter so the next refusal can only come from the account lockout.
	srv.limiter.Reset("127.0.0.1")
	allowed, err := srv.accountAllowed(id)
	if err != nil || allowed {
		t.Fatalf("accountAllowed = %v, %v; want false, nil", allowed, err)
	}
	if got := login("pw").GetStatus(); got != protocol.LoginResponse_RATE_LIMITED {
		t.Fatalf("locked correct-password login status = %v, want RATE_LIMITED", got)
	}
}

func TestTokenLoginWorksBelowAccountLockout(t *testing.T) {
	store, err := state.Open(":memory:")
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
	if err := store.CreateSession(id, auth.HashToken("m16-handoff-token"), time.Now().Add(time.Hour)); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	for i := 0; i < auth.MaxFailures-1; i++ {
		if err := srv.limiter.RecordBucket(auth.AccountBucket(id)); err != nil {
			t.Fatal(err)
		}
	}
	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	req := &protocol.LoginRequest{
		Username: "not-alice", Password: "wrong", SessionToken: "m16-handoff-token",
	}
	if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
		t.Fatal(err)
	}
	response := readLoginResponse(t, c)
	if response.GetStatus() != protocol.LoginResponse_OK || response.GetSteamId() != id ||
		len(response.GetSessionToken()) == 0 {
		t.Fatalf("token login below lockout: %+v", response)
	}
}

func TestWrongTokenRejectedByConstantTimeCompare(t *testing.T) {
	const valid = "m16-valid-token-of-same-length"
	wrong := valid[:len(valid)-1] + "X"
	if !auth.Equal(valid, valid) || auth.Equal(valid, wrong) {
		t.Fatal("constant-time token compare misbehaved")
	}

	store, err := state.Open(":memory:")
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
	if err := store.CreateSession(id, auth.HashToken(valid), time.Now().Add(time.Hour)); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	go New(store, auth.NewLimiter(nil)).Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	req := &protocol.LoginRequest{Username: "alice", SessionToken: wrong}
	if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
		t.Fatal(err)
	}
	if got := readLoginResponse(t, c).GetStatus(); got != protocol.LoginResponse_BAD_CREDENTIALS {
		t.Fatalf("wrong token status = %v, want BAD_CREDENTIALS", got)
	}
}

func TestOversizedFrameOnGamePortRejected(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("alice", hash, "Alice"); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	go New(store, auth.NewLimiter(nil)).Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	head := make([]byte, 4)
	binary.BigEndian.PutUint32(head, protocol.MaxFrameSize+1)
	if _, err := c.Write(append(head, []byte("overflow")...)); err != nil {
		t.Fatal(err)
	}
	c.SetReadDeadline(time.Now().Add(2 * time.Second))
	if _, err := protocol.ReadFrame(c); err == nil {
		t.Fatal("oversized frame was accepted")
	}

	// The rejected frame must not take down the listener.
	c2, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c2.Close()
	req := &protocol.LoginRequest{Username: "alice", Password: "pw"}
	if err := protocol.WriteFrame(c2, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
		t.Fatal(err)
	}
	if got := readLoginResponse(t, c2).GetStatus(); got != protocol.LoginResponse_OK {
		t.Fatalf("login after oversized frame = %v, want OK", got)
	}
}

func TestIdleAuthenticatedConnectionClosed(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("alice", hash, "Alice"); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	srv.idleTimeout = 150 * time.Millisecond
	go srv.Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	req := &protocol.LoginRequest{Username: "alice", Password: "pw"}
	if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
		t.Fatal(err)
	}
	readLoginResponse(t, c)

	c.SetReadDeadline(time.Now().Add(5 * time.Second))
	if _, err := protocol.ReadFrame(c); err == nil {
		t.Fatal("idle authenticated connection stayed open")
	}
}

func TestIPLockoutUsesRateLimitedStatus(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("alice", hash, "Alice"); err != nil {
		t.Fatal(err)
	}
	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	login := func(username, password string) *protocol.LoginResponse {
		t.Helper()
		c, err := net.Dial("tcp", ln.Addr().String())
		if err != nil {
			t.Fatal(err)
		}
		defer c.Close()
		req := &protocol.LoginRequest{Username: username, Password: password}
		if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
			t.Fatal(err)
		}
		return readLoginResponse(t, c)
	}
	for i := 0; i < auth.MaxFailures; i++ {
		if got := login("nobody", "wrong").GetStatus(); got != protocol.LoginResponse_BAD_CREDENTIALS {
			t.Fatalf("failure %d = %v, want BAD_CREDENTIALS", i+1, got)
		}
	}
	if got := login("alice", "pw").GetStatus(); got != protocol.LoginResponse_RATE_LIMITED {
		t.Fatalf("IP-locked login = %v, want RATE_LIMITED", got)
	}
}

func TestGameLoginKeepsPresentedTokenValid(t *testing.T) {
	store, err := state.Open(":memory:")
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
	if err := store.CreateSession(id, auth.HashToken("presented-token"), time.Now().Add(time.Hour)); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	login := func(token string) *protocol.LoginResponse {
		t.Helper()
		c, err := net.Dial("tcp", ln.Addr().String())
		if err != nil {
			t.Fatal(err)
		}
		defer c.Close()
		req := &protocol.LoginRequest{SessionToken: token}
		if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: req}}); err != nil {
			t.Fatal(err)
		}
		return readLoginResponse(t, c)
	}

	first := login("presented-token")
	if first.GetStatus() != protocol.LoginResponse_OK || len(first.GetSessionToken()) == 0 {
		t.Fatalf("token login = %v, token length %d", first.GetStatus(), len(first.GetSessionToken()))
	}
	second := login("presented-token")
	if second.GetStatus() != protocol.LoginResponse_OK {
		t.Fatalf("second token login = %v, want OK; 0.4 DLL and keychain tokens must stay valid", second.GetStatus())
	}
	if resolved, err := store.ResolveSession(auth.HashToken("presented-token")); err != nil || resolved != id {
		t.Fatalf("presented token after game login = %d, %v", resolved, err)
	}
}

func TestLobbyAssignmentAndDiscoveryFrames(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	alice, err := store.CreateAccount("alice", hash, "Alice")
	if err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	srv := New(store, auth.NewLimiter(nil))
	go srv.Serve(ctx, ln)

	c, err := net.Dial("tcp", ln.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer c.Close()
	login := &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{Username: "alice", Password: "pw", Appid: 480}}}
	if err := protocol.WriteFrame(c, login); err != nil {
		t.Fatal(err)
	}
	if response := readLoginResponse(t, c); response.Status != protocol.LoginResponse_OK {
		t.Fatalf("login = %v", response.Status)
	}

	const clientRoomID = uint64(0x0186000000001234)
	lobby := &protocol.Lobby{
		RoomId:          clientRoomID,
		Owner:           clientRoomID,
		Appid:           480,
		Type:            state.LobbyTypePublic,
		MemberLimit:     4,
		Joinable:        true,
		AssignRequestId: 77,
		Values:          map[string][]byte{"map": []byte("derail")},
	}
	lobby.Members = append(lobby.Members, &protocol.Lobby_Member{Id: alice})
	create := &protocol.Frame{Payload: &protocol.Frame_Steam{Steam: &protocol.Common_Message{
		Messages: &protocol.Common_Message_Lobby{Lobby: lobby},
	}}}
	if err := protocol.WriteFrame(c, create); err != nil {
		t.Fatal(err)
	}

	var assignedID uint64
	for i := 0; i < 12; i++ {
		frame := readSessionFrame(t, c)
		steam, ok := frame.Payload.(*protocol.Frame_Steam)
		if !ok || steam.Steam.GetLobby() == nil || steam.Steam.GetLobby().GetAssignRequestId() != 77 {
			continue
		}
		assigned := steam.Steam.GetLobby()
		if assigned.GetRoomId() == clientRoomID || !state.IsLobbySteamID(assigned.GetRoomId()) {
			t.Fatalf("assigned room_id = %#x; client ID was %#x", assigned.GetRoomId(), clientRoomID)
		}
		if assigned.GetOwner() != alice {
			t.Fatalf("assigned owner = %d, want %d", assigned.GetOwner(), alice)
		}
		assignedID = assigned.GetRoomId()
		break
	}
	if assignedID == 0 {
		t.Fatal("no authoritative lobby assignment frame")
	}

	req := &protocol.Frame{Payload: &protocol.Frame_LobbyListRequest{LobbyListRequest: &protocol.LobbyListRequest{
		RequestId: 88,
		Appid:     480,
		Filters: []*protocol.LobbyMetadataFilter{{
			Key:        "map",
			MatchValue: &protocol.LobbyMetadataFilter_StringValue{StringValue: "derail"},
		}},
	}}}
	if err := protocol.WriteFrame(c, req); err != nil {
		t.Fatal(err)
	}

	gotResponse, gotSnapshot, gotEnd := false, false, false
	for i := 0; i < 12 && !(gotResponse && gotSnapshot && gotEnd); i++ {
		frame := readSessionFrame(t, c)
		if response, ok := frame.Payload.(*protocol.Frame_LobbyListResponse); ok {
			if response.LobbyListResponse.GetRequestId() == 88 {
				gotResponse = true
			}
			continue
		}
		steam, ok := frame.Payload.(*protocol.Frame_Steam)
		if !ok || steam.Steam.GetLobby() == nil || steam.Steam.GetLobby().GetSearchRequestId() != 88 {
			continue
		}
		result := steam.Steam.GetLobby()
		if result.GetDeleted() {
			gotEnd = true
			continue
		}
		if result.GetRoomId() == assignedID {
			gotSnapshot = true
		}
		if result.GetRoomId() == clientRoomID {
			t.Fatal("discovery echoed the client-supplied room ID")
		}
	}
	if !gotResponse || !gotSnapshot || !gotEnd {
		t.Fatalf("discovery frames: response=%v snapshot=%v end=%v", gotResponse, gotSnapshot, gotEnd)
	}
}

func readSessionFrame(t *testing.T, c net.Conn) *protocol.Frame {
	t.Helper()
	c.SetReadDeadline(time.Now().Add(5 * time.Second))
	frame, err := protocol.ReadFrame(c)
	if err != nil {
		t.Fatal(err)
	}
	return frame
}

func readLoginResponse(t *testing.T, c net.Conn) *protocol.LoginResponse {
	t.Helper()
	c.SetReadDeadline(time.Now().Add(5 * time.Second))
	frame, err := protocol.ReadFrame(c)
	if err != nil {
		t.Fatal(err)
	}
	response, ok := frame.Payload.(*protocol.Frame_LoginResponse)
	if !ok {
		t.Fatalf("got %T, want LoginResponse", frame.Payload)
	}
	return response.LoginResponse
}

func waitFrame(t *testing.T, c net.Conn, what string, match func(*protocol.Frame) bool) *protocol.Frame {
	t.Helper()
	for i := 0; i < 16; i++ {
		frame := readSessionFrame(t, c)
		if match(frame) {
			return frame
		}
	}
	t.Fatalf("timed out waiting for %s", what)
	return nil
}

func TestTicketValidateAndStatsOverTCPWithRestart(t *testing.T) {
	path := filepath.Join(t.TempDir(), "sapie.db")
	store, err := state.Open(path)
	if err != nil {
		t.Fatal(err)
	}
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	aliceID, err := store.CreateAccount("alice", hash, "Alice")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("bob", hash, "Bob"); err != nil {
		t.Fatal(err)
	}

	var cancel context.CancelFunc
	var ln net.Listener
	startServer := func() {
		ln, err = net.Listen("tcp", "127.0.0.1:0")
		if err != nil {
			t.Fatal(err)
		}
		var ctx context.Context
		ctx, cancel = context.WithCancel(context.Background())
		go New(store, auth.NewLimiter(nil)).Serve(ctx, ln)
	}
	startServer()

	login := func(username string) (net.Conn, *protocol.LoginResponse) {
		c, err := net.Dial("tcp", ln.Addr().String())
		if err != nil {
			t.Fatal(err)
		}
		frame := &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{
			Username: username, Password: "pw", Appid: 480,
		}}}
		if err := protocol.WriteFrame(c, frame); err != nil {
			t.Fatal(err)
		}
		response := readLoginResponse(t, c)
		if response.GetStatus() != protocol.LoginResponse_OK {
			t.Fatalf("%s login = %v", username, response.GetStatus())
		}
		return c, response
	}
	requestTicket := func(c net.Conn) *protocol.TicketResponse {
		t.Helper()
		frame := &protocol.Frame{Payload: &protocol.Frame_TicketRequest{TicketRequest: &protocol.TicketRequest{Appid: 480}}}
		if err := protocol.WriteFrame(c, frame); err != nil {
			t.Fatal(err)
		}
		found := waitFrame(t, c, "TicketResponse", func(f *protocol.Frame) bool {
			_, ok := f.Payload.(*protocol.Frame_TicketResponse)
			return ok
		})
		return found.GetTicketResponse()
	}
	validate := func(c net.Conn, ticket []byte, steamID uint64, appid, number uint32) bool {
		t.Helper()
		frame := &protocol.Frame{Payload: &protocol.Frame_TicketValidate{TicketValidate: &protocol.TicketValidateRequest{
			Ticket: ticket, SteamId: steamID, Appid: appid, Number: number,
		}}}
		if err := protocol.WriteFrame(c, frame); err != nil {
			t.Fatal(err)
		}
		found := waitFrame(t, c, "TicketValidateResponse", func(f *protocol.Frame) bool {
			_, ok := f.Payload.(*protocol.Frame_TicketValidateResponse)
			return ok
		})
		return found.GetTicketValidateResponse().GetValid()
	}
	statsSet := func(c net.Conn, set *protocol.StatsSet) *protocol.StatsSetResponse {
		t.Helper()
		frame := &protocol.Frame{Payload: &protocol.Frame_StatsSet{StatsSet: set}}
		if err := protocol.WriteFrame(c, frame); err != nil {
			t.Fatal(err)
		}
		found := waitFrame(t, c, "StatsSetResponse", func(f *protocol.Frame) bool {
			_, ok := f.Payload.(*protocol.Frame_StatsSetResponse)
			return ok
		})
		return found.GetStatsSetResponse()
	}
	statsGet := func(c net.Conn, appid uint32, steamID uint64) *protocol.StatsResponse {
		t.Helper()
		frame := &protocol.Frame{Payload: &protocol.Frame_StatsGet{StatsGet: &protocol.StatsGet{
			Appid: appid, SteamId: steamID,
		}}}
		if err := protocol.WriteFrame(c, frame); err != nil {
			t.Fatal(err)
		}
		found := waitFrame(t, c, "StatsResponse", func(f *protocol.Frame) bool {
			_, ok := f.Payload.(*protocol.Frame_StatsResponse)
			return ok
		})
		return found.GetStatsResponse()
	}
	statValue := func(resp *protocol.StatsResponse, name string) (string, bool) {
		for _, s := range resp.GetStats() {
			if s.GetName() == name {
				return string(s.GetValue()), true
			}
		}
		return "", false
	}

	alice, _ := login("alice")
	defer alice.Close()
	bob, bobLogin := login("bob")
	defer bob.Close()
	bobID := bobLogin.GetSteamId()

	// A ticket with no appid is refused with an explicitly empty ticket.
	zeroApp := &protocol.Frame{Payload: &protocol.Frame_TicketRequest{TicketRequest: &protocol.TicketRequest{}}}
	if err := protocol.WriteFrame(alice, zeroApp); err != nil {
		t.Fatal(err)
	}
	found := waitFrame(t, alice, "empty TicketResponse", func(f *protocol.Frame) bool {
		_, ok := f.Payload.(*protocol.Frame_TicketResponse)
		return ok
	})
	if len(found.GetTicketResponse().GetTicket()) != 0 || found.GetTicketResponse().GetNumber() != 0 {
		t.Fatalf("zero-appid ticket response = %+v, want empty ticket/number 0", found.GetTicketResponse())
	}

	// Bob (a second client) validates Alice's ticket exactly once.
	first := requestTicket(alice)
	if len(first.GetTicket()) != 32 || first.GetNumber() == 0 {
		t.Fatalf("issued ticket = %d bytes number %d", len(first.GetTicket()), first.GetNumber())
	}
	if !validate(bob, first.GetTicket(), aliceID, 480, first.GetNumber()) {
		t.Fatal("bob could not validate alice's fresh ticket")
	}
	if validate(bob, first.GetTicket(), aliceID, 480, first.GetNumber()) {
		t.Fatal("replayed ticket validated a second time")
	}

	// Identity mismatch fails without consuming the ticket.
	second := requestTicket(alice)
	if validate(bob, second.GetTicket(), bobID, 480, second.GetNumber()) {
		t.Fatal("ticket validated under the wrong identity")
	}
	if validate(bob, second.GetTicket(), aliceID, 900, second.GetNumber()) {
		t.Fatal("ticket validated under the wrong app")
	}
	if !validate(bob, second.GetTicket(), aliceID, 480, second.GetNumber()) {
		t.Fatal("ticket lost after failed mismatch attempts")
	}

	// Altered ticket bytes fail; the intact ticket still validates.
	third := requestTicket(alice)
	tampered := append([]byte(nil), third.GetTicket()...)
	tampered[0] ^= 0xff
	if validate(bob, tampered, aliceID, 480, third.GetNumber()) {
		t.Fatal("tampered ticket validated")
	}
	if !validate(bob, third.GetTicket(), aliceID, 480, third.GetNumber()) {
		t.Fatal("intact ticket rejected after tamper attempt")
	}

	// Expired server-side record fails.
	nonce := make([]byte, 32)
	for i := range nonce {
		nonce[i] = byte(i)
	}
	if err := store.IssueTicket(aliceID, 480, 99, nonce, time.Now().Add(-time.Minute)); err != nil {
		t.Fatal(err)
	}
	expired := state.TicketHash(aliceID, 480, nonce)
	if validate(bob, expired, aliceID, 480, 99) {
		t.Fatal("expired ticket validated")
	}

	// A ticket issued before the restart remains validatable after it.
	survivor := requestTicket(alice)

	// Stats: valid upload acknowledged, invalid upload rejected and harmless.
	if ack := statsSet(alice, &protocol.StatsSet{Appid: 480, Stats: []*protocol.StatValue{
		{Name: "kills", Value: []byte{12, 0, 0, 0}},
	}}); !ack.GetOk() {
		t.Fatalf("valid StatsSet ack = %+v, want ok", ack)
	}
	if ack := statsSet(alice, &protocol.StatsSet{Appid: 480, Stats: []*protocol.StatValue{
		{Name: "kills", Value: []byte{99, 0, 0, 0}},
		{Name: "kills", Value: []byte{99, 0, 0, 0}},
	}}); ack.GetOk() || ack.GetError() == "" {
		t.Fatalf("duplicate StatsSet ack = %+v, want ok=false with reason", ack)
	}
	if ack := statsSet(alice, &protocol.StatsSet{Appid: 900, Stats: []*protocol.StatValue{
		{Name: "wins", Value: []byte{3, 0, 0, 0}},
	}}); !ack.GetOk() {
		t.Fatalf("app-900 StatsSet ack = %+v, want ok", ack)
	}
	// Bob's own stats write must not touch Alice's rows.
	if ack := statsSet(bob, &protocol.StatsSet{Appid: 480, Stats: []*protocol.StatValue{
		{Name: "kills", Value: []byte{77, 0, 0, 0}},
	}}); !ack.GetOk() {
		t.Fatalf("bob StatsSet ack = %+v, want ok", ack)
	}

	view480 := statsGet(bob, 480, aliceID)
	if v, ok := statValue(view480, "kills"); !ok || v != string([]byte{12, 0, 0, 0}) {
		t.Fatalf("bob's app-480 view of alice kills = %q, %v; want 12 from alice's accepted upload", v, ok)
	}
	if _, ok := statValue(view480, "wins"); ok {
		t.Fatal("app-900 stat leaked into app-480 response")
	}
	viewAll := statsGet(bob, 0, aliceID)
	if _, ok := statValue(viewAll, "wins"); !ok {
		t.Fatal("app-900 stat missing from unfiltered response")
	}
	bobOwn, err := store.StatsOf(bobID)
	if err != nil {
		t.Fatal(err)
	}
	if len(bobOwn.Stats) != 1 || string(bobOwn.Stats[0].Value) != string([]byte{77, 0, 0, 0}) {
		t.Fatalf("bob's own stats after writes = %+v", bobOwn.Stats)
	}

	// Restart the server on the same database file.
	alice.Close()
	bob.Close()
	cancel()
	ln.Close()
	if err := store.Close(); err != nil {
		t.Fatal(err)
	}
	store, err = state.Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	startServer()
	defer cancel()
	defer ln.Close()

	alice2, _ := login("alice")
	defer alice2.Close()
	bob2, _ := login("bob")
	defer bob2.Close()
	if !validate(bob2, survivor.GetTicket(), aliceID, 480, survivor.GetNumber()) {
		t.Fatal("pre-restart ticket rejected after restart")
	}
	afterRestart := statsGet(alice2, 480, 0)
	if v, ok := statValue(afterRestart, "kills"); !ok || v != string([]byte{12, 0, 0, 0}) {
		t.Fatalf("stats after restart = %q, %v; want persisted 12", v, ok)
	}
}

type gameServerRemoteConn struct {
	net.Conn
	remote net.Addr
}

func (c gameServerRemoteConn) RemoteAddr() net.Addr { return c.remote }

func TestGameServerHeartbeatUsesAuthenticatedIdentityAndPeerIP(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	id, err := store.CreateAccount("dedicated", "hash", "Dedicated")
	if err != nil {
		t.Fatal(err)
	}
	local, peer := net.Pipe()
	defer local.Close()
	defer peer.Close()
	conn := gameServerRemoteConn{Conn: local, remote: &net.TCPAddr{IP: net.ParseIP("203.0.113.10"), Port: 45000}}
	srv := New(store, auth.NewLimiter(nil))
	session := &Session{steamID:id, appid:480, conn:conn}
	srv.handleGameServer(session, nil, &protocol.Gameserver{
		Id:id+999, Appid:480, Ip:0xc0000201, Port:27015, QueryPort:27016,
		ServerName:[]byte("Dedicated test"), MapName:[]byte("map_a"),
		DedicatedServer:true, MaxPlayerCount:16, NumPlayers:3,
	})
	if !session.gameServerRegistered {
		t.Fatal("successful registration was not tracked by its session")
	}
	registered, err := store.GameServerBySteamID(id)
	if err != nil {
		t.Fatal(err)
	}
	if registered.SteamID != id || registered.IP != 0xcb00710a ||
		registered.Port != 27015 || registered.QueryPort != 27016 ||
		registered.Players != 3 || registered.Name != "Dedicated test" {
		t.Fatalf("stored server: %+v", registered)
	}
	srv.handleGameServer(session, nil, &protocol.Gameserver{Offline:true})
	if session.gameServerRegistered {
		t.Fatal("offline heartbeat left the session marked as registered")
	}
	if count, err := store.GameServerCount(); err != nil {
		t.Fatal(err)
	} else if count != 0 {
		t.Fatalf("offline heartbeat left %d directory rows", count)
	}

	otherID, err := store.CreateAccount("ordinary", "hash", "Ordinary")
	if err != nil {
		t.Fatal(err)
	}
	if err := store.UpsertGameServer(state.GameServer{SteamID: otherID, AppID: 480, IP: 0xcb00710b,
		Port: 27015, QueryPort: 27016}); err != nil {
		t.Fatal(err)
	}
	srv.disconnect(&Session{steamID: otherID})
	if _, err := store.GameServerBySteamID(otherID); err != nil {
		t.Fatal("ordinary session disconnect removed an unrelated server registration:", err)
	}
}



func TestSAPIEFriendsServerDirectoryQueryReturnsOnlyFriends(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil { t.Fatal(err) }
	defer store.Close()

	owner, err := store.CreateAccount("directory-owner", "hash", "Directory Owner")
	if err != nil { t.Fatal(err) }
	friend, err := store.CreateAccount("directory-friend", "hash", "Directory Friend")
	if err != nil { t.Fatal(err) }
	stranger, err := store.CreateAccount("directory-stranger", "hash", "Directory Stranger")
	if err != nil { t.Fatal(err) }
	if err := store.AddFriend(owner, friend); err != nil { t.Fatal(err) }

	for _, server := range []state.GameServer{
		{SteamID: friend, AppID: 480, IP: 0xcb007101, Port: 27015, QueryPort: 27016, Name: "Friend server"},
		{SteamID: stranger, AppID: 480, IP: 0xcb007102, Port: 27015, QueryPort: 27016, Name: "Stranger server"},
	} {
		if err := store.UpsertGameServer(server); err != nil { t.Fatal(err) }
	}

	serverConn, clientConn := net.Pipe()
	defer serverConn.Close()
	defer clientConn.Close()
	srv := New(store, auth.NewLimiter(nil))
	session := &Session{steamID: owner, appid: 480, conn: serverConn}
	const requestID = uint64(42)
	request := &protocol.Common_Message{
		DestId: requestID,
		Messages: &protocol.Common_Message_Gameserver{Gameserver: &protocol.Gameserver{
			Appid: 480, Offline: true, Product: []byte(gameServerDirectoryQueryPrefix + "friends"),
		}},
	}
	done := make(chan struct{})
	go func() {
		srv.handleGameServer(session, request, request.GetGameserver())
		close(done)
	}()

	first, err := protocol.ReadFrame(clientConn)
	if err != nil { t.Fatal(err) }
	firstSteam := first.GetSteam()
	if firstSteam == nil || firstSteam.GetDestId() != requestID || firstSteam.GetGameserver() == nil {
		t.Fatalf("unexpected first directory frame: %+v", first)
	}
	if got := firstSteam.GetGameserver().GetId(); got != friend {
		t.Fatalf("returned server owner = %d, want friend %d", got, friend)
	}
	if got := string(firstSteam.GetGameserver().GetServerName()); got != "Friend server" {
		t.Fatalf("returned server name = %q", got)
	}

	last, err := protocol.ReadFrame(clientConn)
	if err != nil { t.Fatal(err) }
	lastSteam := last.GetSteam()
	if lastSteam == nil || lastSteam.GetDestId() != requestID || lastSteam.GetGameserver() == nil {
		t.Fatalf("unexpected directory completion frame: %+v", last)
	}
	if !lastSteam.GetGameserver().GetOffline() ||
		string(lastSteam.GetGameserver().GetProduct()) != gameServerDirectoryResultPrefix+"complete" {
		t.Fatalf("directory completion marker = %+v", lastSteam.GetGameserver())
	}
	<-done
}

func TestTicketValidateCancelledAndUnknownOverTCP(t *testing.T) {
	store, err := state.Open(":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer store.Close()
	hash, err := auth.HashPassword("pw")
	if err != nil {
		t.Fatal(err)
	}
	aliceID, err := store.CreateAccount("alice", hash, "Alice")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.CreateAccount("bob", hash, "Bob"); err != nil {
		t.Fatal(err)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	go New(store, auth.NewLimiter(nil)).Serve(ctx, ln)

	login := func(username string) net.Conn {
		t.Helper()
		c, err := net.Dial("tcp", ln.Addr().String())
		if err != nil {
			t.Fatal(err)
		}
		if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_Login{Login: &protocol.LoginRequest{
			Username: username, Password: "pw", Appid: 480,
		}}}); err != nil {
			t.Fatal(err)
		}
		resp := readLoginResponse(t, c)
		if resp.GetStatus() != protocol.LoginResponse_OK {
			t.Fatalf("%s login = %v", username, resp.GetStatus())
		}
		return c
	}
	requestTicket := func(c net.Conn) *protocol.TicketResponse {
		t.Helper()
		if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_TicketRequest{TicketRequest: &protocol.TicketRequest{Appid: 480}}}); err != nil {
			t.Fatal(err)
		}
		found := waitFrame(t, c, "TicketResponse", func(f *protocol.Frame) bool {
			_, ok := f.Payload.(*protocol.Frame_TicketResponse)
			return ok
		})
		return found.GetTicketResponse()
	}
	validate := func(c net.Conn, ticket []byte, steamID uint64, appid, number uint32) bool {
		t.Helper()
		if err := protocol.WriteFrame(c, &protocol.Frame{Payload: &protocol.Frame_TicketValidate{TicketValidate: &protocol.TicketValidateRequest{
			Ticket: ticket, SteamId: steamID, Appid: appid, Number: number,
		}}}); err != nil {
			t.Fatal(err)
		}
		found := waitFrame(t, c, "TicketValidateResponse", func(f *protocol.Frame) bool {
			_, ok := f.Payload.(*protocol.Frame_TicketValidateResponse)
			return ok
		})
		return found.GetTicketValidateResponse().GetValid()
	}

	alice := login("alice")
	defer alice.Close()
	bob := login("bob")
	defer bob.Close()

	// Cancelled ticket: owner cancels, then peer validation must fail.
	issued := requestTicket(alice)
	if len(issued.GetTicket()) != 32 || issued.GetNumber() == 0 {
		t.Fatalf("issued ticket = %+v", issued)
	}
	if err := protocol.WriteFrame(alice, &protocol.Frame{Payload: &protocol.Frame_TicketCancel{TicketCancel: &protocol.TicketCancel{
		Ticket: issued.GetTicket(), SteamId: aliceID, Appid: 480, Number: issued.GetNumber(),
	}}}); err != nil {
		t.Fatal(err)
	}
	// Cancellation has no response frame; give the server a moment to process.
	time.Sleep(100 * time.Millisecond)
	if validate(bob, issued.GetTicket(), aliceID, 480, issued.GetNumber()) {
		t.Fatal("cancelled ticket validated")
	}

	// Unknown ticket: never issued, well-formed length.
	unknown := make([]byte, 32)
	for i := range unknown {
		unknown[i] = byte(i + 1)
	}
	if validate(bob, unknown, aliceID, 480, 1) {
		t.Fatal("unknown ticket validated")
	}
}
