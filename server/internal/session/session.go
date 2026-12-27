// Package session owns the TCP accept loop and authenticated connections.
package session

import (
	"bytes"
	"context"
	"crypto/rand"
	"database/sql"
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"log"
	"net"
	"sync"
	"strings"
	"time"

	"github.com/sapie/sapie/server/internal/auth"
	"github.com/sapie/sapie/server/internal/protocol"
	"github.com/sapie/sapie/server/internal/router"
	"github.com/sapie/sapie/server/internal/state"
)

const (
	loginTimeout   = 10 * time.Second
	pingInterval   = 30 * time.Second
	readTimeout    = 90 * time.Second
	lockoutWindow  = time.Minute
	tokenLifetime  = 24 * time.Hour
	ticketLifetime = 10 * time.Minute
)

var errLoginLocked = errors.New("login temporarily locked after repeated failures")

func (s *Server) accountAllowed(steamID uint64) (bool, error) {
	return s.limiter.AllowBucket(auth.AccountBucket(steamID), auth.MaxFailures, lockoutWindow)
}

type Session struct {
	steamID              uint64
	personaName          string
	appid                uint32
	conn                 net.Conn
	writeMu              sync.Mutex
	done                 chan struct{}
	closeOnce            sync.Once
	ticketNumber         uint32 // owned by the frame loop
	gameServerRegistered bool   // owned by the frame loop

	endpointsMu sync.RWMutex
	endpoints   *protocol.EndpointReport
}

func (c *Session) Send(frame *protocol.Frame) error {
	c.writeMu.Lock()
	defer c.writeMu.Unlock()
	return protocol.WriteFrame(c.conn, frame)
}

func (c *Session) stop() { c.closeOnce.Do(func() { close(c.done) }) }

// setEndpoints keeps the client's own UDP ports but replaces its reported IP
// with the authenticated connection's address, so a forged IP is never stored.
func (c *Session) setEndpoints(report *protocol.EndpointReport, remote net.Addr) {
	if report == nil {
		return
	}
	tcp, _ := remote.(*net.TCPAddr)
	clean := &protocol.EndpointReport{}
	if len(report.GetIpv4()) == net.IPv4len && validPort(report.GetIpv4Port()) {
		clean.Ipv4 = append([]byte(nil), report.GetIpv4()...)
		if tcp != nil && tcp.IP.To4() != nil {
			clean.Ipv4 = append([]byte(nil), tcp.IP.To4()...)
		}
		clean.Ipv4Port = report.GetIpv4Port()
	}
	if len(report.GetIpv6()) == net.IPv6len && validPort(report.GetIpv6Port()) {
		clean.Ipv6 = append([]byte(nil), report.GetIpv6()...)
		if tcp != nil && tcp.IP.To4() == nil && tcp.IP.To16() != nil {
			clean.Ipv6 = append([]byte(nil), tcp.IP.To16()...)
		}
		clean.Ipv6Port = report.GetIpv6Port()
	}
	c.endpointsMu.Lock()
	c.endpoints = clean
	c.endpointsMu.Unlock()
}

func validPort(port uint32) bool { return port >= 1 && port <= 65535 }

func (c *Session) reportedEndpoints() *protocol.EndpointReport {
	c.endpointsMu.RLock()
	defer c.endpointsMu.RUnlock()
	if c.endpoints == nil {
		return &protocol.EndpointReport{}
	}
	return &protocol.EndpointReport{
		Ipv4: append([]byte(nil), c.endpoints.Ipv4...), Ipv4Port: c.endpoints.Ipv4Port,
		Ipv6: append([]byte(nil), c.endpoints.Ipv6...), Ipv6Port: c.endpoints.Ipv6Port,
	}
}

type Server struct {
	store       *state.Store
	limiter     *auth.Limiter
	router      *router.Router
	idleTimeout time.Duration

	mu    sync.RWMutex
	peers map[uint64]*Session
}

func New(store *state.Store, limiter *auth.Limiter) *Server {
	s := &Server{
		store: store, limiter: limiter,
		idleTimeout: readTimeout, peers: make(map[uint64]*Session),
	}
	s.router = router.NewWithResolver(s, store)
	// Relay counters are per live sender; the login limiter is persistent and
	// would turn packet floods into rate_events writes.
	s.router.SetRelayLimiter(auth.NewLimiter(nil))
	return s
}

func (s *Server) Router() *router.Router { return s.router }

func (s *Server) Deliver(to uint64, frame *protocol.Frame) { s.router.Deliver(to, frame) }

func (s *Server) IsOnline(steamID uint64) bool {
	_, ok := s.PeerFor(steamID)
	return ok
}

func (s *Server) IsBlocked(a, b uint64) (bool, error) { return s.store.IsBlocked(a, b) }

func (s *Server) PeerFor(id uint64) (router.Peer, bool) {
	s.mu.RLock()
	defer s.mu.RUnlock()
	peer, ok := s.peers[id]
	return peer, ok
}

func (s *Server) endpointsOf(id uint64) *protocol.EndpointReport {
	peer, ok := s.PeerFor(id)
	if !ok {
		return nil
	}
	session, ok := peer.(*Session)
	if !ok {
		return nil
	}
	return session.reportedEndpoints()
}

