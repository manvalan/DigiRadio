// uses-cert: stamp-file GOLD D366-ADC8-7438-40E9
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
// uses-cert: stamp GOLD 497A-2115-D030-881E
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
