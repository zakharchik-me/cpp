#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>

#include "huffman/huffman.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>
#include <functional>
#include <queue>

namespace fs = std::filesystem;

static std::vector<std::uint8_t> read_all(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    REQUIRE(in.good());
    in.seekg(0, std::ios::end);
    auto len = in.tellg();
    REQUIRE(len >= 0);
    in.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> data(static_cast<std::size_t>(len));
    if (!data.empty()) {
        in.read(reinterpret_cast<char*>(data.data()),
                static_cast<std::streamsize>(data.size()));
        REQUIRE(in.good());
    }
    return data;
}

static void write_all(const fs::path& p, const std::vector<std::uint8_t>& data) {
    std::ofstream out(p, std::ios::binary);
    REQUIRE(out.good());
    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size()));
        REQUIRE(out.good());
    }
}

static fs::path temp_path(const std::string& name) {
    std::uint64_t r = (static_cast<std::uint64_t>(std::random_device{}()) << 32)
                      ^ static_cast<std::uint64_t>(std::random_device{}());
    fs::path dir = fs::temp_directory_path() / "huffman_tests";
    fs::create_directories(dir);
    return dir / (name + "_" + std::to_string(r));
}

static std::vector<std::uint8_t> make_random(std::size_t n, std::uint32_t seed = 12345) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(0, 255);
    std::vector<std::uint8_t> v(n);
    for (auto& x : v) x = static_cast<std::uint8_t>(dist(rng));
    return v;
}

static std::vector<std::uint8_t> make_all_bytes_pattern(std::size_t repeats) {
    std::vector<std::uint8_t> v;
    v.reserve(256 * repeats);
    for (std::size_t k = 0; k < repeats; ++k) {
        for (int b = 0; b < 256; ++b) v.push_back(static_cast<std::uint8_t>(b));
    }
    return v;
}

static std::uint64_t expected_aux_size(std::uint16_t symbol_count) {
    return 4ull + 8ull + 2ull + static_cast<std::uint64_t>(symbol_count) * (1ull + 4ull);
}

static std::uint16_t count_unique_symbols(const std::vector<std::uint8_t>& data) {
    std::array<bool, 256> seen{};
    seen.fill(false);
    for (auto b : data) seen[b] = true;
    std::uint16_t cnt = 0;
    for (bool s : seen) if (s) ++cnt;
    return cnt;
}

static std::array<std::uint32_t, 256> make_freq_table(const std::vector<std::uint8_t>& data) {
  std::array<std::uint32_t, 256> f{};
  f.fill(0);
  for (auto b : data) ++f[b];
  return f;
}

static std::uint64_t optimal_huffman_bitlen(const std::array<std::uint32_t, 256>& freq,
                                            std::size_t n_bytes) {
  std::priority_queue<std::uint64_t,
                      std::vector<std::uint64_t>,
                      std::greater<std::uint64_t>> pq;

  for (std::size_t i = 0; i < 256; ++i) {
    if (freq[i] != 0) pq.push(static_cast<std::uint64_t>(freq[i]));
  }
  if (pq.empty()) return 0;
  if (pq.size() == 1) return static_cast<std::uint64_t>(n_bytes);

  std::uint64_t cost = 0;
  while (pq.size() > 1) {
    auto a = pq.top(); pq.pop();
    auto b = pq.top(); pq.pop();
    auto s = a + b;
    cost += s;
    pq.push(s);
  }
  return cost;
}

template <class CodesLex>
static std::uint64_t bitlen_from_codes_lex(const CodesLex& codes_lex,
                                          const std::array<std::uint32_t, 256>& freq) {
  std::array<int, 256> len{};
  len.fill(-1);

  for (const auto& [bits, sym] : codes_lex) {
    auto idx = static_cast<std::size_t>(sym);
    REQUIRE(len[idx] == -1);
    REQUIRE(!bits.empty());
    len[idx] = static_cast<int>(bits.size());
  }

  std::uint64_t total = 0;
  for (std::size_t i = 0; i < 256; ++i) {
    if (freq[i] != 0) {
      REQUIRE(len[i] >= 1);
      total += static_cast<std::uint64_t>(freq[i]) * static_cast<std::uint64_t>(len[i]);
    }
  }
  return total;
}