func (s *Server) Serve(ctx context.Context, ln net.Listener) error {
	go func() {
		<-ctx.Done()
		s.CloseAll()
		ln.Close()
	}()
	for {
		conn, err := ln.Accept()
		if err != nil {
			if ctx.Err() != nil {
				return nil
			}
			return err
		}
		go s.handle(conn)
	}
}

func (s *Server) CloseAll() {
	s.mu.RLock()
	sessions := make([]*Session, 0, len(s.peers))
	for _, peer := range s.peers {
		sessions = append(sessions, peer)
	}
	s.mu.RUnlock()
	for _, peer := range sessions {
		peer.conn.Close()
	}
}

func (s *Server) handle(conn net.Conn) {
	session := &Session{conn: conn, done: make(chan struct{})}
	defer conn.Close()
	defer session.stop()

	conn.SetReadDeadline(time.Now().Add(loginTimeout))
	var head [4]byte
	if _, err := io.ReadFull(conn, head[:]); err != nil {
		return
	}
	if looksLikeHTTP(head[:]) {
		rejectHTTP(conn)
		return
	}
	frame, err := protocol.ReadFrame(io.MultiReader(bytes.NewReader(head[:]), conn))
	if err != nil {
		return
	}
	login, ok := frame.Payload.(*protocol.Frame_Login)
	if !ok {
		return // first frame must be LoginRequest; anything else closes the connection
	}

	ip := hostFromAddr(conn.RemoteAddr())
	if !s.limiter.Allow(ip) {
		log.Printf("session: login from %s: %v", ip, errLoginLocked)
		s.sendLoginResult(session, protocol.LoginResponse_RATE_LIMITED, 0, nil, nil, nil)
		return
	}
	var account *state.AuthAccount
	oldHash := ""
	if token := login.Login.GetSessionToken(); token != "" {
		oldHash = auth.HashToken(token)
		steamID, err := s.store.ResolveSession(oldHash)
		if err != nil {
			s.limiter.RecordFailure(ip)
			s.sendLoginResult(session, protocol.LoginResponse_BAD_CREDENTIALS, 0, nil, nil, nil)
			return
		}
		stored, err := s.store.AccountBySteamID(steamID)
		if err != nil {
			s.limiter.RecordFailure(ip)
			s.sendLoginResult(session, protocol.LoginResponse_BAD_CREDENTIALS, 0, nil, nil, nil)
			return
		}
		account = &state.AuthAccount{Account: stored}
	} else {
		stored, err := s.store.AccountByUsername(login.Login.GetUsername())
		if err != nil || !auth.VerifyPassword(stored.PasswordHash, login.Login.GetPassword()) {
			s.limiter.RecordFailure(ip)
			if err == nil {
				if recordErr := s.limiter.RecordBucket(auth.AccountBucket(stored.SteamID)); recordErr != nil {
					log.Printf("session: account limiter: %v", recordErr)
				}
			}
			s.sendLoginResult(session, protocol.LoginResponse_BAD_CREDENTIALS, 0, nil, nil, nil)
			return
		}
		account = stored
	}
	allowed, err := s.accountAllowed(account.SteamID)
	if err != nil || !allowed {
		log.Printf("session: login for account %d: %v", account.SteamID, errLoginLocked)
		s.sendLoginResult(session, protocol.LoginResponse_RATE_LIMITED, 0, nil, nil, nil)
		return
	}

	token, err := auth.NewToken()
	if err != nil {
		log.Printf("session: token generation: %v", err)
		return
	}
	// A game login does not rotate a presented token: the shipped DLL keeps its
	// in-memory token and the launcher keeps the same token in the keychain.
	if err := s.store.CreateSession(account.SteamID, auth.HashToken(token), time.Now().Add(tokenLifetime)); err != nil {
		log.Printf("session: store session: %v", err)
		return
	}
	session.steamID = account.SteamID
	session.personaName = account.PersonaName
	session.appid = login.Login.GetAppid()
	session.setEndpoints(login.Login.GetEndpoints(), conn.RemoteAddr())
	s.register(session)
	defer s.disconnect(session)
	go s.heartbeat(session)

	s.sendLoginResult(session, protocol.LoginResponse_OK, account.SteamID,
		[]byte(account.PersonaName), []byte(token), s.friendSnapshots(account.SteamID))
	s.pushPresence(session, true)

	for {
		conn.SetReadDeadline(time.Now().Add(s.idleTimeout))
		frame, err = protocol.ReadFrame(conn)
		if err != nil {
			return
		}
		switch payload := frame.Payload.(type) {
		case *protocol.Frame_Ping:
			_ = session.Send(&protocol.Frame{Payload: &protocol.Frame_Pong{Pong: true}})
		case *protocol.Frame_EndpointReport:
			session.setEndpoints(payload.EndpointReport, conn.RemoteAddr())
		case *protocol.Frame_EndpointSignal:
			continue // signaling is server-authored; a client copy is never accepted
		case *protocol.Frame_LobbyListRequest:
			s.handleLobbyList(session, payload.LobbyListRequest)
		case *protocol.Frame_Steam:
			s.handleSteam(session, payload.Steam)
		case *protocol.Frame_TicketRequest:
			s.handleTicketRequest(session, payload.TicketRequest)
		case *protocol.Frame_TicketValidate:
			s.handleTicketValidate(session, payload.TicketValidate)
		case *protocol.Frame_TicketCancel:
			s.handleTicketCancel(session, payload.TicketCancel)
		case *protocol.Frame_StatsGet:
			s.handleStatsGet(session, payload.StatsGet)
		case *protocol.Frame_StatsSet:
			s.handleStatsSet(session, payload.StatsSet)
		case *protocol.Frame_ContentServerRequest:
			// shortcut: neutral ack only, return real content-server data when a store exists.
			response := &protocol.ContentServerResponse{Ok: true}
			if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_ContentServerResponse{ContentServerResponse: response}}); err != nil {
				log.Printf("session %d: content server response: %v", session.steamID, err)
			}
		case *protocol.Frame_AchievementUnlock:
			s.handleAchievementUnlock(session, payload.AchievementUnlock)
		default:
			log.Printf("session %d: %T ignored (no-op)", session.steamID, frame.Payload)
		}
	}
}

