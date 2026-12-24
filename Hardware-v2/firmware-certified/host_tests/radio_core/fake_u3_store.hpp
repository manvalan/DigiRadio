// uses-cert: stamp-file GOLD 674E-155E-72D6-48F5
/// @file
/// Fake image file on U3: a fake store that may be out of reach.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "fake_flash_reader.hpp"
#include "radio/u3_store.hpp"

namespace radio_test {

/// The file holds the synthetic store; by default no volume is mounted.
// uses-cert: stamp GOLD 005B-35F9-2AB5-F430
class FakeU3Store final : public radio::IU3Store {
public:
    // uses-cert: stamp GOLD E1C9-518A-A62C-3948
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override
    {
        return file.read(offset, out);
    }

    // uses-cert: stamp GOLD 0449-73D0-F697-0065
    [[nodiscard]] std::optional<radio::FallbackReason> unavailability()
        const override
    {
        return why;
    }

    /// The bytes of the file.
    FakeFlashReader file;
    /// What unavailability() answers.
    std::optional<radio::FallbackReason> why{
        radio::FallbackReason::NotMounted};
};

}  // namespace radio_test
