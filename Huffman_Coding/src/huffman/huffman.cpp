#include "huffman.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <fstream>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

namespace huffman {

namespace {

constexpr char kMagic[4] = {'H', 'U', 'F', '1'};

template <class T>
void write_pod(std::ostream& os, const T& v) {
    os.write(reinterpret_cast<const char*>(&v), static_cast<std::streamsize>(sizeof(T)));
    if (!os) {
        throw std::runtime_error("Failed to write to output stream");
    }
}

template <class T>
T read_pod(std::istream& is) {
    T v{};
    is.read(reinterpret_cast<char*>(&v), static_cast<std::streamsize>(sizeof(T)));
    if (!is) {
        throw std::runtime_error("Failed to read from input stream");
    }
    return v;
}

std::vector<std::uint8_t> read_all_bytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios_base::binary);
    if (!in) {
        throw std::runtime_error("Cannot open input file");
    }
    in.seekg(0, std::ios::end);
    const std::streamoff len = in.tellg();
    in.seekg(0, std::ios::beg);

    if (len < 0) {
        throw std::runtime_error("Cannot determine input size");
    }
    std::vector<std::uint8_t> data(static_cast<std::size_t>(len));
    if (!data.empty()) {
        in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!in) {
            throw std::runtime_error("Failed to read input file");
        }
    }
    return data;
}

struct Node {
    std::uint32_t freq = 0;
    std::uint16_t min_symbol = 0;
    std::uint8_t symbol = 0;
    bool leaf = false;
    Node* left = nullptr;
    Node* right = nullptr;
    std::uint32_t id = 0;
};

struct NodePtrGreater {
    bool operator()(const Node* a, const Node* b) const {
        if (a->freq != b->freq) return a->freq > b->freq;
        if (a->min_symbol != b->min_symbol) return a->min_symbol > b->min_symbol;
        return a->id > b->id;
    }
};

struct Code {
    std::vector<std::uint8_t> bits;
};

struct BitWriter {
    explicit BitWriter(std::ostream& os) : os_(os) {}

    void write_bit(std::uint8_t b) {
        cur_ = static_cast<std::uint8_t>((cur_ << 1) | (b & 1u));
        ++filled_;
        ++bits_written_;
        if (filled_ == 8) {
            os_.put(static_cast<char>(cur_));
            if (!os_) throw std::runtime_error("Failed to write compressed data");
            ++bytes_written_;
            cur_ = 0;
            filled_ = 0;
        }
    }

    void flush_zero_pad() {
        if (filled_ == 0) return;
        cur_ = static_cast<std::uint8_t>(cur_ << (8u - filled_));
        os_.put(static_cast<char>(cur_));
        if (!os_) throw std::runtime_error("Failed to write compressed data");
        ++bytes_written_;
        cur_ = 0;
        filled_ = 0;
    }

    [[nodiscard]] std::uint64_t bytes_written() const { return bytes_written_; }
    [[nodiscard]] std::uint64_t bits_written() const { return bits_written_; }

private:
    std::ostream& os_;
    std::uint8_t cur_ = 0;
    std::uint8_t filled_ = 0;
    std::uint64_t bytes_written_ = 0;
    std::uint64_t bits_written_ = 0;
};

struct BitReader {
    explicit BitReader(const std::vector<std::uint8_t>& bytes) : bytes_(bytes) {}

    bool read_bit(std::uint8_t& out_bit) {
        if (byte_pos_ >= bytes_.size()) return false;
        const std::uint8_t byte = bytes_[byte_pos_];
        out_bit = static_cast<std::uint8_t>((byte >> (7u - bit_pos_)) & 1u);
        ++bit_pos_;
        if (bit_pos_ == 8) {
            bit_pos_ = 0;
            ++byte_pos_;
        }
        return true;
    }

private:
    const std::vector<std::uint8_t>& bytes_;
    std::size_t byte_pos_ = 0;
    std::uint8_t bit_pos_ = 0;
};

std::uint64_t header_size_bytes(std::uint16_t symbol_count) {
    return 4ull + 8ull + 2ull + static_cast<std::uint64_t>(symbol_count) * (1ull + 4ull);
}