func (s *Server) friendSnapshots(steamID uint64) []*protocol.FriendSnapshot {
	friends, err := s.store.FriendsPresence(steamID)
	if err != nil {
		log.Printf("session %d: friends: %v", steamID, err)
		return nil
	}
	snapshots := make([]*protocol.FriendSnapshot, 0, len(friends))
	for _, friend := range friends {
		personaState := []byte("0")
		if s.IsOnline(friend.SteamID) {
			personaState = []byte("1")
		}
		friend.RichPresence[state.PersonaStateKey] = personaState
		snapshots = append(snapshots, &protocol.FriendSnapshot{
			SteamId:      friend.SteamID,
			PersonaName:  []byte(friend.PersonaName),
			Appid:        friend.Appid,
			LobbyId:      friend.LobbyID,
			RichPresence: friend.RichPresence,
		})
	}
	return snapshots
}

func (s *Server) pushPresence(session *Session, online bool) {
	presence, err := s.store.PresenceOf(session.steamID)
	if err != nil {
		log.Printf("session %d: presence: %v", session.steamID, err)
		return
	}
	personaState := []byte("0")
	if online {
		personaState = []byte("1")
	}
	presence.RichPresence[state.PersonaStateKey] = personaState
	s.router.Route(session.steamID, &protocol.Common_Message{
		Messages: &protocol.Common_Message_Friend{Friend: &protocol.Friend{
			Id:           session.steamID,
			Name:         []byte(session.personaName),
			RichPresence: presence.RichPresence,
			Appid:        presence.Appid,
			LobbyId:      presence.LobbyID,
		}},
	})
}

func (s *Server) handleSteam(session *Session, msg *protocol.Common_Message) {
	if msg == nil {
		return
	}
	switch payload := msg.Messages.(type) {
	case *protocol.Common_Message_Friend:
		friend := payload.Friend
		if friend == nil {
			return
		}
		friend.Id = session.steamID
		if friend.Appid != 0 {
			session.appid = friend.Appid
		}
		if err := s.store.UpdatePresence(session.steamID, string(friend.Name), friend.Appid, friend.LobbyId, friend.RichPresence); err != nil {
			log.Printf("session %d: store presence: %v", session.steamID, err)
			return
		}
	case *protocol.Common_Message_Lobby:
		lobby := payload.Lobby
		if lobby == nil {
			return
		}
		if lobby.GetDeleted() {
			if err := s.store.DeleteLobby(lobby.GetRoomId(), session.steamID); err != nil {
				log.Printf("session %d: delete lobby %d: %v", session.steamID, lobby.GetRoomId(), err)
			}
			return
		}
		snapshot := state.Lobby{
			LobbyID:         lobby.GetRoomId(),
			Owner:           lobby.GetOwner(),
			Appid:           lobby.GetAppid(),
			MemberLimit:     lobby.GetMemberLimit(),
			Type:            lobby.GetType(),
			Joinable:        lobby.GetJoinable(),
			AssignRequestID: lobby.GetAssignRequestId(),
			Values:          make(map[string]string, len(lobby.GetValues())),
		}
		for k, v := range lobby.GetValues() {
			snapshot.Values[k] = string(v)
		}
		for _, member := range lobby.GetMembers() {
			snapshot.Members = append(snapshot.Members, member.GetId())
		}
		assignedID, created, err := s.store.SyncLobby(session.steamID, snapshot)
		if err != nil {
			log.Printf("session %d: sync lobby %d: %v", session.steamID, snapshot.LobbyID, err)
			return
		}
		if created {
			// The creating client learns the server-issued ID through the lobby
			// callback path; the client-supplied room_id is never echoed as authority.
			assigned := cloneLobby(lobby)
			assigned.RoomId = assignedID
			assigned.Owner = session.steamID
			assigned.AssignRequestId = snapshot.AssignRequestID
			assigned.SearchRequestId = 0
			s.router.Deliver(session.steamID, &protocol.Frame{Payload: &protocol.Frame_Steam{
				Steam: &protocol.Common_Message{Messages: &protocol.Common_Message_Lobby{Lobby: assigned}},
			}})
			return
		}
		lobby.RoomId = assignedID
		lobby.Owner = session.steamID
	case *protocol.Common_Message_LobbyMessages:
		event := payload.LobbyMessages
		if event == nil {
			return
		}
		switch event.GetType() {
		case protocol.Lobby_Messages_JOIN:
			if err := s.store.JoinLobby(event.GetId(), session.steamID, session.appid); err != nil {
				log.Printf("session %d: join lobby %d: %v", session.steamID, event.GetId(), err)
				return
			}
			signal := &protocol.EndpointSignal{SteamId: session.steamID, Endpoints: session.reportedEndpoints()}
			s.router.RouteEndpoints(session.steamID, event.GetId(), signal, s.endpointsOf)
		case protocol.Lobby_Messages_LEAVE:
			if err := s.store.LeaveLobby(event.GetId(), session.steamID); err != nil {
				log.Printf("session %d: leave lobby %d: %v", session.steamID, event.GetId(), err)
				return
			}
			msg.DestId = 0 // every remaining member must see the departure
		case protocol.Lobby_Messages_CHANGE_OWNER:
			if err := s.store.ChangeLobbyOwner(event.GetId(), session.steamID, event.GetIdata()); err != nil {
				log.Printf("session %d: change owner of lobby %d: %v", session.steamID, event.GetId(), err)
				return
			}
			msg.DestId = 0 // every member must see the new owner
		}
	case *protocol.Common_Message_FriendMessages:
		if invite := payload.FriendMessages; invite != nil &&
			invite.GetType() == protocol.Friend_Messages_GAME_INVITE && len(invite.GetConnectStr()) > 0 {
			if err := s.store.SetConnectStr(session.steamID, string(invite.GetConnectStr())); err != nil {
				log.Printf("session %d: store connect string: %v", session.steamID, err)
			}
		}
	case *protocol.Common_Message_Gameserver:
		s.handleGameServer(session, msg, payload.Gameserver)
		return // directory advertisements and queries are server-owned, not peer-relayed messages
	case *protocol.Common_Message_NetworkingSockets:
		stampSourceHint(session.conn.RemoteAddr(), msg)
	}
	s.router.Route(session.steamID, msg)
}

