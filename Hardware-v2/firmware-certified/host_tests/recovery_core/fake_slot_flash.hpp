// uses-cert: stamp-file GOLD 9188-4A23-1ED8-6B35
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

/// The recovery slot, 4 MB of memory.
// uses-cert: stamp GOLD 781D-5853-0CAC-222D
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

    /// Sets the block to the erased value.
    // uses-cert: stamp GOLD 3563-A6C1-C64B-A2D5
    Result erase(recovery::SlotOffset at, recovery::EraseChunk chunk) override
    {
        log_.push_back({Move::Erase, at.fromStart, chunk.length});
        const auto start = memory_.begin() + at.fromStart.value();
        std::fill(start, start + chunk.length.value(), kErased);
        return answer();
    }

    /// Copies the bytes.
    // uses-cert: stamp GOLD 98D8-C4A9-FC6E-C80C
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        const core::Size<core::bytes> length{
            static_cast<core::bytes::Rep>(data.size())};
        log_.push_back({Move::Write, at.fromStart, length});
        std::ranges::copy(data, memory_.begin() + at.fromStart.value());
        return answer();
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
    // uses-cert: stamp GOLD BF41-C803-EA1D-0F59
    const std::vector<Operation>& log() const { return log_; }

    /// Makes later writes change a byte of what they store.
    // uses-cert: stamp GOLD 25C2-2405-77A3-0796
    void corrupt(core::Size<core::bytes> at)
    {
        memory_[static_cast<std::size_t>(at.value())] = kOldFill;
    }

private:
    /// What an erase or a write answers.
    // uses-cert: stamp GOLD AD27-9CDF-6A10-7C3D
    Result answer() const
    {
        if (broken) {
            return std::unexpected(recovery::SlotFlashError::Failed);
        }
        return {};
    }

    Bytes memory_;
    std::vector<Operation> log_;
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
