#include <cassert>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <utility>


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
    // Default argument values do not change the declared ABI parameter type.
    const size_t default_value = a.find('=');
    if (default_value != std::string::npos) a = trim(a.substr(0, default_value));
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
    if (last_space != std::string::npos) {
        // Also handle a named pointer parameter whose identifier is attached
        // to the final token while an earlier qualifier supplies whitespace:
        // "const char*pstrName" -> "const char*".
        const std::string tail = a.substr(last_space + 1);
        const size_t declarator = tail.find_last_of("*&");
        if (declarator != std::string::npos && declarator + 1 < tail.size()) {
            const std::string attached_name = tail.substr(declarator + 1);
            bool identifier = !attached_name.empty() &&
                attached_name != "const" &&
                attached_name != "volatile" &&
                attached_name != "restrict" &&
                attached_name != "__restrict";
            for (char c : attached_name) {
                if (!(std::isalnum((unsigned char)c) || c == '_')) {
                    identifier = false;
                    break;
                }
            }
            if (identifier && declarator > 0) {
                return trim(a.substr(0, last_space + 1) + tail.substr(0, declarator + 1));
            }
        }
    }
    if (last_space == std::string::npos) {
        // SDK declarations may attach a parameter name directly to a pointer
        // or reference type (e.g. "const char *pstrName"). Normalize that to
        // the same ABI type as a spaced spec argument ("const char* pstrName").
        const size_t declarator = a.find_last_of("*&");
        if (declarator != std::string::npos && declarator + 1 < a.size()) {
            const std::string attached_name = a.substr(declarator + 1);
            bool identifier = !attached_name.empty() &&
                attached_name != "const" &&
                attached_name != "volatile" &&
                attached_name != "restrict" &&
                attached_name != "__restrict";
            for (char c : attached_name) {
                if (!(std::isalnum((unsigned char)c) || c == '_')) {
                    identifier = false;
                    break;
                }
            }
            if (identifier && declarator > 0) {
                return trim(a.substr(0, declarator + 1));
            }
        }
        // No trailing declarator name: "int", "int*", etc. are type-only.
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
        if (fields.size() != 5) {
            std::cerr << "malformed spec row in " << p << ": " << line << std::endl;
            std::abort();
        }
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

static std::string extract_class_body(const std::string& content, const std::string& class_name) {
    const std::string needle = "class " + class_name;
    size_t search = 0;
    while (true) {
        size_t pos = content.find(needle, search);
        if (pos == std::string::npos) return "";
        size_t after = pos + needle.size();
        if (after < content.size() &&
            (std::isalnum((unsigned char)content[after]) || content[after] == '_')) {
            search = after;
            continue;
        }
        size_t open = content.find('{', after);
        size_t semicolon = content.find(';', after);
        if (open == std::string::npos || (semicolon != std::string::npos && semicolon < open)) {
            search = after;
            continue; // forward declaration; find the actual class body
        }
        int depth = 0;
        for (size_t i = open; i < content.size(); ++i) {
            if (content[i] == '{') ++depth;
            else if (content[i] == '}' && --depth == 0) {
                return content.substr(open + 1, i - open - 1);
            }
        }
        return "";
    }
}

static std::string strip_sdk_parameter_annotations(const std::string& args) {
    std::string out;
    for (size_t i = 0; i < args.size();) {
        // Inline SDK comments can contain commas, which are not ABI
        // parameters. Remove complete C-style comments before splitting args.
        if (args.compare(i, 2, "/*") == 0) {
            const size_t close = args.find("*/", i + 2);
            if (close == std::string::npos) {
                std::cerr << "unterminated SDK parameter comment: " << args << std::endl;
                std::abort();
            }
            out += " ";
            i = close + 2;
            continue;
        }
        const bool boundary = i == 0 ||
            !(std::isalnum((unsigned char)args[i - 1]) || args[i - 1] == '_');
        if (boundary && args.compare(i, 6, "STEAM_") == 0) {
            size_t name_end = i + 6;
            while (name_end < args.size() &&
                   (std::isalnum((unsigned char)args[name_end]) || args[name_end] == '_')) {
                ++name_end;
            }
            size_t open = name_end;
            while (open < args.size() && std::isspace((unsigned char)args[open])) ++open;
            if (open < args.size() && args[open] == '(') {
                int depth = 0;
                size_t close = open;
                for (; close < args.size(); ++close) {
                    if (args[close] == '(') ++depth;
                    else if (args[close] == ')' && --depth == 0) break;
                }
                if (close == args.size()) {
                    std::cerr << "unterminated Steamworks parameter annotation: " << args << std::endl;
                    std::abort();
                }
                out += " ";
                i = close + 1;
                continue;
            }
        }
        out += args[i++];
    }
    return out;
}

class PreprocessorExpression {
public:
    PreprocessorExpression(const std::string& expression,
                           const std::map<std::string, long long>& macros)
        : macros_(macros) {
        const std::regex token_pattern(
            R"(\s*(defined|[A-Za-z_][A-Za-z0-9_]*|0[xX][0-9A-Fa-f]+|[0-9]+|&&|\|\||==|!=|!|\(|\)))");
        size_t consumed = 0;
        for (std::sregex_iterator it(expression.begin(), expression.end(), token_pattern), end;
             it != end; ++it) {
            const auto match = *it;
            if (static_cast<size_t>(match.position()) != consumed) {
                fail("unsupported token in preprocessor expression: " +
                     expression.substr(consumed, static_cast<size_t>(match.position()) - consumed));
            }
            tokens_.push_back(match[1].str());
            consumed += static_cast<size_t>(match.length());
        }
        if (consumed < expression.size() &&
            expression.find_first_not_of(" \t\r\n", consumed) != std::string::npos) {
            fail("unsupported trailing preprocessor expression: " + expression.substr(consumed));
        }
    }

    bool evaluate() {
        const long long value = parse_or();
        if (position_ != tokens_.size()) {
            fail("unexpected token in preprocessor expression: " + tokens_[position_]);
        }
        return value != 0;
    }

private:
    const std::map<std::string, long long>& macros_;
    std::vector<std::string> tokens_;
    size_t position_ = 0;

    [[noreturn]] static void fail(const std::string& message) {
        std::cerr << "ABI preprocessor failure: " << message << std::endl;
        std::abort();
    }

    bool accept(const std::string& token) {
        if (position_ < tokens_.size() && tokens_[position_] == token) {
            ++position_;
            return true;
        }
        return false;
    }

    long long parse_or() {
        long long value = parse_and();
        while (accept("||")) {
            const long long rhs = parse_and();
            value = (value != 0 || rhs != 0) ? 1 : 0;
        }
        return value;
    }

    long long parse_and() {
        long long value = parse_equality();
        while (accept("&&")) {
            const long long rhs = parse_equality();
            value = (value != 0 && rhs != 0) ? 1 : 0;
        }
        return value;
    }

    long long parse_equality() {
        long long value = parse_unary();
        while (position_ < tokens_.size() &&
               (tokens_[position_] == "==" || tokens_[position_] == "!=")) {
            const std::string op = tokens_[position_++];
            const long long rhs = parse_unary();
            value = (op == "==" ? value == rhs : value != rhs) ? 1 : 0;
        }
        return value;
    }

    long long parse_unary() {
        if (accept("!")) return parse_unary() == 0 ? 1 : 0;
        return parse_primary();
    }

    long long parse_primary() {
        if (accept("(")) {
            const long long value = parse_or();
            if (!accept(")")) fail("unclosed parenthesis in preprocessor expression");
            return value;
        }
        if (accept("defined")) {
            const bool parenthesized = accept("(");
            if (position_ >= tokens_.size()) fail("missing identifier after defined");
            const std::string name = tokens_[position_++];
            if (!std::regex_match(name, std::regex(R"([A-Za-z_][A-Za-z0-9_]*)"))) {
                fail("invalid identifier after defined: " + name);
            }
            if (parenthesized && !accept(")")) fail("missing ')' after defined(identifier)");
            return macros_.count(name) ? 1 : 0;
        }
        if (position_ >= tokens_.size()) fail("unexpected end of preprocessor expression");
        const std::string token = tokens_[position_++];
        if (!token.empty() && std::isdigit(static_cast<unsigned char>(token[0]))) {
            try {
                return std::stoll(token, nullptr, 0);
            } catch (...) {
                fail("invalid integer in preprocessor expression: " + token);
            }
        }
        if (std::regex_match(token, std::regex(R"([A-Za-z_][A-Za-z0-9_]*)"))) {
            const auto it = macros_.find(token);
            return it == macros_.end() ? 0 : it->second;
        }
        fail("unexpected token in preprocessor expression: " + token);
    }
};

static std::string preprocess_sdk_header(const std::string& content) {
    std::map<std::string, long long> macros;
#ifdef _WIN32
    macros["_WIN32"] = 1;
#endif
#ifdef _WIN64
    macros["_WIN64"] = 1;
#endif
#ifdef __linux__
    macros["__linux__"] = 1;
#endif
#ifdef __unix__
    macros["__unix__"] = 1;
#endif
#ifdef __x86_64__
    macros["__x86_64__"] = 1;
#endif
#ifdef __aarch64__
    macros["__aarch64__"] = 1;
#endif
#ifdef __cplusplus
    macros["__cplusplus"] = __cplusplus;
#endif

    struct ConditionalFrame {
        bool parent_active;
        bool branch_taken;
        bool active;
        bool saw_else;
    };
    std::vector<ConditionalFrame> stack;
    bool active = true;
    std::istringstream input(content);
    std::ostringstream output;
    std::string line;
    size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        const std::string trimmed = trim(line);
        if (!trimmed.empty() && trimmed[0] == '#') {
            size_t pos = 1;
            while (pos < trimmed.size() && std::isspace((unsigned char)trimmed[pos])) ++pos;
            size_t end = pos;
            while (end < trimmed.size() &&
                   (std::isalnum((unsigned char)trimmed[end]) || trimmed[end] == '_')) ++end;
            const std::string directive = trimmed.substr(pos, end - pos);
            std::string argument = trim(trimmed.substr(end));

            if (directive == "if" || directive == "ifdef" || directive == "ifndef") {
                bool condition = false;
                if (active) {
                    if (directive == "ifdef" || directive == "ifndef") {
                        const std::string name = trim(argument);
                        if (!std::regex_match(name, std::regex(R"([A-Za-z_][A-Za-z0-9_]*)"))) {
                            std::cerr << "invalid #" << directive << " at SDK header line "
                                      << line_number << ": " << line << std::endl;
                            std::abort();
                        }
                        condition = macros.count(name) != 0;
                        if (directive == "ifndef") condition = !condition;
                    } else {
                        condition = PreprocessorExpression(argument, macros).evaluate();
                    }
                }
                stack.push_back({active, condition, active && condition, false});
                active = stack.back().active;
                continue;
            }
            if (directive == "elif") {
                if (stack.empty() || stack.back().saw_else) {
                    std::cerr << "misplaced #elif at SDK header line " << line_number << std::endl;
                    std::abort();
                }
                auto& frame = stack.back();
                const bool condition = frame.parent_active && !frame.branch_taken
                    ? PreprocessorExpression(argument, macros).evaluate() : false;
                frame.active = frame.parent_active && !frame.branch_taken && condition;
                frame.branch_taken = frame.branch_taken || condition;
                active = frame.active;
                continue;
            }
            if (directive == "else") {
                if (stack.empty() || stack.back().saw_else) {
                    std::cerr << "misplaced #else at SDK header line " << line_number << std::endl;
                    std::abort();
                }
                auto& frame = stack.back();
                frame.saw_else = true;
                frame.active = frame.parent_active && !frame.branch_taken;
                frame.branch_taken = true;
                active = frame.active;
                continue;
            }
            if (directive == "endif") {
                if (stack.empty()) {
                    std::cerr << "unmatched #endif at SDK header line " << line_number << std::endl;
                    std::abort();
                }
                const bool parent_active = stack.back().parent_active;
                stack.pop_back();
                active = parent_active;
                continue;
            }
            if (!active) continue;
            if (directive == "define") {
                size_t name_end = 0;
                while (name_end < argument.size() &&
                       (std::isalnum((unsigned char)argument[name_end]) || argument[name_end] == '_')) {
                    ++name_end;
                }
                if (name_end == 0) {
                    std::cerr << "malformed #define at SDK header line " << line_number << std::endl;
                    std::abort();
                }
                const std::string name = argument.substr(0, name_end);
                std::string value = trim(argument.substr(name_end));
                long long numeric_value = 1;
                if (!value.empty() && value[0] != '(') {
                    try {
                        size_t parsed = 0;
                        const long long candidate = std::stoll(value, &parsed, 0);
                        if (parsed == value.size()) numeric_value = candidate;
                    } catch (...) {
                        numeric_value = 1;
                    }
                }
                macros[name] = numeric_value;
            } else if (directive == "undef") {
                macros.erase(argument);
            }
            // Do not pass preprocessor directives into the declaration parser.
            continue;
        }
        if (active) output << line << '\n';
    }

    if (!stack.empty()) {
        std::cerr << "unterminated conditional block in SDK header" << std::endl;
        std::abort();
    }
    return output.str();
}