// handleLobbyList answers a discovery request and sends the matching lobbies
// through the same Common_Message_Lobby path the game already consumes.

// handleGameServer treats the authenticated session as the authority for
// SteamID and AppID, and derives the advertised IPv4 address from the TCP peer.
const (
	gameServerDirectoryQueryPrefix = "sapie.directory-query.v1:"
	gameServerDirectoryResultPrefix = "sapie.directory-result.v1:"
)

func (s *Server) handleGameServer(session *Session, message *protocol.Common_Message, advertised *protocol.Gameserver) {
	if advertised == nil || session.steamID == 0 || session.appid == 0 {
		return
	}
	// The query envelope uses the existing Gameserver wire message so both
	// protocol copies and generated bindings stay wire-compatible. A zero ID,
	// offline flag, reserved product marker, and nonzero dest_id distinguish it
	// from a real server shutdown advertisement.
	if advertised.GetId() == 0 && advertised.GetOffline() &&
		strings.HasPrefix(string(advertised.GetProduct()), gameServerDirectoryQueryPrefix) {
		if message == nil || message.GetDestId() == 0 {
			return
		}
		mode := strings.TrimPrefix(string(advertised.GetProduct()), gameServerDirectoryQueryPrefix)
		switch mode {
		case "internet", "friends":
			s.handleGameServerDirectoryRequest(session, message.GetDestId(), advertised.GetAppid(), mode == "friends")
		default:
			log.Printf("session %d: unsupported server directory query mode %q", session.steamID, mode)
			s.sendGameServerDirectoryEnd(session, message.GetDestId(), advertised.GetAppid(), false)
		}
		return
	}
	if advertised.GetAppid() != 0 && advertised.GetAppid() != session.appid {
		log.Printf("session %d: rejected game server AppID %d (session AppID %d)",
			session.steamID, advertised.GetAppid(), session.appid)
		return
	}
	if advertised.GetOffline() {
		if err := s.store.RemoveGameServer(session.steamID); err != nil && !errors.Is(err, sql.ErrNoRows) {
			log.Printf("session %d: remove game server advertisement: %v", session.steamID, err)
		}
		session.gameServerRegistered = false
		return
	}
	tcp, ok := session.conn.RemoteAddr().(*net.TCPAddr)
	if !ok || tcp.IP.To4() == nil {
		log.Printf("session %d: game server advertisement requires an IPv4 TCP peer", session.steamID)
		return
	}
	ip := binary.BigEndian.Uint32(tcp.IP.To4())
	queryPort := advertised.GetQueryPort()
	if queryPort == 0 {
		queryPort = advertised.GetPort()
	}
	record := state.GameServer{
		SteamID: session.steamID, AppID: session.appid, IP: ip,
		Port: advertised.GetPort(), QueryPort: queryPort,
		Name: string(advertised.GetServerName()), Map: string(advertised.GetMapName()),
		Description: string(advertised.GetGameDescription()), Product: string(advertised.GetProduct()),
		ModDir: string(advertised.GetModDir()), Region: string(advertised.GetRegion()),
		Tags: string(advertised.GetTags()), GameData: string(advertised.GetGamedata()),
		Dedicated: advertised.GetDedicatedServer(), PasswordProtected: advertised.GetPasswordProtected(),
		Secure: advertised.GetSecure(), MaxPlayers: advertised.GetMaxPlayerCount(),
		Players: advertised.GetNumPlayers(), BotPlayers: advertised.GetBotPlayerCount(),
		Version: advertised.GetVersion(),
	}
	if err := s.store.UpsertGameServer(record); err != nil {
		log.Printf("session %d: reject game server advertisement: %v", session.steamID, err)
		return
	}
	session.gameServerRegistered = true
}


