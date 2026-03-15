#include <boost/asio.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/thread_pool.hpp>

#include <opencv2/opencv.hpp>

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <csignal>
#include <mutex>
#include <algorithm>

#include "image.h"
#include "proto/request.pb.h"
#include "proto/response.pb.h"

namespace mse {

namespace {

using boost::asio::ip::tcp;

constexpr std::size_t kMaxRequestSize = 64u * 1024u * 1024u;
constexpr std::size_t kReadChunkSize  = 32u * 1024u;

inline std::mutex g_cache_mtx;
inline bool g_cache_valid = false;
inline std::string g_cache_req_bytes;
inline std::string g_cache_payload;

inline std::string detect_image_ext(const std::string &bytes) {
  static constexpr unsigned char kPngSig[8] = {0x89, 0x50, 0x4E, 0x47,
                                              0x0D, 0x0A, 0x1A, 0x0A};
  if (bytes.size() >= 8 &&
      std::memcmp(bytes.data(), kPngSig, sizeof(kPngSig)) == 0) {
    return ".png";
  }
  if (bytes.size() >= 3 &&
      static_cast<unsigned char>(bytes[0]) == 0xFF &&
      static_cast<unsigned char>(bytes[1]) == 0xD8 &&
      static_cast<unsigned char>(bytes[2]) == 0xFF) {
    return ".jpg";
  }

  return ".png";
}

inline cv::Mat decode_image(const std::string &bytes) {
  std::vector<uchar> buf(bytes.begin(), bytes.end());
  if (buf.empty()) return {};
  return cv::imdecode(buf, cv::IMREAD_COLOR);
}

inline bool encode_image(const cv::Mat &img, const std::string &ext,
                         std::string &out_bytes) {
  std::vector<uchar> out;
  std::vector<int> params;

  if (ext == ".jpg" || ext == ".jpeg") {
    params = {cv::IMWRITE_JPEG_QUALITY, 95};
  } else if (ext == ".png") {
    params = {cv::IMWRITE_PNG_COMPRESSION, 0};
  }

  if (!cv::imencode(ext, img, out, params)) return false;

  out_bytes.assign(reinterpret_cast<const char*>(out.data()), out.size());
  return true;
}

} // namespace

class Session final : public std::enable_shared_from_this<Session> {
public:
  Session(tcp::socket socket, boost::asio::thread_pool &workers)
      : socket_(std::move(socket)),
        strand_(socket_.get_executor()),
        workers_(workers) {
    boost::system::error_code ec;
    socket_.set_option(tcp::no_delay(true), ec);
    socket_.set_option(boost::asio::socket_base::keep_alive(true), ec);
  }

  void start() { do_read(); }

private:
  void do_read() {
    auto self = shared_from_this();
    socket_.async_read_some(
        boost::asio::buffer(chunk_),
        boost::asio::bind_executor(
            strand_,
            [self](const boost::system::error_code &ec, std::size_t n) {
              if (ec) {
                self->close();
                return;
              }

              if (self->inbuf_.size() + n > kMaxRequestSize) {
                self->close();
                return;
              }

              self->inbuf_.insert(self->inbuf_.end(),
                                  self->chunk_.data(),
                                  self->chunk_.data() + n);

              img_server::Request req;
              const bool ok = req.ParseFromArray(
                  self->inbuf_.data(),
                  static_cast<int>(self->inbuf_.size()));

              if (!ok) {
                self->do_read();
                return;
              }

              self->handle_request(std::move(req));
            }));
  }

