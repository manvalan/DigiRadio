// uses-cert: stamp-file GOLD AE25-584F-AF0A-294D
/// @file
/// State of a network link.
#pragma once

#include <cstdint>

namespace core {

/// Whether the Wi-Fi link carries traffic.
enum class LinkState : std::uint8_t {
    /// Not connected.
    Down,
    /// Connected.
    Up
};

}  // namespace core
