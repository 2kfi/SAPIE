#include <cassert>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>


struct SpecMethod {
    std::string name;
    std::string ret;
    std::string args;
    int argc = 0;
};

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b-a+1);
}

static std::string collapse_ws(const std::string& s) {
    std::string out; bool ws=false;
    for (char c: s) {
        if (std::isspace((unsigned char)c)) { ws=true; continue; }
        if (ws && !out.empty()) out.push_back(' ');
        ws=false; out.push_back(c);
    }
    return out;
}

static std::string normalize_type(std::string s) {
    s = collapse_ws(trim(s));
    // normalize pointer/ref spacing: "char *" -> "char*", "char * *" -> "char**"
    std::string out;
    for (size_t i=0;i<s.size();i++) {
        char c=s[i];
        if ((c=='*' || c=='&') && !out.empty() && out.back()==' ') out.pop_back();
        out.push_back(c);
        if ((c=='*' || c=='&') && i+1<s.size() && s[i+1]==' ') { /* skip space after */ }
    }
    // collapse spaces again
    out = collapse_ws(out);
    // remove space before , ) 
    std::string out2;
    for (size_t i=0;i<out.size();i++) {
        if (out[i]==' ' && i+1<out.size() && (out[i+1]==',' || out[i+1]==')')) continue;
        if (i>0 && out2.size() && (out2.back()=='(') && out[i]==' ') continue;
        out2.push_back(out[i]);
    }
    return out2;
}

static bool contains_unknown(const std::string& s) {
    return s.find("unknown") != std::string::npos || s.find("_unknown_fn") != std::string::npos;
}

static std::vector<std::string> split_args(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    int depth=0;
    for (char c: s) {
        if (c=='(') depth++;
        if (c==')') depth--;
        if (c==',' && depth==0) { out.push_back(trim(cur)); cur.clear(); }
        else cur.push_back(c);
    }
    cur = trim(cur);
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static std::string strip_param_name(const std::string& arg) {
    std::string a = normalize_type(arg);
    if (a.empty()) return a;
    if (a == "void") return a;
    // function pointer params: keep as-is (hard to strip name reliably)
    if (a.find("(*") != std::string::npos) {
        // remove name after ) if present e.g. void (*pFunc)() or void (*)()
        // find last ')'
        auto rp = a.rfind(')');
        if (rp != std::string::npos) {
            // if there is trailing identifier after the function pointer parens, keep signature
            // e.g. "void (*func)(...)" keep as "void (*)(...)"? no, better keep full normalized form
        }
        return a;
    }
    // if ends with ] (array) keep as-is
    // remove trailing identifier name
    // but don't remove if it's the only token (unnamed type-only arg)
    // find last space or * or &
    size_t last_space = std::string::npos;
    for (size_t i=0;i<a.size();i++) if (a[i]==' ') last_space=i;
    if (last_space == std::string::npos) {
        // no space: could be "int" (type only) or "int*" already normalized; keep
        return a;
    }
    std::string last = a.substr(last_space+1);
    // if last token looks like a plain identifier (param name), strip it
    bool ident = !last.empty();
    for (char c: last) if (!(std::isalnum((unsigned char)c) || c=='_')) { ident=false; break; }
    if (!ident) return a;
    // but avoid stripping when last token is actually the type (e.g. "unsigned int")
    // heuristic: known type keywords/names that can appear as last token of type
    static const char* type_words[] = {"int","char","short","long","float","double","void","bool","unsigned","signed","__int64","size_t","uint8","uint16","uint32","uint64","int8","int16","int32","int64",nullptr};
    for (const char** tw=type_words; *tw; ++tw) if (last == *tw) return a;
    // also if the prefix ends with * or & then last was probably name
    std::string prefix = trim(a.substr(0,last_space));
    if (prefix.empty()) return a;
    // if prefix is a known single-word type like "CSteamID" and last is lowercase name, strip
    // if prefix ends with * & or is multiword type, strip
    char pc = prefix.back();
    if (pc=='*' || pc=='&' || prefix.find(' ')!=std::string::npos || std::isupper((unsigned char)prefix[0]) || prefix.find("::")!=std::string::npos) {
        // but careful: "unsigned int" already handled
        return prefix;
    }
    // single word lowercase type? keep
    return a;
}

static std::string normalize_args(const std::string& args) {
    std::string a = trim(args);
    if (a.empty() || a=="void") return "";
    auto parts = split_args(a);
    std::string out;
    for (size_t i=0;i<parts.size();i++) {
        if (i) out += ",";
        out += strip_param_name(parts[i]);
    }
    return out;
}

static std::vector<SpecMethod> spec_methods(const std::string& p) {
    std::vector<SpecMethod> out;
    std::ifstream in(p);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        // format: idx|name|argc|ret|args
        std::vector<std::string> fields;
        std::string cur;
        for (size_t i=0;i<line.size();i++) {
            if (line[i]=='|') { fields.push_back(cur); cur.clear(); }
            else cur.push_back(line[i]);
        }
        fields.push_back(cur);
        if (fields.size() < 4) continue;
        SpecMethod m;
        m.name = trim(fields[1]);
        m.argc = std::atoi(trim(fields[2]).c_str());
        m.ret = trim(fields[3]);
        m.args = fields.size() > 4 ? trim(fields[4]) : "";
        out.push_back(m);
    }
    return out;
}

struct HeaderMethod {
    std::string name;
    std::string ret;
    std::string args;
};