// handleGameServerDirectoryRequest serves the SAPIE-owned Internet server
// directory over the requester's authenticated TCP session. Friends queries
// are independently filtered through the persisted, block-aware friend list.
func (s *Server) handleGameServerDirectoryRequest(session *Session, requestID uint64, appID uint32, friendsOnly bool) {
	if requestID == 0 || appID == 0 {
		return
	}
	servers, err := s.store.GameServersByAppID(appID)
	if err != nil {
		log.Printf("session %d: server directory query for app %d: %v", session.steamID, appID, err)
		s.sendGameServerDirectoryEnd(session, requestID, appID, false)
		return
	}
	friends := map[uint64]struct{}{}
	if friendsOnly {
		ids, friendErr := s.store.FriendsOf(session.steamID)
		if friendErr != nil {
			log.Printf("session %d: server directory friends query: %v", session.steamID, friendErr)
			s.sendGameServerDirectoryEnd(session, requestID, appID, false)
			return
		}
		for _, id := range ids {
			friends[id] = struct{}{}
		}
	}
	for _, server := range servers {
		if friendsOnly {
			if _, ok := friends[server.SteamID]; !ok {
				continue
			}
		}
		advertisement := &protocol.Gameserver{
			Id: server.SteamID, Appid: server.AppID, Ip: server.IP,
			Port: server.Port, QueryPort: server.QueryPort,
			ServerName: []byte(server.Name), MapName: []byte(server.Map),
			GameDescription: []byte(server.Description), Product: []byte(server.Product),
			ModDir: []byte(server.ModDir), Region: []byte(server.Region),
			Tags: []byte(server.Tags), Gamedata: []byte(server.GameData),
			DedicatedServer: server.Dedicated, PasswordProtected: server.PasswordProtected,
			Secure: server.Secure, MaxPlayerCount: server.MaxPlayers,
			NumPlayers: server.Players, BotPlayerCount: server.BotPlayers,
			Version: server.Version,
		}
		response := &protocol.Common_Message{
			SourceId: 0, DestId: requestID,
			Messages: &protocol.Common_Message_Gameserver{Gameserver: advertisement},
		}
		if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_Steam{Steam: response}}); err != nil {
			log.Printf("session %d: server directory response: %v", session.steamID, err)
			return
		}
	}
	s.sendGameServerDirectoryEnd(session, requestID, appID, true)
}

func (s *Server) sendGameServerDirectoryEnd(session *Session, requestID uint64, appID uint32, ok bool) {
	status := "failed"
	if ok {
		status = "complete"
	}
	marker := &protocol.Gameserver{
		Appid: appID, Offline: true,
		Product: []byte(gameServerDirectoryResultPrefix + status),
	}
	response := &protocol.Common_Message{
		DestId: requestID,
		Messages: &protocol.Common_Message_Gameserver{Gameserver: marker},
	}
	if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_Steam{Steam: response}}); err != nil {
		log.Printf("session %d: server directory completion: %v", session.steamID, err)
	}
}

func (s *Server) handleLobbyList(session *Session, req *protocol.LobbyListRequest) {
	if req == nil {
		return
	}
	q := state.LobbySearch{
		Requester:  session.steamID,
		Appid:      req.GetAppid(),
		Joinable:   req.GetJoinable(),
		MinMembers: req.GetMinMembers(),
		MaxMembers: req.GetMaxMembers(),
	}
	for _, f := range req.GetFilters() {
		filter := state.LobbyFilter{Key: f.GetKey(), Compare: state.LobbyComparison(f.GetComparison())}
		switch v := f.GetMatchValue().(type) {
		case *protocol.LobbyMetadataFilter_StringValue:
			value := v.StringValue
			filter.String = &value
		case *protocol.LobbyMetadataFilter_NumericValue:
			value := v.NumericValue
			filter.Numeric = &value
		}
		q.Filters = append(q.Filters, filter)
	}
	ids, err := s.store.SearchLobbies(q)
	if err != nil {
		log.Printf("session %d: lobby search: %v", session.steamID, err)
		return
	}
	response := &protocol.LobbyListResponse{RequestId: req.GetRequestId()}
	for _, id := range ids {
		response.LobbyIds = append(response.LobbyIds, id)
	}
	if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_LobbyListResponse{LobbyListResponse: response}}); err != nil {
		log.Printf("session %d: lobby list response: %v", session.steamID, err)
	}
	for _, id := range ids {
		lobby, err := s.store.Lobby(id)
		if err != nil {
			continue
		}
		values, err := s.store.LobbyMetadata(id)
		if err != nil {
			continue
		}
		s.router.Deliver(session.steamID, &protocol.Frame{Payload: &protocol.Frame_Steam{
			Steam: &protocol.Common_Message{Messages: &protocol.Common_Message_Lobby{
				Lobby: lobbySnapshot(lobby, values, req.GetRequestId()),
			}},
		}})
	}
	// A deleted empty lobby closes the result set without touching a real room.
	s.router.Deliver(session.steamID, &protocol.Frame{Payload: &protocol.Frame_Steam{
		Steam: &protocol.Common_Message{Messages: &protocol.Common_Message_Lobby{
			Lobby: &protocol.Lobby{SearchRequestId: req.GetRequestId(), Deleted: true},
		}},
	}})
}

