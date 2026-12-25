// uses-cert: stamp-file GOLD A19B-54EF-7BF8-70F7
/// @file
/// A slot in memory that logs what was done to it.
#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "boot/safe_image_scanner.hpp"
#include "boot/slot_info.hpp"
#include "image_fixtures.hpp"
#include "recovery/slot_flash.hpp"

namespace recovery_test {

/// What a slot operation did.
enum class Move { Erase, Write };

/// Bytes the digest of the image in memory speaks for.
// uses-cert: stamp GOLD C2C3-3B5A-D1FF-79C7
inline std::size_t coveredBytes(const Bytes& memory)
{
    std::size_t length = 0;
    for (std::size_t index = kHighByte + 1; index > 0; --index) {
        const auto at = kSegmentLengthAt + index - 1;
        length = (length << kByteBits) +
                 std::to_integer<std::size_t>(memory[at]);
    }
    const std::size_t end = kSegmentDataAt + length;
    return end + kDigestLength / 2 - (end % (kDigestLength / 2));
}

/// One logged operation.
// uses-cert: stamp GOLD 7C7D-4FED-BD7C-BA9F
struct Operation {
    /// The kind, where and how much.
    /// Erase or write.
    Move move;
    /// Where.
    core::Size<core::bytes> at;
    /// How many bytes.
    core::Size<core::bytes> length;

    /// Same operation.
    bool operator==(const Operation&) const = default;
};

/// The answer of an erase or a write that fails.
// uses-cert: stamp GOLD B6B2-495A-C031-304E
inline recovery::ISlotFlash::Result slotFailure()
{
    return std::unexpected(recovery::SlotFlashError::Failed);
}

/// What was asked of the slot.
// uses-cert: stamp GOLD 2DCA-1FB1-0402-B142
struct SlotHistory {
    /// The operations, in order.
    std::vector<Operation> operations;
    /// Of each of them, whether a slot was named.
    std::vector<bool> named;

    /// Adds one operation.
    // uses-cert: stamp GOLD 8B11-0734-F3EB-7547
    void note(const Operation& asked,
              const std::optional<recovery::RecoverySlot>& slot)
    {
        operations.push_back(asked);
        named.push_back(slot.has_value());
    }
};

/// The recovery slot, 4 MB of memory.
// uses-cert: stamp GOLD F1D8-2F86-69D9-B0C4
class FakeSlotFlash final : public recovery::ISlotFlash {
public:
    /// True when erases and writes fail.
    bool broken = false;

    /// A slot that holds these bytes at its start.
    // uses-cert: stamp GOLD 7C7A-3AE4-81ED-A4B0
    explicit FakeSlotFlash(const Bytes& held = Bytes())
        : memory_(kSlotLength, kErased)
    {
        std::ranges::copy(held, memory_.begin());
    }

    /// The slot the installer named last, if any.
    std::optional<recovery::RecoverySlot> aimed;
    /// The erases and writes asked.
    SlotHistory history;

    /// Keeps the named slot.
    // uses-cert: stamp GOLD 4FC8-8EAA-B8B5-D81A
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        aimed = slot;
    }

    /// Sets the block to the erased value.
    // uses-cert: stamp GOLD 2258-3DE4-CCF7-D9E6
    Result erase(recovery::SlotOffset at, recovery::EraseChunk chunk) override
    {
        history.note({Move::Erase, at.fromStart, chunk.length}, aimed);
        const auto start = memory_.begin() + at.fromStart.value();
        std::fill(start, start + chunk.length.value(), kErased);
        if (broken) {
            return slotFailure();
        }
        return {};
    }

    /// Copies the bytes.
    // uses-cert: stamp GOLD 5BBE-7792-2B8E-B7D1
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        const core::Size<core::bytes> length{
            static_cast<core::bytes::Rep>(data.size())};
        history.note({Move::Write, at.fromStart, length}, aimed);
        std::ranges::copy(data, memory_.begin() + at.fromStart.value());
        if (broken) {
            return slotFailure();
        }
        return {};
    }

    /// The bytes at that place.
    // uses-cert: stamp GOLD 7F51-E4DF-74B9-645C
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        const auto start = memory_.begin() + at.fromStart.value();
        std::copy(start, start + into.size(), into.begin());
        return {};
    }

    /// What esp_partition_get_sha256 would give: the digest of the image
    /// found from its header, or what a test says instead.
    // uses-cert: stamp GOLD 21EA-9424-7576-1CBB
    std::expected<core::Sha256Digest, recovery::SlotFlashError> imageDigest()
        const override
    {
        if (reported_) {
            return *reported_;
        }
        const std::size_t covered = coveredBytes(memory_);
        if (covered > memory_.size()) {
            return std::unexpected(recovery::SlotFlashError::Failed);
        }
        return fakeDigest(std::span(memory_).first(covered));
    }

    /// Makes imageDigest() answer this.
    // uses-cert: stamp GOLD 6E88-9F3F-E684-F15E
    void report(const std::expected<core::Sha256Digest,
                                    recovery::SlotFlashError>& answer)
    {
        reported_ = answer;
    }

    /// The fake digest of the first bytes.
    // uses-cert: stamp GOLD 4AE0-D784-683B-0C19
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        const auto count = static_cast<std::size_t>(length.value().value());
        return fakeDigest(std::span(memory_).first(count));
    }

    /// What the boot path would read the slot as.
    // uses-cert: stamp GOLD DA2A-6D73-4241-FEE6
    boot::SlotContent describe() const
    {
        const auto magic =
            std::span(memory_).subspan(kDescriptorAt, kDescriptorBytes.size());
        if (!std::ranges::equal(magic, kDescriptorBytes)) {
            return boot::SlotContent::Empty;
        }
        boot::SafeImageScanner scanner;
        scanner.feed({reinterpret_cast<const std::uint8_t*>(memory_.data()),
                      memory_.size()});
        return scanner.found() ? boot::SlotContent::Safe
                               : boot::SlotContent::Production;
    }

    /// True when the slot starts with exactly these bytes.
    // uses-cert: stamp GOLD BCB6-792E-CC3A-0EF3
    bool holds(const Bytes& image) const
    {
        return std::equal(image.begin(), image.end(), memory_.begin());
    }

    /// The operations so far.
    // uses-cert: stamp GOLD D7FA-8088-6BDF-AD92
    const std::vector<Operation>& log() const
    {
        return history.operations;
    }

    /// Makes later writes change a byte of what they store.
    // uses-cert: stamp GOLD 641D-C844-60F6-C571
    void corrupt(core::Size<core::bytes> at)
    {
        memory_[static_cast<std::size_t>(at.value())] = kOldFill;
    }

private:
    Bytes memory_;
    std::optional<std::expected<core::Sha256Digest, recovery::SlotFlashError>>
        reported_;
};

/// The recovery image a slot held before: a different, older one.
// uses-cert: stamp GOLD 9255-1A06-8ED9-9EA0
inline Bytes oldRecoveryImage()
{
    Bytes image = recoveryImage();
    image[kBodyByte] = kOldFill;
    seal(image);
    return image;
}

}  // namespace recovery_test
