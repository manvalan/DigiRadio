// uses-cert: stamp-file GOLD B6EA-892B-30BF-F5D6
/// @file
/// The page of the board, as the ESP-IDF build embeds it in flash.
#pragma once

#include <cstddef>
#include <span>

namespace net_shell {

/// The bytes of www/index.html.gz. They live in flash for the whole run, so
/// the composition root passes them to the ApiServer as they are.
[[nodiscard]] std::span<const std::byte> boardPage() noexcept;

}  // namespace net_shell
