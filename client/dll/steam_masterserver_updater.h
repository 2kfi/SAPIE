/* Copyright (C) 2019 Mr Goldberg
   This file is part of the Goldberg Emulator

   The Goldberg Emulator is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public License
   as published by the Free Software Foundation; either version 3 of
   the License, or (at your option) any later version.

   The Goldberg Emulator is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#pragma once

#include "base.h"
#include "dp_master_server_protocol.h"

#include <cstdlib>
#include <cstring>

class Steam_Masterserver_Updater :
public ISteamMasterServerUpdater
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
    class RunEveryRunCB *run_every_runcb;

    struct Master_Server
    {
        std::string address;
        uint32 ip = 0; // host byte order, as required by ISteamMasterServerUpdater
        uint16 port = 0;
        std::chrono::steady_clock::time_point last_packet_sent{};
        bool has_sent_packet = false;
        bool registered = false;
    };

    struct Outgoing_Packet
    {
        std::string data;
        uint32 ip = 0;
        uint16 port = 0;
        bool heartbeat = false;
    };

    std::vector<Master_Server> master_servers;
    std::vector<Outgoing_Packet> outgoing_packets;
    dp_master_server_protocol::ServerInfo server_info;
    int heartbeat_interval = 30;
    bool active = false;
    bool restart_requested = false;

    static bool split_address(
        const std::string& address,
        std::string& normalized_address,
        uint32& ip,
        uint16& port)
    {
        if (address.empty())
        {
            return false;
        }

        const auto separator = address.rfind(':');
        const std::string host = separator == std::string::npos
            ? address
            : address.substr(0, separator);

        if (host.empty())
        {
            return false;
        }

        unsigned long parsed_port = dp_master_server_protocol::DEFAULT_MASTER_SERVER_PORT;
        if (separator != std::string::npos)
        {
            const std::string port_text = address.substr(separator + 1);
            if (port_text.empty())
            {
                return false;
            }

            for (const char c : port_text)
            {
                if (c < '0' || c > '9')
                {
                    return false;
                }
            }

            char* end = nullptr;
            parsed_port = std::strtoul(port_text.c_str(), &end, 10);
            if (!end || *end != '\0' || parsed_port < 1 || parsed_port > 65535)
            {
                return false;
            }
        }

        addrinfo hints{};
        hints.ai_family = AF_INET; // DPMS currently listens on IPv4.
        hints.ai_socktype = SOCK_DGRAM;

        addrinfo* result = nullptr;
        if (getaddrinfo(host.c_str(), nullptr, &hints, &result) != 0 || !result)
        {
            if (result)
            {
                freeaddrinfo(result);
            }
            return false;
        }

        bool resolved = false;
        for (addrinfo* current = result; current; current = current->ai_next)
        {
            if (current->ai_family != AF_INET || !current->ai_addr)
            {
                continue;
            }

            const auto* endpoint = reinterpret_cast<const sockaddr_in*>(current->ai_addr);
            ip = ntohl(endpoint->sin_addr.s_addr);
            resolved = true;
            break;
        }

        freeaddrinfo(result);
        if (!resolved)
        {
            return false;
        }

        port = static_cast<uint16>(parsed_port);
        normalized_address = host + ":" + std::to_string(parsed_port);
        return true;
    }

    void force_heartbeat_unlocked()
    {
        outgoing_packets.clear();
        for (auto& master : master_servers)
        {
            master.has_sent_packet = false;
            master.registered = false;
            master.last_packet_sent = {};
        }
    }

public:
    static void steam_callback(void *object, Common_Message *msg)
    {
        PRINT_DEBUG("steam_masterserverupdater_callback\n");

        Steam_Masterserver_Updater *steam_masterserverupdater = (Steam_Masterserver_Updater *)object;
        steam_masterserverupdater->Callback(msg);
    }

    static void steam_run_every_runcb(void *object)
    {
        PRINT_DEBUG("steam_masterserverupdater_run_every_runcb\n");

        Steam_Masterserver_Updater *steam_masterserverupdater = (Steam_Masterserver_Updater *)object;
        steam_masterserverupdater->RunCallbacks();
    }

    Steam_Masterserver_Updater(
        class Settings *settings,
        class Networking *network,
        class SteamCallResults *callback_results,
        class SteamCallBacks *callbacks,
        class RunEveryRunCB *run_every_runcb)
    {
        this->settings = settings;
        this->network = network;
        this->run_every_runcb = run_every_runcb;
        this->network->setCallback(CALLBACK_ID_USER_STATUS, settings->get_local_steam_id(), &Steam_Masterserver_Updater::steam_callback, this);
        this->run_every_runcb->add(&Steam_Masterserver_Updater::steam_run_every_runcb, this);

        this->callback_results = callback_results;
        this->callbacks = callbacks;
    }

    ~Steam_Masterserver_Updater()
    {
        // TODO: remove the network callback when Networking exposes callback removal.
        this->run_every_runcb->remove(&Steam_Masterserver_Updater::steam_run_every_runcb, this);
    }

    // The game server controls whether registration traffic is active.
    void SetActive(bool bActive) override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        if (bActive && !active)
        {
            force_heartbeat_unlocked();
        }

        active = bActive;
        if (!active)
        {
            outgoing_packets.clear();
        }
    }

    void SetHeartbeatInterval(int iHeartbeatInterval) override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        heartbeat_interval = iHeartbeatInterval > 0 ? iHeartbeatInterval : 30;
    }

    // Called by the game after it receives a packet on its shared UDP socket.
    // Source address and port are in host byte order.
    bool HandleIncomingPacket(const void *pData, int cbData, uint32 srcIP, uint16 srcPort) override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);

        dp_master_server_protocol::Packet packet;
        if (!dp_master_server_protocol::parse_server_packet(pData, cbData, packet) ||
            packet.type != dp_master_server_protocol::PacketType::getinfo)
        {
            return false;
        }

        auto master = std::find_if(master_servers.begin(), master_servers.end(),
            [srcIP, srcPort](const Master_Server& entry)
            {
                return entry.ip == srcIP && entry.port == srcPort;
            });

        if (master == master_servers.end())
        {
            return false;
        }

        Outgoing_Packet response;
        response.data = dp_master_server_protocol::info_response_packet(server_info, packet.challenge);
        response.ip = master->ip;
        response.port = master->port;
        response.heartbeat = false;
        outgoing_packets.push_back(std::move(response));
        return true;
    }

    // The game sends every packet returned here using its shared UDP socket.
    int GetNextOutgoingPacket(void *pOut, int cbMaxOut, uint32 *pNetAdr, uint16 *pPort) override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);

        if (!active || !pOut || cbMaxOut <= 0)
        {
            return 0;
        }

        if (outgoing_packets.empty())
        {
            const auto now = std::chrono::steady_clock::now();
            const auto interval = std::chrono::seconds(heartbeat_interval);

            for (const auto& master : master_servers)
            {
                if (master.has_sent_packet && now - master.last_packet_sent < interval)
                {
                    continue;
                }

                Outgoing_Packet heartbeat;
                heartbeat.data = dp_master_server_protocol::heartbeat_packet();
                heartbeat.ip = master.ip;
                heartbeat.port = master.port;
                heartbeat.heartbeat = true;
                outgoing_packets.push_back(std::move(heartbeat));
                break;
            }
        }

        if (outgoing_packets.empty())
        {
            return 0;
        }

        const Outgoing_Packet& packet = outgoing_packets.front();
        if (packet.data.size() > static_cast<std::size_t>(cbMaxOut))
        {
            return 0;
        }

        std::memcpy(pOut, packet.data.data(), packet.data.size());
        if (pNetAdr)
        {
            *pNetAdr = packet.ip;
        }
        if (pPort)
        {
            *pPort = packet.port;
        }

        const auto sent_at = std::chrono::steady_clock::now();
        auto master = std::find_if(master_servers.begin(), master_servers.end(),
            [&packet](const Master_Server& entry)
            {
                return entry.ip == packet.ip && entry.port == packet.port;
            });

        if (master != master_servers.end())
        {
            master->last_packet_sent = sent_at;
            master->has_sent_packet = true;
            master->registered = !packet.heartbeat;
        }

        const int sent_size = static_cast<int>(packet.data.size());
        outgoing_packets.erase(outgoing_packets.begin());
        return sent_size;
    }

    void SetBasicServerData(
        unsigned short nProtocolVersion,
        bool bDedicatedServer,
        const char *pRegionName,
        const char *pProductName,
        unsigned short nMaxReportedClients,
        bool bPasswordProtected,
        const char *pGameDescription) override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        server_info.protocol = nProtocolVersion;
        server_info.product = pProductName ? pProductName : "";
        server_info.description = pGameDescription ? pGameDescription : "";

        // Preserve the standard metadata for other DP protocol consumers. DPMS
        // itself currently filters by product/protocol and stores the remaining
        // info-string fields for query responses.
        SetKeyValue("dedicated", bDedicatedServer ? "1" : "0");
        SetKeyValue("region", pRegionName ? pRegionName : "");
        SetKeyValue("maxclients", std::to_string(nMaxReportedClients).c_str());
        SetKeyValue("password", bPasswordProtected ? "1" : "0");
    }

    void ClearAllKeyValues() override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        server_info.key_values.clear();
    }

    void SetKeyValue(const char *pKey, const char *pValue) override
    {
        if (!pKey || !pValue || !pKey[0])
        {
            return;
        }

        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        const std::string key = pKey;
        const std::string value = pValue;

        auto current = std::find_if(server_info.key_values.begin(), server_info.key_values.end(),
            [&key](const std::pair<std::string, std::string>& entry)
            {
                return entry.first == key;
            });

        if (current == server_info.key_values.end())
        {
            server_info.key_values.emplace_back(key, value);
        }
        else
        {
            current->second = value;
        }
    }

    // DPMS expires silent entries; it has no shutdown command in this protocol.
    void NotifyShutdown() override
    {
        SetActive(false);
    }

    bool WasRestartRequested() override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        const bool result = restart_requested;
        restart_requested = false;
        return result;
    }

    void ForceHeartbeat() override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        force_heartbeat_unlocked();
    }

    bool AddMasterServer(const char *pServerAddress) override
    {
        if (!pServerAddress || !pServerAddress[0])
        {
            return false;
        }

        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        std::string normalized_address;
        uint32 ip = 0;
        uint16 port = 0;
        if (!split_address(pServerAddress, normalized_address, ip, port))
        {
            return false;
        }

        auto existing = std::find_if(master_servers.begin(), master_servers.end(),
            [ip, port](const Master_Server& entry)
            {
                return entry.ip == ip && entry.port == port;
            });

        if (existing != master_servers.end())
        {
            return true;
        }

        Master_Server master;
        master.address = std::move(normalized_address);
        master.ip = ip;
        master.port = port;
        master_servers.push_back(std::move(master));
        return true;
    }

    bool RemoveMasterServer(const char *pServerAddress) override
    {
        if (!pServerAddress || !pServerAddress[0])
        {
            return false;
        }

        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        std::string normalized_address;
        uint32 ip = 0;
        uint16 port = 0;
        if (!split_address(pServerAddress, normalized_address, ip, port))
        {
            return false;
        }

        auto existing = std::find_if(master_servers.begin(), master_servers.end(),
            [ip, port](const Master_Server& entry)
            {
                return entry.ip == ip && entry.port == port;
            });

        if (existing == master_servers.end())
        {
            return false;
        }

        outgoing_packets.erase(
            std::remove_if(outgoing_packets.begin(), outgoing_packets.end(),
                [ip, port](const Outgoing_Packet& packet)
                {
                    return packet.ip == ip && packet.port == port;
                }),
            outgoing_packets.end());

        master_servers.erase(existing);
        return true;
    }

    int GetNumMasterServers() override
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        return static_cast<int>(master_servers.size());
    }

    // Returns the number of bytes written, including the terminating NUL.
    int GetMasterServerAddress(int iServer, char *pOut, int outBufferSize) override
    {
        if (!pOut || outBufferSize <= 0)
        {
            return 0;
        }

        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        if (iServer < 0 || iServer >= static_cast<int>(master_servers.size()))
        {
            return 0;
        }

        const std::string& address = master_servers[static_cast<std::size_t>(iServer)].address;
        const int required = static_cast<int>(address.size()) + 1;
        if (required > outBufferSize)
        {
            return 0;
        }

        std::memcpy(pOut, address.c_str(), static_cast<std::size_t>(required));
        return required;
    }

    void RunCallbacks()
    {
    }

    void Callback(Common_Message *msg)
    {
        (void)msg;
    }
};
