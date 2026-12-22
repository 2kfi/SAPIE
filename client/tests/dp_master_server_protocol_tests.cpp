#include "dp_master_server_protocol.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
    int failures = 0;

    void check(const bool condition, const char* expression, const int line)
    {
        if (!condition)
        {
            ++failures;
            std::cerr << "FAIL line " << line << ": " << expression << '\n';
        }
    }

#define CHECK(expression) check((expression), #expression, __LINE__)
}

int main()
{
    using namespace dp_master_server_protocol;

    {
        const auto packet = heartbeat_packet();
        CHECK(packet.size() == 13);
        CHECK(packet.compare(0, 4, std::string("\xff\xff\xff\xff", 4)) == 0);
        CHECK(packet.compare(4, 9, "heartbeat") == 0);
    }

    {
        ServerInfo info;
        info.protocol = 1;
        info.product = "IW5";
        info.description = "Test Server";
        info.key_values = {
            {"clients", "2"},
            {"bots", "0"},
            {"gamename", "spoofed"},
        };

        const auto packet = info_response_packet(info, "abc123");
        CHECK(packet.compare(0, 4, std::string("\xff\xff\xff\xff", 4)) == 0);
        CHECK(packet.find("infoResponse ") == 4);
        CHECK(packet.find("\\gamename\\IW5") != std::string::npos);
        CHECK(packet.find("\\protocol\\1") != std::string::npos);
        CHECK(packet.find("\\clients\\2") != std::string::npos);
        CHECK(packet.find("\\bots\\0") != std::string::npos);
        CHECK(packet.find("\\hostname\\Test Server") != std::string::npos);
        CHECK(packet.find("\\challenge\\abc123") != std::string::npos);
        CHECK(packet.find("spoofed") == std::string::npos);
    }

    {
        ServerInfo info;
        info.product = "IW5\\Injected";
        info.description = "Name\nInjected";
        info.key_values = {{"custom\\key", "value\rnext"}};

        const auto packet = info_response_packet(info, "token");
        CHECK(packet.find("\\gamename\\IW5/Injected") != std::string::npos);
        CHECK(packet.find("\\hostname\\Name Injected") != std::string::npos);
        CHECK(packet.find("\\custom/key\\value next") != std::string::npos);
        CHECK(packet.find('\n') == std::string::npos);
        CHECK(packet.find('\r') == std::string::npos);
    }

    {
        const std::string wire = std::string("\xff\xff\xff\xff", 4) + "getinfo challenge-123";
        Packet packet;
        CHECK(parse_server_packet(wire.data(), static_cast<int>(wire.size()), packet));
        CHECK(packet.type == PacketType::getinfo);
        CHECK(packet.challenge == "challenge-123");
    }

    {
        std::string wire = std::string("\xff\xff\xff\xff", 4) + "getinfo\tdeadbeef\r\n";
        Packet packet;
        CHECK(parse_server_packet(wire.data(), static_cast<int>(wire.size()), packet));
        CHECK(packet.challenge == "deadbeef");
    }

    {
        std::string wire = std::string("\xff\xff\xff\xff", 4) + "getinfo deadbeef";
        wire.push_back('\0');
        wire += "padding";
        Packet packet;
        CHECK(parse_server_packet(wire.data(), static_cast<int>(wire.size()), packet));
        CHECK(packet.challenge == "deadbeef");
    }

    {
        const std::string prefix("\xff\xff\xff\xff", 4);
        const std::string malformed[] = {
            "heartbeat",
            "getinfo",
            "getinfo ",
            "getinfo one two",
            "getinfo bad\\slash",
            "getinfo\\bad",
            "getinfoXYZ one",
            "infoResponse \\gamename\\IW5",
        };

        std::string control_challenge = prefix + "getinfo token";
        control_challenge.push_back('\x01');
        Packet invalid_control;
        CHECK(!parse_server_packet(control_challenge.data(), static_cast<int>(control_challenge.size()), invalid_control));

        for (const auto& payload : malformed)
        {
            const auto wire = prefix + payload;
            Packet packet;
            CHECK(!parse_server_packet(wire.data(), static_cast<int>(wire.size()), packet));
            CHECK(packet.type == PacketType::unknown);
            CHECK(packet.challenge.empty());
        }

        Packet packet;
        CHECK(!parse_server_packet(nullptr, 0, packet));
        CHECK(!parse_server_packet("bad", 3, packet));
        CHECK(!parse_server_packet(prefix.data(), static_cast<int>(prefix.size()), packet));
    }

    if (failures == 0)
    {
        std::cout << "DP master-server protocol tests: all checks passed\n";
    }

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
