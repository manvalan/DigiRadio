// uses-cert: stamp-file GOLD F1DF-8834-64AE-3D47
/// @file
/// Mapping of a content type to its MIME type. It names no ESP-IDF type, so
/// the host tests cover it.
#pragma once

#include <utility>

#include "boot_shell/content_constants.hpp"
#include "boot_shell/content_type.hpp"

namespace boot_shell {

static_assert(kMimeTypes.size() ==
                  std::to_underlying(ContentType::Png) + 1,
              "every content type needs its MIME type");

/// MIME type of the content type, a string with static storage.
// uses-cert: stamp GOLD 8636-7801-C891-E7CB
[[nodiscard]] constexpr const char* mimeTypeOf(ContentType type) noexcept
{
    return kMimeTypes[std::to_underlying(type)];
}

}  // namespace boot_shell
