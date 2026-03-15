#include "blur.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

struct Args {
    std::filesystem::path input;
    std::filesystem::path output;
    std::size_t kernel_size = 0;
};

static bool is_option(const std::string& s, const char* short_opt, const char* long_opt) {
    return s == short_opt || s == long_opt;
}

static Args parse_args(int argc, char** argv) {
    Args a;
    bool has_i = false, has_o = false, has_r = false;

    for (int i = 1; i < argc; ++i) {
        const std::string opt = argv[i];

        auto need_value = [&](const std::string& name) -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument("missing value for " + name);
            return std::string(argv[++i]);
        };

        if (is_option(opt, "-i", "--input")) {
            a.input = need_value(opt);
            has_i = true;
        } else if (is_option(opt, "-o", "--output")) {
            a.output = need_value(opt);
            has_o = true;
        } else if (is_option(opt, "-r", "--radius")) {
            const std::string v = need_value(opt);
            std::size_t pos = 0;
            std::size_t k = 0;
            try {
                k = static_cast<std::size_t>(std::stoull(v, &pos));
            } catch (...) {
                throw std::invalid_argument("invalid -r value");
            }
            a.kernel_size = k;
            has_r = true;
        } else {
            throw std::invalid_argument("unknown argument: " + opt);
        }
    }

    if (!has_i) throw std::invalid_argument("missing -i <input.bmp>");
    if (!has_o) throw std::invalid_argument("missing -o <output.bmp>");
    if (!has_r) throw std::invalid_argument("missing -r <kernel_size>");

    return a;
}

int main(int argc, char** argv) {
    try {
        const Args args = parse_args(argc, argv);

        blur::BMPImage img = blur::load_bmp24(args.input);
        blur::gaussian_blur_inplace(img, args.kernel_size);
        blur::save_bmp24(img, args.output);

        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
