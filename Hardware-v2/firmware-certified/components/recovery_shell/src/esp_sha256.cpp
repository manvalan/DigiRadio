// uses-cert: stamp-file GOLD 2BD2-6764-E76C-C773
/// @file
/// One digest of a block of memory.

#include "recovery_shell/esp_sha256.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD E0FD-36D8-D1A3-0815
std::optional<core::Sha256Digest> EspSha256::of(
    std::span<const std::byte> data) const
{
    const auto digest =
        hash_.begin()
            .and_then([this, data] { return hash_.add(data); })
            .and_then([this] { return hash_.finish(); });
    if (!digest) {
        return std::nullopt;
    }
    return core::Sha256Digest{*digest};
}

}  // namespace recovery_shell
