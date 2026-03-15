#include "huffman.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct Args {
    bool verbose = false;
    bool compress = false;
    bool decompress = false;
    std::filesystem::path input;
    std::filesystem::path output;
};

Args parse_args(int argc, char** argv) {
    if (argc < 4 || argc > 5) {
        throw std::runtime_error("Invalid arguments");
    }

    std::vector<std::string> a;
    a.reserve(static_cast<std::size_t>(argc - 1));
    for (int i = 1; i < argc; ++i) a.emplace_back(argv[i]);

    Args out;

    std::size_t idx = 0;
    if (a[idx] == "-v") {
        out.verbose = true;
        ++idx;
    }

    if (idx >= a.size()) throw std::runtime_error("Invalid arguments");

    if (a[idx] == "-c") out.compress = true;
    else if (a[idx] == "-d") out.decompress = true;
    else throw std::runtime_error("Invalid arguments");
    ++idx;

    if (idx + 1 >= a.size()) throw std::runtime_error("Invalid arguments");
    out.input = a[idx++];
    out.output = a[idx++];

    if (idx != a.size()) throw std::runtime_error("Invalid arguments");
    if (out.compress == out.decompress) throw std::runtime_error("Invalid arguments");

    return out;
}

void print_report(const huffman::Report& r, bool verbose) {
    std::cout << r.first_size << "\n";
    std::cout << r.second_size << "\n";
    std::cout << r.aux_size << "\n";
    if (verbose) {
        for (const auto& [bits, sym] : r.codes_lex) {
            std::cout << bits << " " << sym << "\n";
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const Args args = parse_args(argc, argv);

        if (args.compress) {
            const auto rep = huffman::compress_file(args.input, args.output, args.verbose);
            print_report(rep, args.verbose);
        } else {
            const auto rep = huffman::decompress_file(args.input, args.output, args.verbose);
            print_report(rep, args.verbose);
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
