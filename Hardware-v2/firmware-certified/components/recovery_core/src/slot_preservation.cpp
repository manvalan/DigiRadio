// uses-cert: stamp-file GOLD DD4E-6F8C-EF1A-F977
/// @file
/// The length of the image in the slot, and its copy in memory. The length is
/// the one the layout of the image gives, so the copy is the file and no
/// more: less memory and a shorter rewrite than the whole slot.

#include "recovery/slot_preservation.hpp"

#include <array>
#include <cstdint>

#include "boot/byte_size.hpp"
#include "core/little_endian.hpp"
#include "recovery/install_gate.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

constexpr auto kCapacity =
    static_cast<std::size_t>(boot::kOtaSlotCapacityBytes.value());

/// The bytes of the slot at this place, if they are inside it and read.
template <std::size_t Length>
// uses-cert: stamp GOLD 0006-DDFC-4FD4-01C3
std::optional<std::array<std::byte, Length>> readAt(const ISlotFlash& flash,
                                                    std::size_t at)
{
    std::array<std::byte, Length> raw{};
    if (at > kCapacity - Length ||
        !flash.read(SlotOffset{boot::byteSize(at)}, raw)) {
        return std::nullopt;
    }
    return raw;
}

/// Where the segment that starts at this place ends, if it fits the slot.
// uses-cert: stamp GOLD 51C2-9E1D-134D-CB8C
std::optional<std::size_t> segmentEndIn(const ISlotFlash& flash,
                                        std::size_t at)
{
    const auto header = readAt<kSegmentHeaderBytes>(flash, at);
    if (!header) {
        return std::nullopt;
    }
    const std::span<const std::uint8_t> raw{
        reinterpret_cast<const std::uint8_t*>(header->data()), header->size()};
    const std::size_t length = core::readU32Le(raw, kSegmentLengthAt);
    const std::size_t data = at + kSegmentHeaderBytes;
    if (length > kCapacity - data) {
        return std::nullopt;
    }
    return data + length;
}

/// Where the last of these segments ends.
// uses-cert: stamp GOLD 1DF4-BC15-3662-5515
std::optional<std::size_t> segmentsEndIn(const ISlotFlash& flash,
                                         std::size_t count)
{
    if (count == 0 || count > kMaxSegments) {
        return std::nullopt;
    }
    std::optional<std::size_t> at = kImageHeaderBytes;
    for (std::size_t made = 0; at && made < count; ++made) {
        at = segmentEndIn(flash, *at);
    }
    return at;
}

/// Bytes of the file in the slot: the segments, the next edge and the
/// appended digest.
// uses-cert: stamp GOLD 9910-1BEC-B891-E503
std::optional<ImageSize> imageLengthIn(const ISlotFlash& flash)
{
    const auto header = readAt<kImageHeaderBytes>(flash, 0);
    if (!header || (*header)[kHashAppendedAt] != kHashAppended) {
        return std::nullopt;
    }
    const auto end = segmentsEndIn(
        flash, std::to_integer<std::size_t>((*header)[kSegmentCountAt]));
    if (!end) {
        return std::nullopt;
    }
    const auto length = ImageSize::make(boot::byteSize(
        *end + kChecksumAlign - (*end % kChecksumAlign) +
        core::Sha256Tag::kLength));
    if (!length) {
        return std::nullopt;
    }
    return *length;
}

}  // namespace

// uses-cert: stamp GOLD ED5F-BCA5-76AF-25BC
bool SlotPreservation::holds(const ISlotFlash& flash, const OldImage& image)
{
    const auto held = flash.fileDigest(image.size);
    return held && *held == image.digest;
}

std::expected<std::optional<OldImage>, InstallRefusal>
// uses-cert: stamp GOLD 3AF1-2C67-C6AD-3246
SlotPreservation::preserve(const InstallerPorts& ports,
                           const InstallJournal& journal)
{
    const auto old = journal.previous();
    if (journal.touched() && !(old && holds(ports.target.flash, *old))) {
        return old;
    }
    if (InstallGate::targetContent(ports.slots) == boot::SlotContent::Empty) {
        ports.target.backup.discard();
        return std::nullopt;
    }
    return copy(ports);
}

// uses-cert: stamp GOLD EE09-AE94-69F5-AEE5
std::expected<std::optional<OldImage>, InstallRefusal> SlotPreservation::copy(
    const InstallerPorts& ports)
{
    const auto failed = std::unexpected(InstallRefusal::Backup);
    const auto length = imageLengthIn(ports.target.flash);
    if (!length) {
        return failed;
    }
    ports.target.backup.reserve(
        static_cast<std::size_t>(length->value().value()));
    const auto room = ports.target.backup.room();
    if (room.empty() ||
        !ports.target.flash.read(SlotOffset{boot::byteSize(0)}, room)) {
        return failed;
    }
    const auto digest = ports.sha.of(room);
    if (!digest || !holds(ports.target.flash, {*length, *digest})) {
        return failed;
    }
    ports.target.backup.keep(*digest);
    return OldImage{*length, *digest};
}

}  // namespace recovery
