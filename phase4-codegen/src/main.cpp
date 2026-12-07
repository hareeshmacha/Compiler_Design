// Phase 4 driver: the whole compiler.
//
//   source.c -> preprocess -> lexer + parser -> three-address code -> MIPS
//
// Writes  <output_dir>/<name>.asm  (MIPS for MARS 4.5)
// and     <output_dir>/<name>.ir   (the three-address code it came from).
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <filesystem>
#include "semantic_types.hpp"
#include "ast.hpp"
#include "icg.hpp"
#include "preprocess.hpp"
#include "mips.hpp"
#include "optimize.hpp"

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

static bool writeFile(const std::string& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);          // "\n" line endings on every system
    if (!file) { std::cerr << "Error: cannot write " << path << "\n"; return false; }
    file << text;
    return true;
}

// Driver (more than 30 lines): reads the source, preprocesses, parses,
// generates the three-address code and the MIPS assembly, and writes both
// files. Any error stops it with exit code 1 and no output file.
int main(int argc, char** argv) {
    bool optimize = true;                                // -O1 (default) or -O0
    std::vector<std::string> files;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-O0") optimize = false;
        else if (a == "-O1" || a == "-O") optimize = true;
        else files.push_back(a);
    }
    if (files.empty()) {
        std::cerr << "Usage: " << argv[0] << " [-O0 | -O1] <source.c> [output_dir]\n"
                  << "Writes output_dir/<source>.asm (MIPS, run with MARS 4.5), <source>.ir (TAC)\n"
                  << "and, with -O1 (the default), <source>.opt.ir (optimised TAC)\n";
        return 1;
    }
    std::string src = files[0];
    std::string outDir = files.size() > 1 ? files[1] : "output";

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
        std::cerr << "Errors found in " << src << "; no code generated.\n";
        return 1;
    }

    // Phase 3: three-address code
    std::ostringstream ir;
    if (!generateIR(g_root, baseName(src) + ".c", ir)) {
        std::cerr << "Errors found in " << src << "; no code generated.\n";
        return 1;
    }

    // Optimisation of the TAC
    std::ostringstream optIr;
    if (optimize) {
        opt::optimizeTAC();
        optIr << "# Optimised three-address code (-O1)\n";
        optIr << "# instructions: " << opt::stats.tacBefore << " -> " << opt::stats.tacAfter << "\n";
        for (auto& [name, n] : opt::stats.applied) optIr << "#   " << name << ": " << n << "\n";
        optIr << "\n";
        icg::printProgram(optIr, baseName(src) + ".c");
    }

    // Phase 4: MIPS
    std::ostringstream asmText;
    if (!mips::generateMIPS(baseName(src) + ".c", asmText, optimize)) {
        std::cerr << "Errors found in " << src << "; no assembly generated.\n";
        return 1;
    }

    std::error_code ec;
    std::filesystem::create_directories(outDir, ec);
    std::string irPath = outDir + "/" + baseName(src) + ".ir";
    std::string asmPath = outDir + "/" + baseName(src) + ".asm";
    if (!writeFile(irPath, ir.str()) || !writeFile(asmPath, asmText.str())) return 1;
    std::cerr << "IR written to " << irPath << "\n";
    if (optimize) {
        std::string optPath = outDir + "/" + baseName(src) + ".opt.ir";
        if (!writeFile(optPath, optIr.str())) return 1;
        std::cerr << "Optimised IR written to " << optPath << " (" << opt::stats.tacBefore << " -> "
                  << opt::stats.tacAfter << " instructions)\n";
    }
    std::cerr << "MIPS assembly written to " << asmPath << "\n";
    return 0;
}
