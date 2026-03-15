#include "blur.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>

namespace blur {

#pragma pack(push, 1)
struct BMPFileHeader {
    std::uint16_t magic;
    std::uint32_t file_size;
    std::uint16_t reserved1;
    std::uint16_t reserved2;
    std::uint32_t data_offset;
};
#pragma pack(pop)

static_assert(sizeof(BMPFileHeader) == 14, "BMPFileHeader must be 14 bytes");

#pragma pack(push, 1)
struct BMPInfoHeader40 {
    std::uint32_t header_size;
    std::int32_t  width;
    std::int32_t  height;
    std::uint16_t planes;
    std::uint16_t bit_count;
    std::uint32_t compression;
    std::uint32_t size_image;
    std::int32_t  x_ppm;
    std::int32_t  y_ppm;
    std::uint32_t colors_used;
    std::uint32_t colors_important;
};
#pragma pack(pop)

static_assert(sizeof(BMPInfoHeader40) == 40, "BMPInfoHeader40 must be 40 bytes");

static std::string fail_prefix(const std::filesystem::path& p) {
    return "BMP error (" + p.string() + "): ";
}

static std::size_t row_stride_24(std::size_t width) {
    const std::size_t raw = width * 3u;
    return (raw + 3u) & ~std::size_t(3u);
}

BMPImage load_bmp24(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error(fail_prefix(path) + "cannot open for reading");
    }

    BMPFileHeader fh{};
    if (!file.read(reinterpret_cast<char*>(&fh), sizeof(fh))) {
        throw std::runtime_error(fail_prefix(path) + "cannot read heedr");
    }
    if (fh.magic != 0x4D42u) {
        throw std::runtime_error(fail_prefix(path) + "not a BMP file");
    }

    const std::size_t info_size = static_cast<std::size_t>(fh.data_offset) - sizeof(BMPFileHeader);
    std::vector<std::uint8_t> info_bytes(info_size);
    if (!file.read(reinterpret_cast<char*>(info_bytes.data()), static_cast<std::streamsize>(info_bytes.size()))) {
        throw std::runtime_error(fail_prefix(path) + "cannot read info header / extra blocks");
    }
    if (info_bytes.size() < sizeof(BMPInfoHeader40)) {
        throw std::runtime_error(fail_prefix(path) + "info header too small");
    }

    BMPInfoHeader40 ih{};
    std::memcpy(&ih, info_bytes.data(), sizeof(ih));

    const bool top_down = (ih.height < 0);
    const std::int32_t w = ih.width;
    const std::int32_t h = top_down ? -ih.height : ih.height;

    const std::size_t width = static_cast<std::size_t>(w);
    const std::size_t height = static_cast<std::size_t>(h);
    const std::size_t stride_file = row_stride_24(width);

    std::error_code ec;
    const auto fsz = std::filesystem::file_size(path, ec);
    if (!ec) {
        const std::uint64_t need = static_cast<std::uint64_t>(fh.data_offset) +
                                   static_cast<std::uint64_t>(stride_file) * static_cast<std::uint64_t>(height);
        if (fsz < need) {
            throw std::runtime_error(fail_prefix(path) + "file is truncated (not enough pixel data)");
        }
    }

    if (!file.seekg(static_cast<std::streamoff>(fh.data_offset), std::ios::beg)) {
        throw std::runtime_error(fail_prefix(path) + "cannot seek to pixel data");
    }

    std::vector<std::uint8_t> pixels(width * height * 3u);
    std::vector<std::uint8_t> rowbuf(stride_file);

    for (std::size_t file_row = 0; file_row < height; ++file_row) {
        if (!file.read(reinterpret_cast<char*>(rowbuf.data()), static_cast<std::streamsize>(rowbuf.size()))) {
            throw std::runtime_error(fail_prefix(path) + "cannot read pixel row");
        }

        const std::size_t y = top_down ? file_row : (height - 1u - file_row);
        std::uint8_t* dst = pixels.data() + (y * width * 3u);

        std::memcpy(dst, rowbuf.data(), width * 3u);
    }

    BMPImage img;
    img.width = w;
    img.height = static_cast<std::int32_t>(height);
    img.top_down = top_down;
    img.data_offset = fh.data_offset;
    img.info_bytes = std::move(info_bytes);
    img.pixels = std::move(pixels);
    img.row_stride_file = stride_file;
    return img;
}