func cloneLobby(l *protocol.Lobby) *protocol.Lobby {
	copy := &protocol.Lobby{
		RoomId:          l.GetRoomId(),
		Owner:           l.GetOwner(),
		MemberLimit:     l.GetMemberLimit(),
		Type:            l.GetType(),
		Joinable:        l.GetJoinable(),
		Appid:           l.GetAppid(),
		Deleted:         l.GetDeleted(),
		TimeDeleted:     l.GetTimeDeleted(),
		SearchRequestId: l.GetSearchRequestId(),
		AssignRequestId: l.GetAssignRequestId(),
		Values:          make(map[string][]byte, len(l.GetValues())),
	}
	for k, v := range l.GetValues() {
		copy.Values[k] = append([]byte(nil), v...)
	}
	for _, m := range l.GetMembers() {
		member := &protocol.Lobby_Member{Id: m.GetId(), Values: make(map[string][]byte, len(m.GetValues()))}
		for k, v := range m.GetValues() {
			member.Values[k] = append([]byte(nil), v...)
		}
		copy.Members = append(copy.Members, member)
	}
	if game := l.GetGameserver(); game != nil {
		copy.Gameserver = &protocol.Lobby_Gameserver{
			Id: game.GetId(), Ip: game.GetIp(), Port: game.GetPort(), NumUpdate: game.GetNumUpdate(),
		}
	}
	return copy
}

func lobbySnapshot(l state.Lobby, values map[string][]byte, requestID uint64) *protocol.Lobby {
	p := &protocol.Lobby{
		RoomId:          l.LobbyID,
		Owner:           l.Owner,
		Appid:           l.Appid,
		MemberLimit:     l.MemberLimit,
		Type:            l.Type,
		Joinable:        l.Joinable,
		Values:          values,
		SearchRequestId: requestID,
	}
	for _, member := range l.Members {
		p.Members = append(p.Members, &protocol.Lobby_Member{Id: member})
	}
	return p
}

// stampSourceHint trusts the client's declared UDP port because the TCP remote port is ephemeral.
func stampSourceHint(remote net.Addr, msg *protocol.Common_Message) {
	declared := msg.SourcePort
	msg.SourceIp, msg.SourcePort = 0, 0
	tcp, ok := remote.(*net.TCPAddr)
	if !ok {
		return
	}
	ip := tcp.IP.To4()
	if ip == nil {
		return
	}
	msg.SourceIp = binary.BigEndian.Uint32(ip)
	if msg.SourceIp == 0 {
		return // a port hint without an IP is useless
	}
	if declared >= 1 && declared <= 65535 {
		msg.SourcePort = declared
		return
	}
	if tcp.Port > 0 && tcp.Port <= 65535 {
		msg.SourcePort = uint32(tcp.Port)
	}
}

// handleTicketRequest issues a SAPIE ticket to the authenticated session's
// own account. Every failure path replies with an empty ticket and number 0
// so the caller can never mistake a failed issuance for a usable ticket.
func (s *Server) handleTicketRequest(session *Session, req *protocol.TicketRequest) {
	fail := func(reason string) {
		response := &protocol.TicketResponse{}
		if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_TicketResponse{TicketResponse: response}}); err != nil {
			log.Printf("session %d: ticket failure response (%s): %v", session.steamID, reason, err)
		}
	}
	appid := req.GetAppid()
	if appid == 0 {
		log.Printf("session %d: ticket request without appid rejected", session.steamID)
		fail("missing appid")
		return
	}
	var nonce [32]byte
	if _, err := rand.Read(nonce[:]); err != nil {
		log.Printf("session %d: ticket nonce: %v", session.steamID, err)
		fail("nonce generation failed")
		return
	}
	number := session.ticketNumber + 1
	if err := s.store.IssueTicket(session.steamID, appid, number, nonce[:], time.Now().Add(ticketLifetime)); err != nil {
		log.Printf("session %d: store ticket: %v", session.steamID, err)
		fail("ticket storage failed")
		return
	}
	session.ticketNumber = number
	response := &protocol.TicketResponse{
		Ticket: state.TicketHash(session.steamID, appid, nonce[:]),
		Number: number,
	}
	if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_TicketResponse{TicketResponse: response}}); err != nil {
		log.Printf("session %d: ticket response: %v", session.steamID, err)
	}
}