static std::vector<HeaderMethod> header_methods(const std::string& content) {
    std::vector<HeaderMethod> out;
    std::istringstream input(content);
    std::string line;
    std::string declaration;
    std::string pending_flat_name;
    const std::regex flat_name_pattern(R"(STEAM_FLAT_NAME\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\))");
    // SDK headers are not consistent about using a space or tab after the
    // virtual keyword. Match all C++ whitespace so tab-aligned declarations
    // remain part of the ABI method matrix.
    const std::regex virtual_pattern(R"(\bvirtual\s+)");
    auto consume = [&](const std::string& decl, const std::string& flat_name) {
        std::smatch virtual_match;
        if (!std::regex_search(decl, virtual_match, virtual_pattern)) return;
        const size_t virtual_pos = static_cast<size_t>(virtual_match.position());
        const size_t virtual_end = virtual_pos + static_cast<size_t>(virtual_match.length());
        size_t paren = std::string::npos;
        for (size_t i = virtual_end; i < decl.size(); ++i) {
            if (decl[i] != '(') continue;
            size_t end = i;
            while (end > 0 && (decl[end - 1] == ' ' || decl[end - 1] == '\t')) --end;
            size_t start = end;
            while (start > 0 && (std::isalnum((unsigned char)decl[start - 1]) ||
                                  decl[start - 1] == '_' || decl[start - 1] == '~')) --start;
            std::string name = decl.substr(start, end - start);
            if (!name.empty() && name != "virtual") {
                paren = i;
                break;
            }
        }
        if (paren == std::string::npos) return;
        size_t rparen = std::string::npos;
        int depth = 0;
        for (size_t i = paren; i < decl.size(); ++i) {
            if (decl[i] == '(') ++depth;
            else if (decl[i] == ')' && --depth == 0) { rparen = i; break; }
        }
        if (rparen == std::string::npos) return;
        size_t end = paren;
        while (end > 0 && (decl[end - 1] == ' ' || decl[end - 1] == '\t')) --end;
        size_t start = end;
        while (start > 0 && (std::isalnum((unsigned char)decl[start - 1]) ||
                              decl[start - 1] == '_' || decl[start - 1] == '~')) --start;
        std::string name = decl.substr(start, end - start);
        if (name.empty()) return;
        // Steamworks headers use STEAM_FLAT_NAME(alias) immediately before
        // overloaded virtual methods. SKYNET specs use that public flat name,
        // while the C++ vtable declaration retains the shared overload name.
        if (!flat_name.empty()) name = flat_name;
        // Virtual destructors are present in some historical interface specs
        // and are part of the declaration surface; compare them explicitly.
        std::string ret = trim(decl.substr(virtual_end, start - virtual_end));
        std::string args = strip_sdk_parameter_annotations(
            decl.substr(paren + 1, rparen - paren - 1));
        out.push_back({name, ret, args});
    };

    while (std::getline(input, line)) {
        size_t comment = line.find("//");
        if (comment != std::string::npos) line.erase(comment);
        std::smatch flat_match;
        if (std::regex_search(line, flat_match, flat_name_pattern)) {
            pending_flat_name = flat_match[1].str();
        }
        if (declaration.empty()) {
            if (!std::regex_search(line, virtual_pattern)) continue;
            declaration = line;
        } else {
            declaration += " " + line;
        }
        // Most pure virtual declarations end with ';'. Historical SDK
        // headers also define virtual destructors inline as '{}', without a
        // trailing semicolon. Finish those declarations immediately so the
        // next virtual method is not swallowed into the same parse unit.
        if (declaration.find(';') != std::string::npos ||
            (declaration.find('{') != std::string::npos &&
             declaration.find('}') != std::string::npos)) {
            consume(declaration, pending_flat_name);
            declaration.clear();
            pending_flat_name.clear();
        }
    }
    if (!declaration.empty()) {
        std::cerr << "unterminated virtual declaration in SDK header: " << declaration << std::endl;
        std::abort();
    }
    return out;
}

