// uses-cert: stamp-file GOLD 0243-689E-59F4-4742
/// @file
/// The MIME types and the headers the board sends.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "boot_shell/content_type.hpp"

namespace boot_shell {

/// MIME type of each content type, in the order of ContentType.
constexpr std::array kMimeTypes{
    "application/json", "text/html", "application/octet-stream",
    "image/jpeg", "image/png"};

/// Header of a body compressed with gzip, such as the page of the board.
constexpr HeaderField kGzipEncoding{"Content-Encoding", "gzip"};

/// Header that has the browser ask again at every use, with the ETag, so
/// that a page that changed is never taken from its cache.
constexpr HeaderField kRevalidate{"Cache-Control", "no-cache"};

/// Request header that names the ETag of the page the browser holds.
constexpr const char* kIfNoneMatch = "If-None-Match";

/// Answer header that names the version of the page sent.
constexpr const char* kEntityTagHeader = "ETag";

/// Longest ETag value an exchange keeps, quotes included; also the longest
/// request header value headerIs() can match.
constexpr std::size_t kEntityTagMaxChars = 16;

}  // namespace boot_shell
