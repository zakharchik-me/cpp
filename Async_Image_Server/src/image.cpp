#include "image.h"

namespace mse
{

void add_watermark(cv::Mat & img, const std::int32_t dx, const std::int32_t dy, const std::string & text)
{
  const auto font_face = cv::FONT_HERSHEY_SIMPLEX;
  const auto font_scale = 1.0;
  const auto thickness = 2;
  auto baseline = 0;
  const auto text_size = cv::getTextSize(text, font_face, font_scale, thickness, &baseline);
  const auto x = img.cols - text_size.width - dx;
  const auto y = img.rows - text_size.height - dy;
  cv::putText(img, text, cv::Point(x, y), font_face, font_scale, cv::Scalar(255, 255, 255), thickness);
}

} // namespace mse
