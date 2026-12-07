// Phase 3 driver: lex + parse the source file, then generate three-address
// code. The IR is printed and saved to output/<name>.ir
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <filesystem>
#include "semantic_types.hpp"
#include "ast.hpp"
#include "icg.hpp"
#include "preprocess.hpp"

extern int yyparse();

// flex: scan from a string in memory (portable; works on Linux and Windows)
struct yy_buffer_state;
yy_buffer_state* yy_scan_string(const char* text);
void yy_delete_buffer(yy_buffer_state* buffer);

std::vector<ParsedToken*> all_tokens;
bool parse_error = false;

static std::string baseName(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    std::string f = slash == std::string::npos ? path : path.substr(slash + 1);
    size_t dot = f.find_last_of('.');
    return dot == std::string::npos ? f : f.substr(0, dot);
}

// Driver: reads the source, preprocesses, parses, generates the
// three-address code and writes it. Any error stops it with exit code 1.
int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <source.c> [output_dir]\n";
        return 1;
    }
    std::string src = argv[1];
    std::string outDir = argc > 2 ? argv[2] : "output";

    std::ifstream in(src);
    if (!in) {
        std::cerr << "Error: Cannot open file " << src << "\n";
        return 1;
    }
    std::stringstream raw;
    raw << in.rdbuf();
    std::string text = preprocess(raw.str());           // #include / #define

    yy_buffer_state* buffer = yy_scan_string(text.c_str());
    yyparse();
    yy_delete_buffer(buffer);

    if (parse_error || !g_root) {
        std::cerr << "Errors found in " << src << "; no intermediate code generated.\n";
        return 1;
    }

    std::ostringstream ir;
    if (!generateIR(g_root, baseName(src) + ".c", ir)) {
        std::cerr << "Errors found in " << src << "; no intermediate code generated.\n";
        return 1;
    }

    std::error_code ec;
    std::filesystem::create_directories(outDir, ec);
    std::string outPath = outDir + "/" + baseName(src) + ".ir";
    std::ofstream file(outPath, std::ios::binary);      // "\n" line endings on every system
    if (!file) {
        std::cerr << "Error: cannot write " << outPath << "\n";
        return 1;
    }
    file << ir.str();
    std::cout << ir.str();
    std::cerr << "IR written to " << outPath << "\n";
    return 0;
}