// handleTicketValidate checks a presented ticket against server-side
// issuance records and consumes it on success. Any authenticated session may
// validate (the peer receiving the ticket), but the ticket must have been
// issued to the claimed SteamID for the claimed app and number.
func (s *Server) handleTicketValidate(session *Session, req *protocol.TicketValidateRequest) {
	if req == nil {
		return
	}
	valid, err := s.store.ValidateTicket(req.GetTicket(), req.GetSteamId(), req.GetAppid(), req.GetNumber())
	if err != nil {
		log.Printf("session %d: validate ticket for %d: %v", session.steamID, req.GetSteamId(), err)
	}
	if !valid {
		log.Printf("session %d: rejected ticket validation for steam %d app %d number %d",
			session.steamID, req.GetSteamId(), req.GetAppid(), req.GetNumber())
	}
	response := &protocol.TicketValidateResponse{
		Valid: valid, Number: req.GetNumber(), SteamId: req.GetSteamId(),
	}
	if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_TicketValidateResponse{TicketValidateResponse: response}}); err != nil {
		log.Printf("session %d: ticket validate response: %v", session.steamID, err)
	}
}

// handleTicketCancel revokes a ticket owned by the authenticated session.
// The claimed SteamID is never trusted: only tickets issued to the session's
// own account can be cancelled through this path.
func (s *Server) handleTicketCancel(session *Session, req *protocol.TicketCancel) {
	if req == nil {
		return
	}
	cancelled, err := s.store.CancelTicket(req.GetTicket(), session.steamID, req.GetAppid(), req.GetNumber())
	if err != nil {
		log.Printf("session %d: cancel ticket: %v", session.steamID, err)
		return
	}
	if cancelled {
		log.Printf("session %d: ticket %d for app %d cancelled", session.steamID, req.GetNumber(), req.GetAppid())
	}
}

func (s *Server) handleStatsGet(session *Session, req *protocol.StatsGet) {
	if req == nil {
		return
	}
	steamID := req.GetSteamId()
	if steamID == 0 {
		steamID = session.steamID
	}
	stats, err := s.store.StatsOf(steamID)
	if err != nil {
		log.Printf("session %d: stats for %d: %v", session.steamID, steamID, err)
		return
	}
	appid := req.GetAppid()
	owner := steamID == session.steamID
	names := map[string]bool{}
	for _, name := range req.GetNames() {
		names[name] = true
	}
	response := &protocol.StatsResponse{SteamId: steamID}
	for _, stat := range stats.Stats {
		if appid != 0 && stat.Appid != appid {
			continue
		}
		if len(names) > 0 && !names[stat.Name] {
			continue
		}
		response.Stats = append(response.Stats, &protocol.StatValue{Name: stat.Name, Value: stat.Value})
	}
	for _, a := range stats.Achievements {
		if appid != 0 && a.Appid != appid {
			continue
		}
		// Hidden definitions are private to the owner.
		if a.Hidden && !owner {
			continue
		}
		response.Achievements = append(response.Achievements, &protocol.AchievementState{
			Name: a.ID, Achieved: a.Achieved,
			UnlockTime: uint32(a.UnlockTime), UnlockTimeUnix: a.UnlockTime,
		})
	}
	if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_StatsResponse{StatsResponse: response}}); err != nil {
		log.Printf("session %d: stats response: %v", session.steamID, err)
	}
}

func (s *Server) handleStatsSet(session *Session, req *protocol.StatsSet) {
	if req == nil {
		return
	}
	// Every StatsSet is acknowledged; ok=false means nothing from the batch
	// was persisted, so the client must not report the upload as stored.
	ack := func(ok bool, reason string) {
		if session.conn == nil {
			return // handler-level tests drive handleStatsSet without a socket
		}
		response := &protocol.StatsSetResponse{Ok: ok, Error: reason}
		if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_StatsSetResponse{StatsSetResponse: response}}); err != nil {
			log.Printf("session %d: stats set response: %v", session.steamID, err)
		}
	}
	if len(req.GetAchievements()) > 0 {
		log.Printf("session %d: StatsSet achievement states rejected; use AchievementUnlock frames", session.steamID)
		ack(false, "achievements must be sent with AchievementUnlock frames")
		return
	}
	stats := make([]state.Stat, 0, len(req.GetStats()))
	for _, stat := range req.GetStats() {
		if stat == nil {
			ack(false, "nil stat entry")
			return
		}
		stats = append(stats, state.Stat{Name: stat.GetName(), Value: append([]byte(nil), stat.GetValue()...)})
	}
	if err := s.store.SetStats(session.steamID, req.GetAppid(), stats); err != nil {
		log.Printf("session %d: set stats for app %d: %v", session.steamID, req.GetAppid(), err)
		ack(false, err.Error())
		return
	}
	ack(true, "")
}