  void handle_request(img_server::Request req) {
    auto self = shared_from_this();

    std::string req_bytes;
    const bool req_ser_ok = req.SerializeToString(&req_bytes);

    if (req_ser_ok) {
      std::lock_guard<std::mutex> lk(g_cache_mtx);
      if (g_cache_valid && g_cache_req_bytes == req_bytes) {
        std::string payload = g_cache_payload;
        boost::asio::post(self->strand_, [self, payload = std::move(payload)]() mutable {
          self->do_write(std::move(payload));
        });
        return;
      }
    }

    boost::asio::post(workers_, [self,
                                req = std::move(req),
                                req_bytes = std::move(req_bytes),
                                req_ser_ok]() mutable {
      std::int32_t dx = 0, dy = 0;
      std::string text;
      if (req.has_watermark()) {
        dx = req.watermark().dx();
        dy = req.watermark().dy();
        text = req.watermark().text();
      }

      img_server::Response resp;

      for (int i = 0; i < req.images_size(); ++i) {
        const std::string &in_bytes = req.images(i);
        if (in_bytes.empty()) continue;

        cv::Mat img = decode_image(in_bytes);
        if (img.empty()) {
          continue;
        }

        if (!text.empty()) {
          try {
            add_watermark(img, dx, dy, text);
          } catch (...) {
            continue;
          }
        }

        std::string out_bytes;
        const std::string ext = detect_image_ext(in_bytes);
        if (!encode_image(img, ext, out_bytes)) {
          if (!encode_image(img, ".png", out_bytes)) {
            continue;
          }
        }

        resp.add_images(std::move(out_bytes));
      }

      std::string payload;
      if (!resp.SerializeToString(&payload)) {
        boost::asio::post(self->strand_, [self]() { self->close(); });
        return;
      }

      if (req_ser_ok) {
        std::lock_guard<std::mutex> lk(g_cache_mtx);
        g_cache_req_bytes = std::move(req_bytes);
        g_cache_payload   = payload;
        g_cache_valid     = true;
      }

      boost::asio::post(self->strand_, [self, payload = std::move(payload)]() mutable {
        self->do_write(std::move(payload));
      });
    });
  }

  void do_write(std::string payload) {
    outbuf_ = std::move(payload);

    auto self = shared_from_this();

    if (outbuf_.empty()) {
      self->close();
      return;
    }

    boost::asio::async_write(
        socket_, boost::asio::buffer(outbuf_),
        boost::asio::bind_executor(
            strand_,
            [self](const boost::system::error_code &ec, std::size_t) {
              (void)ec;
              self->close();
            }));
  }

  void close() {
    boost::system::error_code ignored;
    socket_.shutdown(tcp::socket::shutdown_both, ignored);
    socket_.close(ignored);
  }

private:
  tcp::socket socket_;
  boost::asio::strand<boost::asio::any_io_executor> strand_;
  boost::asio::thread_pool &workers_;

  std::array<std::uint8_t, kReadChunkSize> chunk_{};
  std::vector<std::uint8_t> inbuf_;
  std::string outbuf_;
};

class Server final {
public:
  Server(boost::asio::io_context &io, std::uint16_t port, std::size_t worker_threads)
      : io_(io),
        acceptor_(io_, tcp::endpoint(tcp::v4(), port)),
        workers_(worker_threads) {
    boost::system::error_code ec;
    acceptor_.set_option(boost::asio::socket_base::reuse_address(true), ec);
    do_accept();
  }

  ~Server() { workers_.join(); }

private:
  void do_accept() {
    acceptor_.async_accept([this](const boost::system::error_code &ec, tcp::socket socket) {
      if (!ec) {
        std::make_shared<Session>(std::move(socket), workers_)->start();
      }
      do_accept();
    });
  }

private:
  boost::asio::io_context &io_;
  tcp::acceptor acceptor_;
  boost::asio::thread_pool workers_;
};

} // namespace mse

int main(int argc, char **argv) {
  std::signal(SIGPIPE, SIG_IGN);

  GOOGLE_PROTOBUF_VERIFY_VERSION;

  if (argc != 2) {
    std::cerr << "Usage: ./img_server <port>\n";
    return 1;
  }

  std::uint16_t port = 0;
  try {
    const int p = std::stoi(argv[1]);
    if (p <= 0 || p > 65535) throw std::out_of_range("port");
    port = static_cast<std::uint16_t>(p);
  } catch (...) {
    std::cerr << "Invalid port: " << argv[1] << "\n";
    return 1;
  }

  try {
    boost::asio::io_context io;

    const unsigned hc = std::max(1u, std::thread::hardware_concurrency());
    const std::size_t worker_threads = std::min<std::size_t>(hc, 8u);

	cv::setNumThreads(1);
	cv::setUseOptimized(true);
    mse::Server server(io, port, worker_threads);

    const std::size_t io_threads = std::min<std::size_t>(2u, hc);
    std::vector<std::thread> threads;
    threads.reserve(io_threads);

    for (std::size_t i = 0; i < io_threads; ++i) {
      threads.emplace_back([&io]() { io.run(); });
    }
    for (auto &t : threads) t.join();
  } catch (const std::exception &e) {
    std::cerr << "Fatal error: " << e.what() << "\n";
    google::protobuf::ShutdownProtobufLibrary();
    return 1;
  }

  google::protobuf::ShutdownProtobufLibrary();
  return 0;
}