Node* build_tree_from_freqs(const std::array<std::uint32_t, 256>& freqs,
                            std::vector<Node>& pool) {
    std::priority_queue<Node*, std::vector<Node*>, NodePtrGreater> pq;

    std::uint32_t next_id = 1;
    for (std::uint16_t s = 0; s < 256; ++s) {
        if (freqs[s] == 0) continue;
        pool.push_back(Node{});
        Node& n = pool.back();
        n.freq = freqs[s];
        n.min_symbol = s;
        n.symbol = static_cast<std::uint8_t>(s);
        n.leaf = true;
        n.id = next_id++;
        pq.push(&n);
    }

    if (pq.empty()) return nullptr;

    if (pq.size() == 1) {
        return pq.top();
    }

    while (pq.size() > 1) {
        Node* a = pq.top(); pq.pop();
        Node* b = pq.top(); pq.pop();

        pool.push_back(Node{});
        Node& p = pool.back();
        p.freq = a->freq + b->freq;
        p.min_symbol = std::min(a->min_symbol, b->min_symbol);
        p.leaf = false;
        p.left = a;
        p.right = b;
        p.id = next_id++;
        pq.push(&p);
    }

    return pq.top();
}

void build_codes_dfs(Node* n,
                     std::vector<std::uint8_t>& path,
                     std::array<Code, 256>& codes) {
    if (!n) return;
    if (n->leaf) {
        const std::uint16_t s = n->min_symbol;
        if (path.empty()) {
            codes[s].bits = {0};
        } else {
            codes[s].bits = path;
        }
        return;
    }
    path.push_back(0);
    build_codes_dfs(n->left, path, codes);
    path.back() = 1;
    build_codes_dfs(n->right, path, codes);
    path.pop_back();
}

std::vector<std::pair<std::string, std::uint16_t>>
make_codes_lex(const std::array<Code, 256>& codes) {
    std::vector<std::pair<std::string, std::uint16_t>> out;
    out.reserve(256);
    for (std::uint16_t s = 0; s < 256; ++s) {
        if (codes[s].bits.empty()) continue;
        std::string bits;
        bits.reserve(codes[s].bits.size());
        for (std::uint8_t b : codes[s].bits) bits.push_back(b ? '1' : '0');
        out.emplace_back(std::move(bits), s);
    }
    std::sort(out.begin(), out.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    return out;
}

std::uint16_t count_symbols(const std::array<std::uint32_t, 256>& freqs) {
    std::uint16_t n = 0;
    for (std::uint32_t f : freqs) if (f != 0) ++n;
    return n;
}

void write_header(std::ostream& os,
                  std::uint64_t original_size,
                  const std::array<std::uint32_t, 256>& freqs) {
    os.write(kMagic, 4);
    if (!os) throw std::runtime_error("Failed to write header");

    write_pod<std::uint64_t>(os, original_size);

    const std::uint16_t n = count_symbols(freqs);
    write_pod<std::uint16_t>(os, n);

    for (std::uint16_t s = 0; s < 256; ++s) {
        if (freqs[s] == 0) continue;
        const std::uint8_t sym = static_cast<std::uint8_t>(s);
        write_pod<std::uint8_t>(os, sym);
        write_pod<std::uint32_t>(os, freqs[s]);
    }
}

struct ReadHeaderResult {
    std::uint64_t original_size = 0;
    std::array<std::uint32_t, 256> freqs{};
    std::uint16_t symbol_count = 0;
};

ReadHeaderResult read_header(std::istream& is) {
    char magic[4]{};
    is.read(magic, 4);
    if (!is) throw std::runtime_error("Failed to read header");
    if (!(magic[0] == kMagic[0] && magic[1] == kMagic[1] && magic[2] == kMagic[2] && magic[3] == kMagic[3])) {
        throw std::runtime_error("Invalid archive format");
    }

    ReadHeaderResult r;
    r.original_size = read_pod<std::uint64_t>(is);
    r.symbol_count = read_pod<std::uint16_t>(is);
    r.freqs.fill(0);

    for (std::uint16_t i = 0; i < r.symbol_count; ++i) {
        const std::uint8_t sym = read_pod<std::uint8_t>(is);
        const std::uint32_t f = read_pod<std::uint32_t>(is);
        r.freqs[sym] = f;
    }

    if (r.original_size == 0) {
    } else {
        if (r.symbol_count == 0) {
            throw std::runtime_error("Corrupted archive (no symbols)");
        }
    }
    return r;
}

}

