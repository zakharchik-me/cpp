#pragma once

#include <opencv2/opencv.hpp>

#include <cstdint>
#include <string>

namespace mse
{

void add_watermark(cv::Mat & img,std::int32_t dx, std::int32_t dy, const std::string & text);

} // namespace mse