TEST_CASE("Optimality: bit-length matches reference Huffman (and archive size matches)", "[huffman][optimality]") {
    auto input_p  = temp_path("opt.in");
    auto arch_p   = temp_path("opt.huf");
    auto output_p = temp_path("opt.out");

    std::vector<std::uint8_t> original;
    original.insert(original.end(), 5000, static_cast<std::uint8_t>('a'));
    original.insert(original.end(), 2500, static_cast<std::uint8_t>('b'));
    original.insert(original.end(), 1250, static_cast<std::uint8_t>('c'));
    original.insert(original.end(),  600, static_cast<std::uint8_t>('d'));
    original.insert(original.end(),  300, static_cast<std::uint8_t>('e'));
    original.insert(original.end(),  120, static_cast<std::uint8_t>('f'));
    original.insert(original.end(),   60, static_cast<std::uint8_t>('g'));
    original.insert(original.end(),   17, static_cast<std::uint8_t>('\n'));
    original.insert(original.end(),    3, static_cast<std::uint8_t>(0x00));
    write_all(input_p, original);

    auto rep_c = huffman::compress_file(input_p, arch_p, /*verbose=*/false);
    auto rep_d = huffman::decompress_file(arch_p, output_p, /*verbose=*/false);

    auto decoded = read_all(output_p);
    REQUIRE(decoded == original);

    auto freq = make_freq_table(original);

  const std::uint64_t ref_bits = optimal_huffman_bitlen(freq, original.size());

  const std::uint64_t expected_bitstream_bytes = (ref_bits + 7ull) / 8ull;

  const auto actual_total_bytes = static_cast<std::uint64_t>(fs::file_size(arch_p));
  REQUIRE(actual_total_bytes >= static_cast<std::uint64_t>(rep_c.aux_size));

  const std::uint64_t actual_bitstream_bytes =
      actual_total_bytes - static_cast<std::uint64_t>(rep_c.aux_size);

  REQUIRE(actual_bitstream_bytes == expected_bitstream_bytes);

  if (!rep_c.codes_lex.empty()) {
    const std::uint64_t our_bits = bitlen_from_codes_lex(rep_c.codes_lex, freq);
    REQUIRE(our_bits == ref_bits);
  }


    REQUIRE(rep_c.first_size == original.size());
    REQUIRE(rep_d.second_size == original.size());
}

TEST_CASE("Random data", "[huffman]") {
    auto input_p  = temp_path("in.bin");
    auto arch_p   = temp_path("arch.huf");
    auto output_p = temp_path("out.bin");

    auto original = make_random(256 * 1024, 777);
    write_all(input_p, original);

    auto rep_c = huffman::compress_file(input_p, arch_p, /*verbose=*/false);
    auto rep_d = huffman::decompress_file(arch_p, output_p, /*verbose=*/false);

    auto decoded = read_all(output_p);
    REQUIRE(decoded == original);

    REQUIRE(rep_c.first_size == original.size());
    REQUIRE(rep_c.aux_size == expected_aux_size(count_unique_symbols(original)));

    REQUIRE(rep_d.second_size == original.size());
    REQUIRE(rep_d.aux_size == rep_c.aux_size);
}

TEST_CASE("Round-trip: empty file", "[huffman]") {
    auto input_p  = temp_path("empty.in");
    auto arch_p   = temp_path("empty.huf");
    auto output_p = temp_path("empty.out");

    std::vector<std::uint8_t> original{};
    write_all(input_p, original);

    auto rep_c = huffman::compress_file(input_p, arch_p, false);
    auto rep_d = huffman::decompress_file(arch_p, output_p, false);

    auto decoded = read_all(output_p);
    REQUIRE(decoded.empty());

    REQUIRE(rep_c.first_size == 0);
    REQUIRE(rep_d.second_size == 0);

    REQUIRE(rep_c.aux_size == expected_aux_size(0));
    REQUIRE(rep_d.aux_size == rep_c.aux_size);
}

