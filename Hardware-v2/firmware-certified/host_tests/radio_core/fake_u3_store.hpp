// uses-cert: stamp-file GOLD 6D7D-66D7-E0BE-AEA2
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
// uses-cert: stamp GOLD 61C0-21D2-326F-EC38
class FakeU3Store final : public radio::IU3Store {
public:
    // uses-cert: stamp GOLD 3885-4305-E056-9572
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override
    {
        return file.read(offset, out);
    }

    // uses-cert: stamp GOLD E0C4-3AC5-FAAE-E5FF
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
