#include "renderer.h"
#include "stat_parser.h"

#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

    void usage() {
        std::cout <<
            R"(statapp - parse .stat files and compute work

Usage:
  statapp -i <file.stat> [--summary] [--no-color]
  statapp --input <file.stat> [--summary] [--no-color]

Options:
  -i, --input <path>   Input .stat file
  --summary            Print only top-level summary
  --full               Print the full hierarchy (default)
  --no-color           Disable ANSI colors
  -h, --help           Show help
)";
    }

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::string input;
    bool full = true;
    bool color = true;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            usage();
            return 0;
        }
        else if (arg == "--summary") {
            full = false;
        }
        else if (arg == "--full") {
            full = true;
        }
        else if (arg == "--no-color") {
            color = false;
        }
        else if (arg == "-i" || arg == "--input") {
            if (i + 1 >= argc) {
                std::cerr << "Missing input path after " << arg << '\n';
                return 1;
            }
            input = argv[++i];
        }
        else {
            std::cerr << "Unknown argument: " << arg << '\n';
            return 1;
        }
    }

    if (input.empty()) {
        usage();
        return 1;
    }

    const auto result = statapp::parse_stat_file(input);
    if (!result.ok) {
        std::cerr << "Error: " << result.error << '\n';
        return 1;
    }

    statapp::RenderOptions options;
    options.color = color;
    options.full = full;
    statapp::render_report(std::cout, result, options);
    return 0;
}