static std::string read_text_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) return "";
    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}

static bool file_exists(const std::string& path) {
    std::ifstream in(path);
    return in.good();
}

static std::string class_name_from_spec(const std::string& spec_content) {
    std::smatch match;
    const std::regex pattern(R"(\bclass\s+(ISteam[A-Za-z0-9_]+)\b)");
    if (!std::regex_search(spec_content, match, pattern)) return "";
    return match[1].str();
}

static std::pair<std::string, std::string> interface_header_stems(std::string version) {
    if (version.rfind("STEAM", 0) == 0) version.erase(0, 5);
    else if (version.rfind("Steam", 0) == 0) version.erase(0, 5);

    std::string family = version;
    std::string suffix;
    size_t marker = version.find("_INTERFACE_VERSION");
    size_t marker_length = std::string("_INTERFACE_VERSION").size();
    if (marker == std::string::npos) {
        marker = version.find("_INTERFACE_V");
        marker_length = std::string("_INTERFACE_V").size();
    }
    if (marker != std::string::npos) {
        family = version.substr(0, marker);
        suffix = version.substr(marker + marker_length);
    }

    auto compact_lower = [](std::string value) {
        value.erase(std::remove(value.begin(), value.end(), '_'), value.end());
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c) { return (char)std::tolower(c); });
        return value;
    };

    const std::string exact = compact_lower(family + suffix);
    std::string generic = family;
    if (marker == std::string::npos) {
        // Non-macro interface names encode their version as a numeric suffix.
        while (!generic.empty() && std::isdigit((unsigned char)generic.back())) {
            generic.pop_back();
        }
    }
    generic = compact_lower(generic);

    // Several official interfaces are declared in isteam_matchmaking.h.
    if (generic == "matchmakingservers" || generic == "matchgamesearch" || generic == "parties") {
        generic = "matchmaking";
    }
    return {exact, generic};
}

