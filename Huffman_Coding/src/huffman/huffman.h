#pragma once

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace huffman {

struct Report {
  std::uint64_t first_size = 0;
  std::uint64_t second_size = 0;
  std::uint64_t aux_size = 0;

  std::vector<std::pair<std::string, std::uint16_t>> codes_lex;
};

Report compress_file(const std::filesystem::path& input,
                     const std::filesystem::path& output,
                     bool verbose);

Report decompress_file(const std::filesystem::path& input,
                       const std::filesystem::path& output,
                       bool verbose);

}