void save_bmp24(const BMPImage& img, const std::filesystem::path& path) {
    if (img.width <= 0 || img.height <= 0) {
        throw std::runtime_error("BMP error: invalid image in memory");
    }
    const std::size_t width = static_cast<std::size_t>(img.width);
    const std::size_t height = static_cast<std::size_t>(img.height);

    if (img.pixels.size() != width * height * 3u) {
        throw std::runtime_error("BMP error: pixel buffer size mismatch");
    }

    const std::size_t stride_file = row_stride_24(width);
    const std::uint32_t data_offset = sizeof(BMPFileHeader) + static_cast<std::uint32_t>(img.info_bytes.size());
    const std::uint32_t file_size = data_offset + static_cast<std::uint32_t>(stride_file * height);

    if (img.info_bytes.size() < sizeof(BMPInfoHeader40)) {
        throw std::runtime_error("BMP error: info_bytes too small to contain BITMAPINFOHEADER");
    }

    BMPInfoHeader40 ih{};
    std::memcpy(&ih, img.info_bytes.data(), sizeof(ih));

    ih.width = img.width;
    ih.height = img.top_down ? -img.height : img.height;
    ih.planes = 1u;
    ih.bit_count = 24u;
    ih.compression = 0u;
    ih.size_image = static_cast<std::uint32_t>(stride_file * height);

    std::vector<std::uint8_t> info_bytes = img.info_bytes;
    std::memcpy(info_bytes.data(), &ih, sizeof(ih));

    BMPFileHeader fh{};
    fh.magic = 0x4D42u;
    fh.file_size = file_size;
    fh.reserved1 = 0u;
    fh.reserved2 = 0u;
    fh.data_offset = data_offset;

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error(fail_prefix(path) + "cannot open ouput file");
    }

    if (!out.write(reinterpret_cast<const char*>(&fh), sizeof(fh))) {
        throw std::runtime_error(fail_prefix(path) + "cannot write file");
    }
    if (!out.write(reinterpret_cast<const char*>(info_bytes.data()), static_cast<std::streamsize>(info_bytes.size()))) {
        throw std::runtime_error(fail_prefix(path) + "cannot write info");
    }

    std::vector<std::uint8_t> rowbuf(stride_file, 0u);

    for (std::size_t file_row = 0; file_row < height; ++file_row) {
        const std::size_t y = img.top_down ? file_row : (height - 1u - file_row);
        const std::uint8_t* src = img.pixels.data() + (y * width * 3u);

        std::memcpy(rowbuf.data(), src, width * 3u);

        if (!out.write(reinterpret_cast<const char*>(rowbuf.data()), static_cast<std::streamsize>(rowbuf.size()))) {
            throw std::runtime_error(fail_prefix(path) + "cannot write pixel");
        }
    }
}

static std::vector<double> build_gaussian_kernel_1d(std::size_t ksize) {
    const std::size_t half = ksize / 2u;

    const double sigma = 0.3 * ( (static_cast<double>(ksize) - 1.0) * 0.5 - 1.0 ) + 0.8;
    const double denom = 2.0 * sigma * sigma;

    std::vector<double> k(ksize, 0.0);
    double sum = 0.0;
    for (std::size_t i = 0; i < ksize; ++i) {
        const double x = static_cast<double>(static_cast<long long>(i) - static_cast<long long>(half));
        const double v = std::exp(-(x * x) / denom);
        k[i] = v;
        sum += v;
    }
    for (double& v : k) v /= sum;
    return k;
}

static std::uint8_t clamp_to_u8(double v) {
    v = std::round(v);
    if (v < 0.0) return 0u;
    if (v > 255.0) return 255u;
    return static_cast<std::uint8_t>(v);
}

void gaussian_blur_inplace(BMPImage& img, std::size_t kernel_size) {
    if (kernel_size == 0 || (kernel_size % 2u) == 0u) {
        throw std::invalid_argument("invalid kernel size");
    }

    const std::size_t w = static_cast<std::size_t>(img.width);
    const std::size_t h = static_cast<std::size_t>(img.height);
    const std::size_t half = kernel_size / 2u;

    if (w <= 2u * half || h <= 2u * half) {
        return;
    }

    const auto k = build_gaussian_kernel_1d(kernel_size);

    const std::vector<std::uint8_t> src = img.pixels;
    std::vector<double> interm(w * h * 3u, 0.0);
    std::vector<std::uint8_t> dst = src;

    for (std::size_t y = 0; y < h; ++y) {
        for (std::size_t x = half; x + half < w; ++x) {
            const std::size_t base = (y * w + x) * 3u;
            for (std::size_t c = 0; c < 3u; ++c) {
                double acc = 0.0;
                for (std::size_t i = 0; i < kernel_size; ++i) {
                    const long long dx = static_cast<long long>(i) - static_cast<long long>(half);
                    const std::size_t xx = static_cast<std::size_t>(static_cast<long long>(x) + dx);
                    acc += k[i] * static_cast<double>(src[(y * w + xx) * 3u + c]);
                }
                interm[base + c] = acc;
            }
        }
    }

    // Vertical pass (compute only interior rows+cols)
    for (std::size_t y = half; y + half < h; ++y) {
        for (std::size_t x = half; x + half < w; ++x) {
            const std::size_t base = (y * w + x) * 3u;
            for (std::size_t c = 0; c < 3u; ++c) {
                double acc = 0.0;
                for (std::size_t i = 0; i < kernel_size; ++i) {
                    const long long dy = static_cast<long long>(i) - static_cast<long long>(half);
                    const std::size_t yy = static_cast<std::size_t>(static_cast<long long>(y) + dy);
                    acc += k[i] * interm[(yy * w + x) * 3u + c];
                }
                dst[base + c] = clamp_to_u8(acc);
            }
        }
    }

    img.pixels = std::move(dst);
    img.row_stride_file = row_stride_24(w);
}

} // namespace blur