func (s *Server) handleAchievementUnlock(session *Session, unlock *protocol.AchievementUnlock) {
	if unlock == nil || unlock.GetDef().GetId() == "" {
		return
	}
	def := unlock.GetDef()
	stored, err := s.store.UnlockAchievement(session.steamID, state.Achievement{
		Appid: unlock.GetAppid(), ID: def.GetId(), DisplayName: def.GetDisplayName(),
		Description: def.GetDescription(), Hidden: def.GetHidden(), Icon: def.GetIcon(),
	})
	if err != nil {
		log.Printf("session %d: unlock achievement: %v", session.steamID, err)
		return
	}
	// Hidden definitions stay canonical in storage but are never pushed to
	// friends or lobby mates; the owner and admin still see them on query.
	if stored.Hidden {
		return
	}
	push := &protocol.Common_Message{
		SourceId: session.steamID,
		Messages: &protocol.Common_Message_AchievementUnlock{AchievementUnlock: &protocol.AchievementUnlock{
			SteamId: session.steamID, Appid: stored.Appid, UnlockTime: stored.UnlockTime,
			Def: &protocol.AchievementDef{
				Id: stored.ID, DisplayName: stored.DisplayName, Description: stored.Description,
				Hidden: stored.Hidden, Icon: stored.Icon,
			},
		}},
	}
	ids := map[uint64]struct{}{}
	friends, err := s.store.FriendsOf(session.steamID)
	if err != nil {
		log.Printf("session %d: unlock friends: %v", session.steamID, err)
	}
	for _, id := range friends {
		ids[id] = struct{}{}
	}
	lobbies, err := s.store.LobbiesOf(session.steamID)
	if err != nil {
		log.Printf("session %d: unlock lobbies: %v", session.steamID, err)
	}
	for _, lobbyID := range lobbies {
		members, err := s.store.LobbyMembers(lobbyID)
		if err != nil {
			log.Printf("session %d: unlock lobby %d members: %v", session.steamID, lobbyID, err)
			continue
		}
		for _, id := range members {
			ids[id] = struct{}{}
		}
	}
	for id := range ids {
		if id == session.steamID {
			continue
		}
		push.DestId = id
		s.router.Route(session.steamID, push)
	}
}

func (s *Server) sendLoginResult(session *Session, status protocol.LoginResponse_Status, id uint64, persona, token []byte, friends []*protocol.FriendSnapshot) {
	response := &protocol.LoginResponse{
		Status:       status,
		SteamId:      id,
		PersonaName:  persona,
		SessionToken: token,
		Friends:      friends,
	}
	if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_LoginResponse{LoginResponse: response}}); err != nil {
		log.Printf("session: login response: %v", err)
	}
}

func (s *Server) heartbeat(session *Session) {
	ticker := time.NewTicker(pingInterval)
	defer ticker.Stop()
	for {
		select {
		case <-session.done:
			return
		case <-ticker.C:
			if err := session.Send(&protocol.Frame{Payload: &protocol.Frame_Ping{Ping: true}}); err != nil {
				return
			}
		}
	}
}

func (s *Server) register(session *Session) {
	s.mu.Lock()
	defer s.mu.Unlock()
	if old, ok := s.peers[session.steamID]; ok {
		old.conn.Close()
	}
	s.peers[session.steamID] = session
}

func (s *Server) unregister(session *Session) {
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.peers[session.steamID] == session {
		delete(s.peers, session.steamID)
	}
}

func (s *Server) disconnect(session *Session) {
	s.unregister(session)
	if peer, ok := s.PeerFor(session.steamID); ok && peer != session {
		return // a newer session already pushed its own presence
	}
	if session.gameServerRegistered {
		if err := s.store.RemoveGameServer(session.steamID); err != nil && !errors.Is(err, sql.ErrNoRows) {
			log.Printf("session %d: remove game server advertisement: %v", session.steamID, err)
		}
	}
	ids, err := s.store.LobbiesOf(session.steamID)
	if err != nil {
		log.Printf("session %d: lobbies on disconnect: %v", session.steamID, err)
	}
	for _, id := range ids {
		lobby, err := s.store.Lobby(id)
		if err != nil {
			continue
		}
		wasOwner := lobby.Owner == session.steamID
		if err := s.store.LeaveLobby(id, session.steamID); err != nil {
			log.Printf("session %d: leave lobby %d: %v", session.steamID, id, err)
			continue
		}
		s.routeLobbyEvent(session.steamID, id, protocol.Lobby_Messages_LEAVE, 0)
		if !wasOwner {
			continue
		}
		if updated, err := s.store.Lobby(id); err == nil && updated.Owner != session.steamID {
			s.routeLobbyEvent(session.steamID, id, protocol.Lobby_Messages_CHANGE_OWNER, updated.Owner)
		}
	}
	s.pushPresence(session, false)
}

func (s *Server) routeLobbyEvent(from, lobbyID uint64, typ protocol.Lobby_Messages_Types, idata uint64) {
	s.router.Route(from, &protocol.Common_Message{
		Messages: &protocol.Common_Message_LobbyMessages{LobbyMessages: &protocol.Lobby_Messages{
			Id: lobbyID, Type: typ, Idata: idata,
		}},
	})
}

func looksLikeHTTP(head []byte) bool {
	return bytes.HasPrefix(head, []byte("GET ")) || bytes.HasPrefix(head, []byte("POST")) || bytes.HasPrefix(head, []byte("HEAD"))
}

func rejectHTTP(conn net.Conn) {
	body := "This port is SAPIE's binary game protocol, not HTTP. Open the web UI on port 8081 instead (see --ui-listen).\n"
	fmt.Fprintf(conn, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; charset=utf-8\r\nConnection: close\r\nContent-Length: %d\r\n\r\n%s", len(body), body)
	// Draining the unread request avoids a TCP reset that would discard the reply.
	conn.SetReadDeadline(time.Now().Add(100 * time.Millisecond))
	io.Copy(io.Discard, conn)
}

func hostFromAddr(addr net.Addr) string {
	host, _, err := net.SplitHostPort(addr.String())
	if err != nil {
		return addr.String()
	}
	return host
}