Report compress_file(const std::filesystem::path& input,
                     const std::filesystem::path& output,
                     bool verbose) {
    const std::vector<std::uint8_t> data = read_all_bytes(input);

    std::array<std::uint32_t, 256> freqs{};
    freqs.fill(0);
    for (std::uint8_t b : data) {
        ++freqs[b];
    }

    std::vector<Node> pool;
    pool.reserve(2 * 256);
    Node* root = build_tree_from_freqs(freqs, pool);

    std::array<Code, 256> codes{};
    {
        std::vector<std::uint8_t> path;
        build_codes_dfs(root, path, codes);
    }

    std::uint64_t total_bits = 0;
    for (std::uint16_t s = 0; s < 256; ++s) {
        if (freqs[s] == 0) continue;
        if (codes[s].bits.empty()) {
            throw std::runtime_error("Internal error: missing code for symbol");
        }
        total_bits += static_cast<std::uint64_t>(freqs[s]) * static_cast<std::uint64_t>(codes[s].bits.size());
    }
    const std::uint64_t compressed_bytes_est = (total_bits + 7ull) / 8ull;

    const std::uint16_t sym_count = count_symbols(freqs);
    const std::uint64_t aux = header_size_bytes(sym_count);

    std::ofstream out(output, std::ios_base::binary);
    if (!out) {
        throw std::runtime_error("Cannot open output file");
    }

    write_header(out, static_cast<std::uint64_t>(data.size()), freqs);

    BitWriter bw(out);
    for (std::uint8_t b : data) {
        const auto& cbits = codes[b].bits;
        for (std::uint8_t bit : cbits) {
            bw.write_bit(bit);
        }
    }
    bw.flush_zero_pad();

    const std::uint64_t compressed_bytes = bw.bytes_written();
    if (compressed_bytes != compressed_bytes_est) {
        throw std::runtime_error("Internal error: compressed size mismatch");
    }

    Report rep;
    rep.first_size = static_cast<std::uint64_t>(data.size());
    rep.second_size = compressed_bytes; // сжатые данные без aux
    rep.aux_size = aux;
    if (verbose) {
        rep.codes_lex = make_codes_lex(codes);
    }
    return rep;
}

Report decompress_file(const std::filesystem::path& input,
                       const std::filesystem::path& output,
                       bool verbose) {
    const auto file_size = static_cast<std::uint64_t>(std::filesystem::file_size(input));

    std::ifstream in(input, std::ios_base::binary);
    if (!in) {
        throw std::runtime_error("Cannot open input file");
    }

    const ReadHeaderResult hdr = read_header(in);
    const std::uint64_t aux = header_size_bytes(hdr.symbol_count);
    if (file_size < aux) {
        throw std::runtime_error("Corrupted archive (size too small)");
    }
    const std::uint64_t compressed_bytes = file_size - aux;

    std::vector<Node> pool;
    pool.reserve(2 * 256);
    Node* root = build_tree_from_freqs(hdr.freqs, pool);

    std::array<Code, 256> codes{};
    {
        std::vector<std::uint8_t> path;
        build_codes_dfs(root, path, codes);
    }

    std::vector<std::uint8_t> comp(static_cast<std::size_t>(compressed_bytes));
    if (!comp.empty()) {
        in.read(reinterpret_cast<char*>(comp.data()), static_cast<std::streamsize>(comp.size()));
        if (!in) {
            throw std::runtime_error("Failed to read compressed data");
        }
    }

    std::ofstream out(output, std::ios_base::binary);
    if (!out) {
        throw std::runtime_error("Cannot open output file");
    }

    if (root && root->leaf) {
        const std::uint8_t sym = root->symbol;
        const std::size_t chunk = 64 * 1024;
        std::vector<std::uint8_t> buf(std::min<std::uint64_t>(chunk, hdr.original_size), sym);

        std::uint64_t left = hdr.original_size;
        while (left > 0) {
            const std::size_t n = static_cast<std::size_t>(std::min<std::uint64_t>(left, buf.size()));
            out.write(reinterpret_cast<const char*>(buf.data()), static_cast<std::streamsize>(n));
            if (!out) throw std::runtime_error("Failed to write decompressed data");
            left -= n;
        }
    } else {
        BitReader br(comp);
        Node* cur = root;
        std::uint64_t produced = 0;

        while (produced < hdr.original_size) {
            std::uint8_t bit = 0;
            if (!br.read_bit(bit)) {
                throw std::runtime_error("Corrupted archive (unexpected end of bitstream)");
            }
            cur = (bit == 0) ? cur->left : cur->right;
            if (!cur) {
                throw std::runtime_error("Corrupted archive (invalid tree traversal)");
            }
            if (cur->leaf) {
                out.put(static_cast<char>(cur->symbol));
                if (!out) throw std::runtime_error("Failed to write decompressed data");
                ++produced;
                cur = root;
            }
        }
    }

    Report rep;
    rep.first_size = compressed_bytes;
    rep.second_size = hdr.original_size;
    rep.aux_size = aux;
    if (verbose) {
        rep.codes_lex = make_codes_lex(codes);
    }
    return rep;
}

} // namespace huffman
