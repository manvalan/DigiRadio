// uses-cert: stamp-file GOLD 76CE-438F-0DE0-592C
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
// uses-cert: stamp GOLD B3A4-4999-42BB-5C03
[[nodiscard]] constexpr const char* mimeTypeOf(ContentType type) noexcept
{
    return kMimeTypes[std::to_underlying(type)];
}

}  // namespace boot_shell
