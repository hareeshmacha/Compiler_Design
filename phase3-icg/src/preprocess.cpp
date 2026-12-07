#include "preprocess.hpp"
#include <map>
#include <vector>
#include <sstream>
#include <cctype>

namespace {

struct Macro {
    bool function = false;            // #define F(a, b) ...
    std::vector<std::string> params;
    std::string body;
};

std::map<std::string, Macro> macros;

bool identStart(char c) { return std::isalpha((unsigned char)c) || c == '_'; }
bool identChar(char c)  { return std::isalnum((unsigned char)c) || c == '_'; }

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

// index just past a string or character literal starting at i
size_t skipLiteral(const std::string& s, size_t i) {
    char q = s[i];
    size_t j = i + 1;
    while (j < s.size() && s[j] != q) j += (s[j] == '\\') ? 2 : 1;
    return std::min(j + 1, s.size());
}

// replace whole-word parameter names in a macro body by the arguments
std::string substitute(const Macro& m, const std::vector<std::string>& args) {
    std::string out;
    for (size_t i = 0; i < m.body.size();) {
        char c = m.body[i];
        if (c == '"' || c == '\'') { size_t j = skipLiteral(m.body, i); out += m.body.substr(i, j - i); i = j; continue; }
        if (identStart(c)) {
            size_t j = i;
            while (j < m.body.size() && identChar(m.body[j])) ++j;
            std::string word = m.body.substr(i, j - i);
            bool replaced = false;
            for (size_t p = 0; p < m.params.size(); ++p)
                if (m.params[p] == word && p < args.size()) { out += args[p]; replaced = true; break; }
            if (!replaced) out += word;
            i = j;
            continue;
        }
        out += c;
        ++i;
    }
    return out;
}

// Replace macro names in one line, leaving strings, characters and comments alone.
// `inComment` carries an open /* ... */ comment over to the next line.
std::string expandLine(const std::string& line, bool& inComment, int depth = 0) {
    std::string out;
    size_t i = 0;
    while (i < line.size()) {
        if (inComment) {
            size_t end = line.find("*/", i);
            if (end == std::string::npos) { out += line.substr(i); return out; }
            out += line.substr(i, end + 2 - i);
            i = end + 2;
            inComment = false;
            continue;
        }
        char c = line[i];
        if (c == '/' && i + 1 < line.size() && line[i + 1] == '/') { out += line.substr(i); break; }
        if (c == '/' && i + 1 < line.size() && line[i + 1] == '*') { inComment = true; out += "/*"; i += 2; continue; }
        if (c == '"' || c == '\'') { size_t j = skipLiteral(line, i); out += line.substr(i, j - i); i = j; continue; }
        if (std::isdigit((unsigned char)c)) {              // keep 123abc together
            size_t j = i;
            while (j < line.size() && (identChar(line[j]) || line[j] == '.')) ++j;
            out += line.substr(i, j - i);
            i = j;
            continue;
        }
        if (!identStart(c)) { out += c; ++i; continue; }

        size_t j = i;
        while (j < line.size() && identChar(line[j])) ++j;
        std::string word = line.substr(i, j - i);
        auto it = macros.find(word);
        if (it == macros.end() || depth > 20) { out += word; i = j; continue; }
        const Macro& m = it->second;
        if (!m.function) {
            bool dummy = false;
            out += expandLine(m.body, dummy, depth + 1);
            i = j;
            continue;
        }
        // function-like macro: needs "(args)" after the name
        size_t k = j;
        while (k < line.size() && (line[k] == ' ' || line[k] == '\t')) ++k;
        if (k >= line.size() || line[k] != '(') { out += word; i = j; continue; }
        std::vector<std::string> args;
        std::string cur;
        int level = 0;
        size_t p = k + 1;
        for (; p < line.size(); ++p) {
            char ch = line[p];
            if (ch == '"' || ch == '\'') { size_t e = skipLiteral(line, p); cur += line.substr(p, e - p); p = e - 1; continue; }
            if (ch == '(') level++;
            if (ch == ')') { if (level == 0) break; level--; }
            if (ch == ',' && level == 0) { args.push_back(trim(cur)); cur.clear(); continue; }
            cur += ch;
        }
        if (p >= line.size()) { out += word; i = j; continue; }   // unbalanced: leave as is
        if (!trim(cur).empty() || !args.empty()) args.push_back(trim(cur));
        bool dummy = false;
        out += expandLine(substitute(m, args), dummy, depth + 1);
        i = p + 1;
    }
    return out;
}

} // namespace

// Runs the preprocessor over the whole file (more than 30 lines): drops
// #include and other directives, records #define macros and expands them
// line by line, keeping the line numbers.
std::string preprocess(const std::string& source) {
    macros.clear();
    std::istringstream in(source);
    std::string line, result;
    bool inComment = false;
    while (std::getline(in, line)) {
        size_t first = line.find_first_not_of(" \t");
        if (!inComment && first != std::string::npos && line[first] == '#') {
            std::string rest = line.substr(first + 1);
            size_t d = rest.find_first_not_of(" \t");
            rest = d == std::string::npos ? "" : rest.substr(d);
            if (rest.compare(0, 6, "define") == 0) {
                rest = trim(rest.substr(6));
                size_t n = 0;
                while (n < rest.size() && identChar(rest[n])) ++n;
                Macro m;
                std::string name = rest.substr(0, n);
                std::string after = rest.substr(n);
                if (!after.empty() && after[0] == '(') {          // F(a, b) -- no space before '('
                    m.function = true;
                    size_t close = after.find(')');
                    std::stringstream ps(after.substr(1, close - 1));
                    std::string param;
                    while (std::getline(ps, param, ',')) if (!trim(param).empty()) m.params.push_back(trim(param));
                    after = after.substr(close + 1);
                }
                size_t comment = after.find("//");
                if (comment != std::string::npos) after = after.substr(0, comment);
                m.body = trim(after);
                if (!name.empty()) macros[name] = m;
            }
            result += "\n";                                       // keep line numbers
            continue;
        }
        result += expandLine(line, inComment) + "\n";
    }
    return result;
}
