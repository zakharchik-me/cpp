#pragma once

#include <cstdint>
#include <cstddef>
#include <filesystem>
#include <vector>

namespace blur {

struct BMPImage {
  std::int32_t width = 0;
  std::int32_t height = 0;
  bool top_down = false;
  std::uint32_t data_offset = 0;

  std::vector<std::uint8_t> info_bytes;

  std::vector<std::uint8_t> pixels;

  std::size_t row_stride_file = 0;
};

BMPImage load_bmp24(const std::filesystem::path& path);
void save_bmp24(const BMPImage& img, const std::filesystem::path& path);

void gaussian_blur_inplace(BMPImage& img, std::size_t kernel_size);

} // namespace blur
