// uses-cert: stamp-file GOLD 4152-1834-E93B-6233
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
