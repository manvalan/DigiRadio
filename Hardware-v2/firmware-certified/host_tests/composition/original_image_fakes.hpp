// uses-cert: stamp-file GOLD 3241-7B28-24D2-CE7C
/// @file
/// Fakes of the tests of the original image: the slot table and the digest of
/// a slot.
#pragma once

#include <array>
#include <expected>
#include <utility>

#include "boot/original_image.hpp"
#include "boot/slot_table.hpp"
#include "fake_diag_source.hpp"
#include "original_image_test_constants.hpp"

namespace composition_test {

/// The two slots as the test sets them.
// uses-cert: stamp GOLD 4BA1-8F60-D924-4723
class FakeSlotContents final : public boot::ISlotTable {
public:
    /// What each slot holds, or why it cannot be read.
    std::array<std::expected<boot::SlotContent, boot::SlotError>,
               boot::kOtaSlotCount>
        contents{boot::SlotContent::Production, boot::SlotContent::Safe};
    /// Descriptions asked of each slot.
    std::array<int, boot::kOtaSlotCount> reads{};

    /// The chosen content.
    // uses-cert: stamp GOLD D8DF-B236-C873-E055
    [[nodiscard]] std::expected<boot::SlotInfo, boot::SlotError> describe(
        boot::SlotNumber number) override
    {
        ++reads.at(number.value());
        const auto content = contents.at(number.value());
        if (!content) {
            return std::unexpected(content.error());
        }
        return boot::SlotInfo::create(number, *content,
                                      boot::RunningState::NotRunning);
    }

    /// The first slot runs.
    // uses-cert: stamp GOLD B704-0EF4-E66B-505C
    [[nodiscard]] boot::SlotNumber runningIndex() const override
    {
        return boot::SlotNumber{0};
    }
};

/// The digest the fake answers for the slot.
// uses-cert: stamp GOLD 5772-E6EE-620E-7A32
[[nodiscard]] inline core::Sha256Digest digestOfSlot(std::uint8_t slot)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> bytes{};
    bytes.fill(static_cast<std::uint8_t>(kDigestSeed + slot));
    return core::Sha256Digest{bytes};
}

/// Answers each slot with its own digest.
// uses-cert: stamp GOLD 5B77-2DBF-7F97-F9A6
class FakeSlotDigest final : public boot::ISlotDigest {
public:
    /// Reads, from the first, that fail.
    int failures = 0;
    /// Reads made.
    mutable api_test::DiagRuns reads;

    /// The digest of the slot.
    // uses-cert: stamp GOLD 120B-DF53-B8B7-601F
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError> digestOf(
        core::SlotIndex slot) const override
    {
        reads.note();
        if (std::cmp_less_equal(reads.count, failures)) {
            return std::unexpected(boot::BootError::SlotReadFailed);
        }
        return digestOfSlot(slot.value().value());
    }
};

}  // namespace composition_test
