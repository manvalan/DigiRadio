// uses-cert: stamp-file GOLD 6B6F-BECB-4FEF-28C0
/// @file
/// One search of the original image, published under the lock.

#include "composition/original_image_job.hpp"

#include <algorithm>

namespace composition {

namespace {

/// Marks the slots whose content is known to be the safe image.
// uses-cert: stamp GOLD D88D-0108-BB73-0598
void markOrigins(
    const std::array<std::optional<boot::SlotContent>, boot::kOtaSlotCount>&
        contents,
    boot::OriginalImage& found)
{
    std::ranges::transform(
        contents, found.origins.begin(), [](const auto& content) {
            return content == boot::SlotContent::Safe
                       ? boot::SlotOrigin::Original
                       : boot::SlotOrigin::Other;
        });
}

}  // namespace

// uses-cert: stamp GOLD 673D-B549-8332-EC4F
OriginalImageJob::OriginalImageJob(boot::ISlotTable& slots,
                                   const boot::ISlotDigest& digest) noexcept
    : slots_(slots), digest_(digest)
{
}

// uses-cert: stamp GOLD F9BC-6033-EA34-798F
void OriginalImageJob::run()
{
    if (!pending()) {
        return;
    }
    readContents();
    boot::OriginalImage next = known();
    markOrigins(contents_, next);
    readDigest(next);
    {
        const std::scoped_lock lock(mutex_);
        found_ = next;
    }
    attemptsLeft_ = isComplete(next) ? 0 : attemptsLeft_ - 1;
}

// uses-cert: stamp GOLD 4F72-88CF-09D6-8E3D
boot::OriginalImage OriginalImageJob::known() const
{
    const std::scoped_lock lock(mutex_);
    return found_;
}

// uses-cert: stamp GOLD 711A-3375-F4A6-267C
bool OriginalImageJob::pending() const noexcept
{
    return attemptsLeft_ != 0;
}

// uses-cert: stamp GOLD 30BC-05C4-C37D-184B
void OriginalImageJob::readContents()
{
    for (std::uint8_t index = 0; index < boot::kOtaSlotCount; ++index) {
        if (contents_[index]) {
            continue;
        }
        const auto slot = slots_.describe(boot::SlotNumber{index});
        if (slot) {
            contents_[index] = slot->content();
        }
    }
}

/// Only the first original slot is hashed, and never twice.
// uses-cert: stamp GOLD FD7F-132B-5513-C124
void OriginalImageJob::readDigest(boot::OriginalImage& found) const
{
    const auto* first = std::ranges::find(found.origins,
                                          boot::SlotOrigin::Original);
    if (found.digest || first == found.origins.end()) {
        return;
    }
    const auto index = core::SlotIndex::make(core::Id<core::SlotTag>{
        static_cast<std::uint8_t>(first - found.origins.begin())});
    if (!index) {
        return;
    }
    const auto read = digest_.digestOf(*index);
    if (read) {
        found.digest = *read;
    }
}

// uses-cert: stamp GOLD B4EA-DBF1-1DCF-6E31
bool OriginalImageJob::isComplete(const boot::OriginalImage& found) const
{
    const bool allRead = std::ranges::all_of(
        contents_, [](const auto& content) { return content.has_value(); });
    const bool hasOriginal =
        std::ranges::contains(found.origins, boot::SlotOrigin::Original);
    return allRead && (found.digest || !hasOriginal);
}

}  // namespace composition
