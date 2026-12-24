// uses-cert: stamp-file GOLD 8CEB-BC4C-E330-1F13
/// @file
/// The image file on U3 of an image built without the filesystem.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "radio/u3_store.hpp"

namespace radio_shell {

/// No volume is ever mounted: every boot uses the internal store and says
/// not_mounted. It reads nothing.
// uses-cert: stamp GOLD 7FAA-7840-D7CF-E3E0
class AbsentU3Store final : public radio::IU3Store {
public:
    /// Bus: there is nothing to read.
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override;

    /// Always NotMounted.
    [[nodiscard]] std::optional<radio::FallbackReason> unavailability()
        const override;
};

}  // namespace radio_shell