static std::string interface_version_suffix(const std::string& version) {
    size_t marker = version.find("_INTERFACE_VERSION");
    size_t length = std::string("_INTERFACE_VERSION").size();
    if (marker == std::string::npos) {
        marker = version.find("_INTERFACE_V");
        length = std::string("_INTERFACE_V").size();
    }
    if (marker != std::string::npos) {
        std::string suffix = version.substr(marker + length);
        while (!suffix.empty() && suffix.front() == '_') suffix.erase(suffix.begin());
        return suffix;
    }
    size_t start = version.size();
    while (start > 0 && std::isdigit((unsigned char)version[start - 1])) --start;
    return version.substr(start);
}

static bool shared_header_advertises_version(const std::string& content, const std::string& version) {
    std::istringstream input(content);
    std::string line;
    const std::string exact_literal = "\"" + version + "\"";
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.rfind("#define", 0) != 0) continue;
        size_t name_start = std::string("#define").size();
        while (name_start < line.size() && std::isspace((unsigned char)line[name_start])) ++name_start;
        size_t name_end = name_start;
        while (name_end < line.size() &&
               (std::isalnum((unsigned char)line[name_end]) || line[name_end] == '_')) ++name_end;
        if (name_end == name_start) continue;
        const std::string macro_name = line.substr(name_start, name_end - name_start);
        if (macro_name.find("INTERFACE") == std::string::npos) continue;
        if (line.find(exact_literal, name_end) != std::string::npos) return true;
    }
    return false;
}

