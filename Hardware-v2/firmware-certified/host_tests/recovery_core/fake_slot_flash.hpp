// uses-cert: stamp-file GOLD 0C04-9BEC-F885-7FC7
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
// uses-cert: stamp GOLD CD66-AEE8-5800-E501
class FakeSlotFlash final : public recovery::ISlotFlash {
public:
    /// A slot that holds these bytes at its start.
    // uses-cert: stamp GOLD A1FF-3C64-C2B1-C0F2
    explicit FakeSlotFlash(const Bytes& held = Bytes())
        : memory_(kSlotLength, kErased)
    {
        std::ranges::copy(held, memory_.begin());
    }

    /// Sets the block to the erased value.
    // uses-cert: stamp GOLD 021A-16D1-4DED-D372
    Result erase(recovery::SlotOffset at, recovery::EraseChunk chunk) override
    {
        log_.push_back({Move::Erase, at.fromStart, chunk.length});
        const auto start = memory_.begin() + at.fromStart.value();
        std::fill(start, start + chunk.length.value(), kErased);
        return outcome();
    }

    /// Copies the bytes.
    // uses-cert: stamp GOLD 2759-1721-041B-1BE5
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        const core::Size<core::bytes> length{
            static_cast<core::bytes::Rep>(data.size())};
        log_.push_back({Move::Write, at.fromStart, length});
        std::ranges::copy(data, memory_.begin() + at.fromStart.value());
        return outcome();
    }

    /// The fake digest of the first bytes.
    // uses-cert: stamp GOLD 2AAE-0AE5-5D35-5335
    std::expected<core::Sha256Digest, recovery::SlotFlashError> digest(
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

    /// Makes every later erase and write fail.
    // uses-cert: stamp GOLD EA17-C809-6C6F-B524
    void breakDown() { broken_ = true; }

    /// Makes later writes change a byte of what they store.
    // uses-cert: stamp GOLD 25C2-2405-77A3-0796
    void corrupt(core::Size<core::bytes> at)
    {
        memory_[static_cast<std::size_t>(at.value())] = kOldFill;
    }

private:
    /// What an erase or a write answers.
    // uses-cert: stamp GOLD 56AD-DE8D-0A09-A353
    Result outcome() const
    {
        if (broken_) {
            return std::unexpected(recovery::SlotFlashError::Failed);
        }
        return {};
    }

    Bytes memory_;
    std::vector<Operation> log_;
    bool broken_ = false;
};

/// The recovery image a slot held before: a different, older one.
// uses-cert: stamp GOLD 6548-E92C-748D-7E67
inline Bytes oldRecoveryImage()
{
    Bytes image = recoveryImage();
    image[kBodyByte] = kOldFill;
    return image;
}

}  // namespace recovery_test
