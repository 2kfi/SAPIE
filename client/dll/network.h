/* Copyright (C) 2019 Mr Goldberg
   This file is part of the Goldberg Emulator

   The Goldberg Emulator is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 3 of the License, or (at your option) any later version.

   The Goldberg Emulator is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#ifndef NETWORK_INCLUDE
#define NETWORK_INCLUDE

#include "base.h"
#include "sapie.pb.h"

#include <memory>

namespace sapie { class LoginResponse; }
class Settings;

inline bool protobuf_message_equal(const google::protobuf::MessageLite& msg_a,
                const google::protobuf::MessageLite& msg_b) {
  return (msg_a.GetTypeName() == msg_b.GetTypeName()) &&
      (msg_a.SerializeAsString() == msg_b.SerializeAsString());
}


#define DEFAULT_PORT 47584

#if defined(STEAM_WIN32)
typedef unsigned int sock_t;
#else
typedef int sock_t;
#endif

class Server_Connection;

struct IP_PORT {
    uint32 ip;
    uint16 port;
    bool operator <(const IP_PORT& other) const
    {
        return (ip < other.ip) || (ip == other.ip && port < other.port);
    }
};

// Server-stamped signaling hint (host byte order) to a wire-ready UDP endpoint.
// 0/0 means no usable hint; never fabricate an endpoint from it.
inline bool peer_endpoint_from_hint(uint32 source_ip, uint32 source_port, IP_PORT *out)
{
    if (!source_ip || !source_port) return false;
    out->ip = htonl(source_ip);
    out->port = htons(source_port);
    return true;
}

constexpr auto kPunchProbeInterval = std::chrono::milliseconds(250);
constexpr auto kPunchWindow = std::chrono::seconds(2);
constexpr auto kDirectConfirmWindow = std::chrono::seconds(2);

// A server hint is only a probe target. Inbound UDP makes it a candidate; inbound
// UDP DATA is the only proof that promotes it to the direct route.
struct Direct_Punch {
    IP_PORT hint{};       // network byte order, from the server-delivered endpoint report
    IP_PORT endpoint{};   // network byte order, observed on an actual inbound datagram
    bool has_hint = false;
    bool has_endpoint = false;
    bool data_confirmed = false;
    std::chrono::steady_clock::time_point started{};
    std::chrono::steady_clock::time_point next_probe{};
    std::chrono::steady_clock::time_point last_inbound_data{};
};

inline bool should_use_relay(const Direct_Punch *punch,
                             std::chrono::steady_clock::time_point now)
{
    if (!punch) return true;
    if (punch->data_confirmed) {
        return now - punch->last_inbound_data > kDirectConfirmWindow;
    }
    return !punch->has_endpoint || now - punch->started > kPunchWindow;
}

// Kept for the smoke harness: its direct flag already means DATA was confirmed.
inline bool should_use_relay(bool has_direct_endpoint,
                             std::chrono::steady_clock::time_point last_inbound_data,
                             std::chrono::steady_clock::time_point now)
{
    Direct_Punch punch;
    punch.has_endpoint = has_direct_endpoint;
    punch.data_confirmed = has_direct_endpoint;
    punch.last_inbound_data = last_inbound_data;
    return should_use_relay(&punch, now);
}

struct Network_Callback {
    void (*message_callback)(void *object, Common_Message *msg);
    void *object;
    CSteamID steam_id;
};

enum Callback_Ids {
    CALLBACK_ID_USER_STATUS,
    CALLBACK_ID_LOBBY,
    CALLBACK_ID_NETWORKING,
    CALLBACK_ID_GAMESERVER,
    CALLBACK_ID_FRIEND,
    CALLBACK_ID_AUTH_TICKET,
    CALLBACK_ID_FRIEND_MESSAGES,
    CALLBACK_ID_NETWORKING_SOCKETS,
    CALLBACK_ID_STEAM_MESSAGES,
    CALLBACK_ID_NETWORKING_MESSAGES,

    CALLBACK_IDS_MAX
};

struct Network_Callback_Container {
    std::vector<struct Network_Callback> callbacks;
};

struct TCP_Socket {
    sock_t sock = ~0;
    bool received_data = false;
    std::vector<char> recv_buffer;
    std::vector<char> send_buffer;
    std::chrono::high_resolution_clock::time_point last_heartbeat_sent, last_heartbeat_received;
};

struct Connection {
    struct TCP_Socket tcp_socket_outgoing, tcp_socket_incoming;
    bool connected = false;
    IP_PORT udp_ip_port;
    bool udp_pinged = false;
    IP_PORT tcp_ip_port;
    std::vector<CSteamID> ids;
    uint32 appid;
    std::chrono::high_resolution_clock::time_point last_received;
};

class Networking {
    bool enabled = false;
    std::chrono::high_resolution_clock::time_point last_run;
    sock_t udp_socket, tcp_socket;
    uint16 udp_port, tcp_port;
    uint32 own_ip;
    std::vector<struct Connection> connections;
    std::map<uint64_t, sapie::EndpointReport> peer_endpoints;
    std::map<uint64_t, Direct_Punch> punches;
    struct Connection *find_connection(CSteamID id, uint32 appid = 0);
    struct Connection *new_connection(CSteamID id, uint32 appid);

    void startPunch(uint64_t steam_id, const sapie::EndpointReport &report);
    void pumpPunching(std::chrono::steady_clock::time_point now);
    void noteInboundProbe(uint64_t steam_id, IP_PORT endpoint, std::chrono::steady_clock::time_point now);
    void noteInboundData(uint64_t steam_id, IP_PORT endpoint, std::chrono::steady_clock::time_point now);

    bool handle_announce(Common_Message *msg, IP_PORT ip_port);
    bool handle_low_level_udp(Common_Message *msg, IP_PORT ip_port);
    bool handle_tcp(Common_Message *msg, struct TCP_Socket &socket);
    void send_announce_broadcasts();

    std::vector<CSteamID> ids;
    uint32 appid;
    std::chrono::high_resolution_clock::time_point last_broadcast;
    std::vector<IP_PORT> custom_broadcasts;

    std::vector<struct TCP_Socket> accepted;
    mutable std::recursive_mutex mutex;

    struct Network_Callback_Container callbacks[CALLBACK_IDS_MAX];
    class SteamCallBacks *steam_callbacks;
    std::vector<Common_Message> local_send;
    std::unique_ptr<Server_Connection> server_connection;

    friend class Server_Connection;
    void replace_listen_id(CSteamID from, CSteamID to);

    bool add_id_connection(struct Connection *connection, CSteamID steam_id);
    void run_callbacks(Callback_Ids id, Common_Message *msg);
    void run_callback_user(CSteamID steam_id, bool online, uint32 appid);
    void do_callbacks_message(Common_Message *msg);
    void fire_achievement_callbacks(uint64 steam_id, const std::string &def_id);
    void fire_stats_callbacks(uint64 steam_id, int stored_result);

    // The user and game-server ticket managers share one Networking, so
    // ticket results broadcast to every registered handler; each manager
    // only acts on tickets it actually issued or is validating.
    struct Ticket_Handler {
        void *object;
        void (*ticket_response_cb)(void *object, uint32 number, const std::string &ticket);
        void (*ticket_validate_cb)(void *object, bool valid, uint64 steam_id, uint32 number);
        void (*ticket_tick_cb)(void *object);
    };
    std::vector<Ticket_Handler> ticket_handlers;
    void fire_ticket_response(uint32 number, const std::string &ticket);
    void fire_ticket_validate(bool valid, uint64 steam_id, uint32 number);
    void fire_ticket_tick();

    Common_Message create_announce(bool request);
public:
    //NOTE: for all functions ips/ports are passed/returned in host byte order
    //ex: 127.0.0.1 should be passed as 0x7F000001
    static std::set<IP_PORT> resolve_ip(std::string dns);
    Networking(CSteamID id, uint32 appid, uint16 port, std::set<IP_PORT> *custom_broadcasts, bool disable_sockets, class SteamCallBacks *steam_callbacks);
    ~Networking();
    void connect_to_server(Settings *settings);
    void addListenId(CSteamID id);
    void setAppID(uint32 appid);
    void Run();
    bool sendTo(Common_Message *msg, bool reliable, Connection *conn = NULL);
    bool sendToPeer(Common_Message *msg, IP_PORT endpoint);
    bool sendToAllIndividuals(Common_Message *msg, bool reliable);
    bool send_steam(Common_Message *msg, bool reliable, bool all = false);
    // Send a control message only over an authenticated SAPIE session; never fall back to peer broadcast.
    bool send_sapie_steam(Common_Message *msg);
    bool send_frame(const google::protobuf::MessageLite &message);
    bool sendToAll(Common_Message *msg, bool reliable);
    bool sendToIPPort(Common_Message *msg, uint32 ip, uint16 port, bool reliable);

    sapie::EndpointReport buildEndpointReport() const;
    void setPeerEndpoints(uint64_t steam_id, const sapie::EndpointReport &report);
    const sapie::EndpointReport *peerEndpoints(uint64_t steam_id) const;
    Direct_Punch punchState(uint64_t steam_id) const;

    bool setCallback(Callback_Ids id, CSteamID steam_id, void (*message_callback)(void *object, Common_Message *msg), void *object);
    // Ticket frames arrive outside Common_Message; the auth ticket manager
    // registers here to receive issuance/validation results and a Run tick.
    void setTicketCallbacks(void *object,
        void (*ticket_response_cb)(void *object, uint32 number, const std::string &ticket),
        void (*ticket_validate_cb)(void *object, bool valid, uint64 steam_id, uint32 number),
        void (*ticket_tick_cb)(void *object));
    bool sapie_connected() const;
    uint16 get_udp_port() const { return udp_port; } // host order, the port this client actually bound
    uint32 getIP(CSteamID id);
    uint32 getOwnIP();
};

class Server_Connection {
    class Settings *settings;
    class Networking *network;
    sock_t sock = -1;
    std::string recv_buffer;
    std::chrono::steady_clock::time_point last_send, last_receive, next_retry;
    double backoff_seconds = 1.0;
    bool logged_in = false;

    void schedule_retry();
    bool apply_login(const sapie::LoginResponse &response);
public:
    Server_Connection(class Settings *settings, class Networking *network);
    ~Server_Connection();
    bool connect_and_login();
    bool connected() const;
    bool send_frame(const google::protobuf::MessageLite &message);
    bool send_steam(Common_Message *msg);
    void pump();
};

#endif
