// uses-cert: stamp-file GOLD C1F2-2853-11C3-A32E
/// @file
/// The MIME types and the headers the board sends.
#pragma once

#include <array>

#include "boot_shell/content_type.hpp"

namespace boot_shell {

/// MIME type of each content type, in the order of ContentType.
constexpr std::array kMimeTypes{
    "application/json", "text/html", "application/octet-stream",
    "image/jpeg", "image/png"};

/// Header of a body compressed with gzip, such as the page of the board.
constexpr HeaderField kGzipEncoding{"Content-Encoding", "gzip"};

}  // namespace boot_shell