static void fail_route(const std::string& version, const std::string& reason) {
    std::cerr << "ABI MATRIX FAILURE [" << version << "]: " << reason << std::endl;
    std::abort();
}

static size_t check_version(const std::string& root, const std::string& version) {
    const std::string spec_path = root + "/tools/skynet/specs/" + version + ".txt";
    const std::string spec_content = read_text_file(spec_path);
    if (spec_content.empty()) fail_route(version, "missing or empty SKYNET interface spec");

    const std::string class_name = class_name_from_spec(spec_content);
    if (class_name.empty()) fail_route(version, "spec has no authoritative ISteam class annotation");

    const auto header_stems = interface_header_stems(version);
    const std::string exact_header = root + "/client/sdk_includes/isteam" + header_stems.first + ".h";
    std::string header_path = exact_header;
    bool exact_version_header = file_exists(exact_header);
    std::string header_content;

    if (exact_version_header) {
        header_content = read_text_file(header_path);
    } else {
        header_path = root + "/client/sdk_includes/isteam" + header_stems.second + ".h";
        header_content = read_text_file(header_path);
        if (header_content.empty()) {
            fail_route(version, "no version-specific or shared SDK header is vendored");
        }
        if (!shared_header_advertises_version(header_content, version)) {
            fail_route(version, "shared SDK header has no INTERFACE macro advertising this exact version");
        }
    }

    // The ABI declaration must match the current PC client build. In
    // particular, SDK methods guarded by _PS3 or _SERVER are not part of this
    // client's vtable and must not be counted as if they were compiled in.
    header_content = preprocess_sdk_header(header_content);
    std::string class_body = extract_class_body(header_content, class_name);
    if (class_body.empty()) {
        const std::string suffix = interface_version_suffix(version);
        const std::string versioned_class = class_name + suffix;
        // An exact versioned SDK header may name its declaration with the
        // numeric suffix (for example, ISteamRemotePlay002). The exact header
        // path plus matching class suffix is direct version evidence.
        if (exact_version_header && !suffix.empty()) {
            class_body = extract_class_body(header_content, versioned_class);
        }
        // Shared headers need an explicit SDK comment before an unsuffixed
        // spec annotation may resolve to a versioned C++ declaration.
        const std::string alias_marker = "(class " + class_name + ")";
        if (class_body.empty() && !suffix.empty() &&
            header_content.find(alias_marker) != std::string::npos) {
            class_body = extract_class_body(header_content, versioned_class);
        }
    }
    if (class_body.empty()) {
        fail_route(version, "SDK header does not define the spec's " + class_name +
                   " class or a documented versioned alias");
    }

    auto sm = spec_methods(spec_path);
    auto hm = header_methods(class_body);
    if (sm.empty()) fail_route(version, "spec contains no parseable methods");
    if (hm.empty()) fail_route(version, "SDK class contains no parseable virtual methods");
    if (sm.size() != hm.size()) {
        std::cerr << "COUNT MISMATCH " << version << " spec=" << sm.size()
                  << " header=" << hm.size() << " (" << header_path << ")" << std::endl;
        std::abort();
    }

    for (size_t i = 0; i < sm.size(); ++i) {
        const auto& s = sm[i];
        const auto& h = hm[i];
        // SteamController008's vendored SDK uses an underscore-suffixed
        // C++ identifier for this same vtable entry. The spec and SDK agree
        // on slot order and the exact return/argument types, which are checked
        // below; this spelling-only difference does not alter the binary ABI.
        const bool steam_controller_008_xbox_origin_alias =
            version == "SteamController008" &&
            s.name == "GetActionOriginFromXboxOrigin" &&
            h.name == "GetActionOriginFromXboxOrigin_";
        const bool steam_game_coordinator_001_send_message_alias =
            version == "SteamGameCoordinator001" &&
            s.name == "SendMessage" &&
            h.name == "SendMessage_";
        const bool steam_gameserver_015_deprecated_auth_alias =
            version == "SteamGameServer015" &&
            s.name == "SendUserConnectAndAuthenticate_DEPRECATED" &&
            h.name == "SendUserConnectAndAuthenticate";
        const bool steam_gameserver_015_deprecated_disconnect_alias =
            version == "SteamGameServer015" &&
            s.name == "SendUserDisconnect_DEPRECATED" &&
            h.name == "SendUserDisconnect";
        const bool steam_user_023_deprecated_connection_alias =
            version == "SteamUser023" &&
            s.name == "InitiateGameConnection_DEPRECATED" &&
            h.name == "InitiateGameConnection";
        const bool steam_user_023_deprecated_termination_alias =
            version == "SteamUser023" &&
            s.name == "TerminateGameConnection_DEPRECATED" &&
            h.name == "TerminateGameConnection";
        const bool known_sdk_name_alias =
            steam_controller_008_xbox_origin_alias ||
            steam_game_coordinator_001_send_message_alias ||
            steam_gameserver_015_deprecated_auth_alias ||
            steam_gameserver_015_deprecated_disconnect_alias ||
            steam_user_023_deprecated_connection_alias ||
            steam_user_023_deprecated_termination_alias;
        if (s.name != h.name && !known_sdk_name_alias) {
            std::cerr << "NAME MISMATCH " << version << " slot " << i
                      << " spec=" << s.name << " header=" << h.name << std::endl;
            std::abort();
        }
        if (known_sdk_name_alias) {
            std::cout << "ABI-NAME-ALIAS " << version << " slot " << i
                      << " spec=" << s.name << " SDK=" << h.name
                      << " (slot and signature still checked)" << std::endl;
        }
        if (contains_unknown(s.ret) || contains_unknown(s.args) || contains_unknown(s.name)) {
            std::cerr << "UNVERIFIED " << version << " slot " << i << " " << s.name
                      << " (unknown type/signature in spec)" << std::endl;
            std::abort();
        }
        std::string sr = normalize_type(s.ret);
        std::string hr = normalize_type(h.ret);
        if (sr != hr) {
            std::cerr << "RETURN MISMATCH " << version << " slot " << i << " " << s.name
                      << " spec='" << sr << "' header='" << hr << "'" << std::endl;
            std::abort();
        }
        auto sa = split_args(s.args.empty() ? "" : s.args);
        auto ha = split_args(trim(h.args));
        if (sa.size() == 1 && trim(sa[0]) == "void") sa.clear();
        if (ha.size() == 1 && trim(ha[0]) == "void") ha.clear();
        if ((int)sa.size() != s.argc) {
            std::cerr << "SPEC ARGC MISMATCH " << version << " slot " << i << " "
                      << s.name << " argc=" << s.argc << " parsed=" << sa.size() << std::endl;
            std::abort();
        }
        if (sa.size() != ha.size()) {
            std::cerr << "ARG COUNT MISMATCH " << version << " slot " << i << " "
                      << s.name << " spec=" << sa.size() << " header=" << ha.size() << std::endl;
            std::abort();
        }
        for (size_t k = 0; k < sa.size(); ++k) {
            std::string sat = strip_param_name(sa[k]);
            std::string hat = strip_param_name(ha[k]);
            if (sat != hat) {
                std::cerr << "ARG TYPE MISMATCH " << version << " slot " << i << " "
                          << s.name << " arg " << k << " spec='" << sat
                          << "' header='" << hat << "'" << std::endl;
                std::abort();
            }
        }
    }

    std::cout << "ABI-VERIFIED " << version << " (" << sm.size()
              << " methods, " << (exact_version_header ? "versioned" : "exact-macro")
              << " SDK declaration)" << std::endl;
    return sm.size();
}

