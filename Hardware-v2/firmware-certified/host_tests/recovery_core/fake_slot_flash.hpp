// uses-cert: stamp-file GOLD 96AB-DDB7-1ACE-B1BD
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
// uses-cert: stamp GOLD BD87-627B-9811-5839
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
// uses-cert: stamp GOLD 4F63-964D-D536-F63F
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
// uses-cert: stamp GOLD CC77-9886-3ABD-BCA8
inline recovery::ISlotFlash::Result slotFailure()
{
    return std::unexpected(recovery::SlotFlashError::Failed);
}

/// What was asked of the slot.
// uses-cert: stamp GOLD B650-895B-DC07-A264
struct SlotHistory {
    /// The operations, in order.
    std::vector<Operation> operations;
    /// Of each of them, whether a slot was named.
    std::vector<bool> named;

    /// Adds one operation.
    // uses-cert: stamp GOLD 1A65-9B07-CF03-A1D3
    void note(const Operation& asked,
              const std::optional<recovery::RecoverySlot>& slot)
    {
        operations.push_back(asked);
        named.push_back(slot.has_value());
    }
};

/// The recovery slot, 4 MB of memory.
// uses-cert: stamp GOLD B609-E0FF-330E-FE92
class FakeSlotFlash final : public recovery::ISlotFlash {
public:
    /// True when erases and writes fail.
    bool broken = false;

    /// A slot that holds these bytes at its start.
    // uses-cert: stamp GOLD A1FF-3C64-C2B1-C0F2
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
    // uses-cert: stamp GOLD 7769-F19E-1DB3-C32F
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        aimed = slot;
    }

    /// Sets the block to the erased value.
    // uses-cert: stamp GOLD 0B32-3173-0EE2-AE99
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
    // uses-cert: stamp GOLD B840-5D49-A8DD-6B48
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
    // uses-cert: stamp GOLD 1028-F06D-BC39-70CA
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        const auto start = memory_.begin() + at.fromStart.value();
        std::copy(start, start + into.size(), into.begin());
        return {};
    }

    /// What esp_partition_get_sha256 would give: the digest of the image
    /// found from its header, or what a test says instead.
    // uses-cert: stamp GOLD 661A-773B-FDAA-CCA9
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
    // uses-cert: stamp GOLD 0427-78E4-D8E8-4880
    void report(const std::expected<core::Sha256Digest,
                                    recovery::SlotFlashError>& answer)
    {
        reported_ = answer;
    }

    /// The fake digest of the first bytes.
    // uses-cert: stamp GOLD 2241-0167-1FD7-3DA6
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        const auto count = static_cast<std::size_t>(length.value().value());
        return fakeDigest(std::span(memory_).first(count));
    }

    /// What the boot path would read the slot as.
    // uses-cert: stamp GOLD FCD6-7209-7612-5AB2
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
    // uses-cert: stamp GOLD 2CC2-BF05-A607-F266
    bool holds(const Bytes& image) const
    {
        return std::equal(image.begin(), image.end(), memory_.begin());
    }

    /// The operations so far.
    // uses-cert: stamp GOLD 2793-7707-C42A-2E23
    const std::vector<Operation>& log() const
    {
        return history.operations;
    }

    /// Makes later writes change a byte of what they store.
    // uses-cert: stamp GOLD 25C2-2405-77A3-0796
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
// uses-cert: stamp GOLD 4A04-520A-2306-324F
inline Bytes oldRecoveryImage()
{
    Bytes image = recoveryImage();
    image[kBodyByte] = kOldFill;
    seal(image);
    return image;
}

}  // namespace recovery_test
