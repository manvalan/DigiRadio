// uses-cert: stamp-file GOLD 6961-D62C-9C6B-BA14
/// @file
/// The pages of the radio, as the ESP-IDF build embeds them in flash.
#pragma once

#include <cstddef>
#include <span>

namespace net_shell {

/// The bytes of www/index.html.gz. They live in flash for the whole run, so
/// the composition root passes them to the ApiServer as they are.
[[nodiscard]] std::span<const std::byte> boardPage() noexcept;

/// The bytes of update.html.gz, built from www/update.html; in flash as
/// boardPage().
[[nodiscard]] std::span<const std::byte> updatePage() noexcept;

}  // namespace net_shell