static std::vector<HeaderMethod> header_methods(const std::string& p) {
    std::vector<HeaderMethod> out;
    std::ifstream in(p);
    std::string line;
    while (std::getline(in, line)) {
        auto pos = line.find("virtual ");
        if (pos == std::string::npos) continue;
        // Find the '(' that belongs to the method (skip macro parens like STEAM_PRIVATE_API(...)).
        size_t paren = std::string::npos;
        for (size_t i = pos + 8; i < line.size(); ++i) {
            if (line[i] != '(') continue;
            size_t end = i;
            while (end > 0 && (line[end-1] == ' ' || line[end-1] == '\t')) --end;
            size_t start = end;
            while (start > 0 && (std::isalnum((unsigned char)line[start-1]) || line[start-1]=='_' || line[start-1]=='~')) --start;
            std::string nm = line.substr(start, end-start);
            if (!nm.empty() && nm[0] != '~' && nm != "virtual") { paren = i; break; }
            // else it's a macro paren (e.g. STEAM_PRIVATE_API(...)) keep scanning
        }
        if (paren == std::string::npos) continue;
        // find matching ')' for method paren
        size_t rparen = std::string::npos;
        {
            int depth = 0;
            for (size_t i = paren; i < line.size(); ++i) {
                if (line[i] == '(') depth++;
                else if (line[i] == ')') { depth--; if (depth == 0) { rparen = i; break; } }
            }
        }
        if (rparen == std::string::npos || rparen < paren) continue;
        // name
        size_t end = paren;
        while (end > 0 && (line[end-1] == ' ' || line[end-1] == '\t')) --end;
        size_t start = end;
        while (start > 0 && (std::isalnum((unsigned char)line[start-1]) || line[start-1]=='_' || line[start-1]=='~')) --start;
        std::string name = line.substr(start, end-start);
        if (name.empty() || name[0]=='~') continue;
        // return type: between "virtual " and name
        std::string ret = trim(line.substr(pos + 8, start - (pos+8)));
        std::string args = line.substr(paren+1, rparen-paren-1);
        out.push_back({name, ret, args});
    }
    return out;
}

static void check(const std::string& root, const std::string& spec, const std::string& header) {
    auto sm = spec_methods(root + "/tools/skynet/specs/" + spec);
    auto hm = header_methods(root + "/client/sdk_includes/" + header);
    if (sm.empty()) { std::cerr << "empty spec: " << spec << std::endl; std::abort(); }
    if (sm.size() != hm.size()) {
        std::cerr << "COUNT MISMATCH " << spec << " spec=" << sm.size() << " header=" << hm.size() << std::endl;
        std::abort();
    }
    size_t unverified = 0;
    for (size_t i=0;i<sm.size();i++) {
        const auto& s = sm[i];
        const auto& h = hm[i];
        if (s.name != h.name) {
            std::cerr << "NAME MISMATCH " << spec << " slot " << i << " spec=" << s.name << " header=" << h.name << std::endl;
            std::abort();
        }
        if (contains_unknown(s.ret) || contains_unknown(s.args) || contains_unknown(s.name)) {
            std::cerr << "UNVERIFIED " << spec << " slot " << i << " " << s.name << " (unknown type/signature in spec)" << std::endl;
            ++unverified;
            continue;
        }
        std::string sr = normalize_type(s.ret);
        std::string hr = normalize_type(h.ret);
        if (sr != hr) {
            std::cerr << "RETURN MISMATCH " << spec << " slot " << i << " " << s.name << " spec='" << sr << "' header='" << hr << "'" << std::endl;
            std::abort();
        }
        auto sa = split_args(s.args.empty()?"":s.args);
        auto ha = split_args(trim(h.args));
        // normalize void
        if (sa.size()==1 && trim(sa[0])=="void") sa.clear();
        if (ha.size()==1 && trim(ha[0])=="void") ha.clear();
        if ((int)sa.size() != s.argc) {
            std::cerr << "SPEC ARGC MISMATCH " << spec << " slot " << i << " " << s.name << " argc=" << s.argc << " parsed=" << sa.size() << std::endl;
            std::abort();
        }
        if (sa.size() != ha.size()) {
            std::cerr << "ARG COUNT MISMATCH " << spec << " slot " << i << " " << s.name << " spec=" << sa.size() << " header=" << ha.size() << std::endl;
            std::abort();
        }
        for (size_t k=0;k<sa.size();k++) {
            std::string sat = strip_param_name(sa[k]);
            std::string hat = strip_param_name(ha[k]);
            if (sat != hat) {
                std::cerr << "ARG TYPE MISMATCH " << spec << " slot " << i << " " << s.name << " arg " << k << " spec='" << sat << "' header='" << hat << "' (raw spec='" << sa[k] << "' header='" << ha[k] << "')" << std::endl;
                std::abort();
            }
        }
    }
    if (unverified) {
        std::cout << "OK-WITH-UNVERIFIED " << spec << " (" << sm.size() << " methods, " << unverified << " unverified unknown-type slots)\n";
    } else {
        std::cout << "OK " << spec << " (" << sm.size() << " methods, signatures verified)\n";
    }
}

#ifndef SAPIE_SOURCE_ROOT
#define SAPIE_SOURCE_ROOT "."
#endif

int main(int argc, char** argv) {
    std::string root = (argc > 1) ? std::string(argv[1]) : std::string(SAPIE_SOURCE_ROOT);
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