#ifndef SAPIE_SOURCE_ROOT
#define SAPIE_SOURCE_ROOT "."
#endif

int main(int argc, char** argv) {
    const std::string root = (argc > 1) ? std::string(argv[1]) : std::string(SAPIE_SOURCE_ROOT);
    const std::string route_matrix_path = root + "/client/harness/legacy_dispatch_test.cpp";
    const std::string route_matrix = read_text_file(route_matrix_path);
    if (route_matrix.empty()) {
        std::cerr << "cannot read positive factory matrix: " << route_matrix_path << std::endl;
        return 1;
    }

    // Every literal positive route in legacy_dispatch_test.cpp is audited.
    // This keeps the ABI checker synchronized with the actual supported surface.
    const std::regex route_array(
        R"(check_supported_versions\s*\(\s*"[^"]+"\s*,\s*\{([^}]*)\})");
    const std::regex quoted_version(R"q("([^"]+)")q");
    std::set<std::string> versions;
    const std::regex server_pipe_array(
        R"(abi_server_pipe_only_versions\s*\[\]\s*=\s*\{([^}]*)\})");
    for (std::sregex_iterator it(route_matrix.begin(), route_matrix.end(), route_array), end;
         it != end; ++it) {
        const std::string list = (*it)[1].str();
        for (std::sregex_iterator value_it(list.begin(), list.end(), quoted_version), value_end;
             value_it != value_end; ++value_it) {
            versions.insert((*value_it)[1].str());
        }
    }
    // Server-pipe-only versions are ABI checked here without pretending that
    // they are available from the client-pipe runtime test.
    for (std::sregex_iterator it(route_matrix.begin(), route_matrix.end(), server_pipe_array), end;
         it != end; ++it) {
        const std::string list = (*it)[1].str();
        for (std::sregex_iterator value_it(list.begin(), list.end(), quoted_version), value_end;
             value_it != value_end; ++value_it) {
            versions.insert((*value_it)[1].str());
        }
    }
    if (versions.size() < 150) {
        std::cerr << "positive factory matrix unexpectedly small: " << versions.size()
                  << " routes found" << std::endl;
        return 1;
    }

    size_t total_methods = 0;
    for (const auto& version : versions) {
        total_methods += check_version(root, version);
    }
    std::cout << "PASS: fail-closed ABI declaration matrix verified "
              << versions.size() << " accepted interface versions and "
              << total_methods << " virtual method declarations" << std::endl;
    return 0;
}
