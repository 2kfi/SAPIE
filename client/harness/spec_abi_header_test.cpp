#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

static std::vector<std::string> spec_methods(const fs::path& p) {
    std::vector<std::string> out;
    std::ifstream in(p);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        // format: idx|name|argc|ret|args
        auto p1 = line.find('|');
        if (p1 == std::string::npos) continue;
        auto p2 = line.find('|', p1 + 1);
        if (p2 == std::string::npos) continue;
        out.push_back(line.substr(p1 + 1, p2 - (p1 + 1)));
    }
    return out;
}

static std::vector<std::string> header_methods(const fs::path& p) {
    std::vector<std::string> out;
    std::ifstream in(p);
    std::string line;
    while (std::getline(in, line)) {
        auto pos = line.find("virtual ");
        if (pos == std::string::npos) continue;
        // find method name: token before '('
        auto paren = line.find('(');
        if (paren == std::string::npos) continue;
        // walk back from paren to get name
        size_t end = paren;
        while (end > 0 && (line[end-1] == ' ' || line[end-1] == '\t')) --end;
        size_t start = end;
        while (start > 0 && (isalnum((unsigned char)line[start-1]) || line[start-1]=='_' || line[start-1]=='~')) --start;
        std::string name = line.substr(start, end-start);
        if (name.empty()) continue;
        // skip destructor
        if (name[0] == '~') continue;
        out.push_back(name);
    }
    return out;
}

static void check(const fs::path& root, const std::string& spec, const std::string& header) {
    auto sm = spec_methods(root / "tools/skynet/specs" / spec);
    auto hm = header_methods(root / "client/sdk_includes" / header);
    if (sm.empty()) { std::cerr << "empty spec: " << spec << std::endl; std::abort(); }
    if (sm != hm) {
        std::cerr << "MISMATCH " << spec << " vs " << header << "\n";
        std::cerr << " spec count=" << sm.size() << " header count=" << hm.size() << "\n";
        size_t n = sm.size() < hm.size() ? sm.size() : hm.size();
        for (size_t i=0;i<n;i++) {
            if (sm[i] != hm[i]) {
                std::cerr << "  at " << i << " spec=" << sm[i] << " header=" << hm[i] << "\n";
                break;
            }
        }
        std::abort();
    }
    std::cout << "OK " << spec << " (" << sm.size() << " methods)\n";
}

int main() {
    fs::path root = SAPIE_SOURCE_ROOT;
    // SteamClient
    check(root, "SteamClient001.txt", "isteamclient001.h");
    check(root, "SteamClient002.txt", "isteamclient002.h");
    check(root, "SteamClient003.txt", "isteamclient003.h");
    check(root, "SteamClient004.txt", "isteamclient004.h");
    check(root, "SteamClient005.txt", "isteamclient005.h");
    check(root, "SteamClient006.txt", "isteamclient006.h");
    check(root, "SteamClient021.txt", "isteamclient021.h");
    check(root, "SteamClient022.txt", "isteamclient022.h");
    check(root, "SteamClient023.txt", "isteamclient023.h");
    // SteamUser
    check(root, "SteamUser001.txt", "isteamuser001.h");
    check(root, "SteamUser002.txt", "isteamuser002.h");
    check(root, "SteamUser004.txt", "isteamuser004.h");
    check(root, "SteamUser005.txt", "isteamuser005.h");
    check(root, "SteamUser006.txt", "isteamuser006.h");
    check(root, "SteamUser007.txt", "isteamuser007.h");
    check(root, "SteamUser008.txt", "isteamuser008.h");
    // GameServer
    check(root, "SteamGameServer001.txt", "isteamgameserver001.h");
    check(root, "SteamGameServer002.txt", "isteamgameserver002.h");
    check(root, "SteamGameServer003.txt", "isteamgameserver003.h");
    // Friends
    check(root, "SteamFriends001.txt", "isteamfriends001.h");
    check(root, "SteamFriends002.txt", "isteamfriends002.h");
    check(root, "SteamFriends018.txt", "isteamfriends018.h");
    // Others
    check(root, "STEAMUSERSTATS_INTERFACE_VERSION013.txt", "isteamuserstats013.h");
    check(root, "SteamUtils011.txt", "isteamutils011.h");
    check(root, "SteamMatchMakingServers003.txt", "isteammatchmakingservers003.h");
    check(root, "SteamNetworkingSockets010.txt", "isteamnetworkingsockets010.h");
    check(root, "SteamNetworkingSockets013.txt", "isteamnetworkingsockets013.h");
    check(root, "STEAMAPPS_INTERFACE_VERSION009.txt", "isteamapps009.h");
    check(root, "STEAMUGC_INTERFACE_VERSION011.txt", "isteamugc011.h");
    check(root, "STEAMUGC_INTERFACE_VERSION018.txt", "isteamugc018.h");
    check(root, "STEAMUGC_INTERFACE_VERSION019.txt", "isteamugc019.h");
    check(root, "STEAMUGC_INTERFACE_VERSION020.txt", "isteamugc020.h");
    check(root, "STEAMUGC_INTERFACE_VERSION021.txt", "isteamugc021.h");
    check(root, "STEAMREMOTEPLAY_INTERFACE_VERSION002.txt", "isteamremoteplay002.h");
    check(root, "STEAMREMOTEPLAY_INTERFACE_VERSION003.txt", "isteamremoteplay003.h");
    check(root, "STEAMREMOTEPLAY_INTERFACE_VERSION004.txt", "isteamremoteplay004.h");
    check(root, "STEAMTIMELINE_INTERFACE_V001.txt", "isteamtimeline001.h");
    check(root, "STEAMTIMELINE_INTERFACE_V002.txt", "isteamtimeline002.h");
    check(root, "STEAMTIMELINE_INTERFACE_V003.txt", "isteamtimeline003.h");
    check(root, "STEAMTIMELINE_INTERFACE_V004.txt", "isteamtimeline004.h");
    return 0;
}