TEST_CASE("Round-trip: single-symbol file", "[huffman]") {
    auto input_p  = temp_path("single.in");
    auto arch_p   = temp_path("single.huf");
    auto output_p = temp_path("single.out");

    std::vector<std::uint8_t> original(100000, 0xAB);
    write_all(input_p, original);

    auto rep_c = huffman::compress_file(input_p, arch_p, true);
    auto rep_d = huffman::decompress_file(arch_p, output_p, true);

    auto decoded = read_all(output_p);
    REQUIRE(decoded == original);

    REQUIRE_FALSE(rep_c.codes_lex.empty());
    REQUIRE_FALSE(rep_d.codes_lex.empty());

    bool found = false;
    for (auto& [bits, sym] : rep_c.codes_lex) {
        if (sym == 0xAB) {
            REQUIRE(bits == "0");
            found = true;
            break;
        }
    }
    REQUIRE(found);
}

TEST_CASE("Round-trip: all bytes 0..255 pattern", "[huffman]") {
    auto input_p  = temp_path("allbytes.in");
    auto arch_p   = temp_path("allbytes.huf");
    auto output_p = temp_path("allbytes.out");

    auto original = make_all_bytes_pattern(200); // 51200 bytes
    write_all(input_p, original);

    huffman::compress_file(input_p, arch_p, false);
    huffman::decompress_file(arch_p, output_p, false);

    auto decoded = read_all(output_p);
    REQUIRE(decoded == original);
}

TEST_CASE("Determinism: same input -> same archive bytes", "[huffman]") {
    auto input_p   = temp_path("det.in");
    auto arch1_p   = temp_path("det1.huf");
    auto arch2_p   = temp_path("det2.huf");

    auto original = make_random(64 * 1024, 42);
    write_all(input_p, original);

    huffman::compress_file(input_p, arch1_p, false);
    huffman::compress_file(input_p, arch2_p, false);

    auto a1 = read_all(arch1_p);
    auto a2 = read_all(arch2_p);
    REQUIRE(a1 == a2);
}

TEST_CASE("Invalid magic => throws", "[huffman]") {
    auto arch_p   = temp_path("badmagic.huf");
    auto output_p = temp_path("out.bin");

    std::vector<std::uint8_t> bad = {
        'B','A','D','!',
        0,0,0,0,0,0,0,0,
        0,0
    };
    write_all(arch_p, bad);

    REQUIRE_THROWS_WITH(
        huffman::decompress_file(arch_p, output_p, false),
        Catch::Matchers::ContainsSubstring("Invalid") &&
        Catch::Matchers::ContainsSubstring("format")
    );
}

TEST_CASE("Truncated header => throws", "[huffman]") {
    auto arch_p   = temp_path("trunc.huf");
    auto output_p = temp_path("out.bin");

    std::vector<std::uint8_t> bad = {'H','U'};
    write_all(arch_p, bad);

    REQUIRE_THROWS_WITH(
        huffman::decompress_file(arch_p, output_p, false),
        Catch::Matchers::ContainsSubstring("Failed to read header")
    );
}

TEST_CASE("Truncated bitstream for non-empty => throws", "[huffman]") {
    auto arch_p   = temp_path("truncbits.huf");
    auto output_p = temp_path("out.bin");

    std::vector<std::uint8_t> bytes;
    bytes.insert(bytes.end(), {'H','U','F','1'});

    std::uint64_t orig = 10;
    for (int i = 0; i < 8; ++i) bytes.push_back(static_cast<std::uint8_t>((orig >> (8*i)) & 0xFF));

    bytes.push_back(2);
    bytes.push_back(0);

    bytes.push_back(0x41);
    std::uint32_t f1 = 5;
    for (int i = 0; i < 4; ++i) bytes.push_back(static_cast<std::uint8_t>((f1 >> (8*i)) & 0xFF));

    bytes.push_back(0x42);
    std::uint32_t f2 = 5;
    for (int i = 0; i < 4; ++i) bytes.push_back(static_cast<std::uint8_t>((f2 >> (8*i)) & 0xFF));

    write_all(arch_p, bytes);

    REQUIRE_THROWS_WITH(
        huffman::decompress_file(arch_p, output_p, false),
        Catch::Matchers::ContainsSubstring("unexpected end of bitstream")
    );
}
