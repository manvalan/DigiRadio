// uses-cert: stamp-file GOLD 48C5-4D9E-D02C-EAE1
/// @file
/// The stream writer: room and refusals at begin, CRC-32 while appending,
/// read-back before the rename.
#include "storage/fs_file_writer.hpp"

#include <algorithm>

namespace storage {
namespace {

/// The size of a buffer as a typed size.
// uses-cert: stamp GOLD 8EDE-715C-F38A-4C59
core::Size<core::bytes> sizeOf(std::span<const std::uint8_t> data) noexcept
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(data.size())};
}

/// The bytes of a block of room bytes that are left after done.
// uses-cert: stamp GOLD C08F-4D5C-886C-7F12
std::size_t blockAfter(core::Size<core::bytes> done,
                       core::Size<core::bytes> total, std::size_t room)
{
    return std::min(room, static_cast<std::size_t>((total - done).value()));
}

}  // namespace

// uses-cert: stamp GOLD 1419-74EA-FC88-58FD
std::expected<void, FsFileError> FsFileWriter::begin(
    const FileName& name, core::Size<core::bytes> total)
{
    const auto hold = parts_.access.hold();
    if (pending_) {
        return std::unexpected{FsFileError::WriterBusy};
    }
    if (const auto why = blocked()) {
        return std::unexpected{*why};
    }
    const auto opened = requireRoom(parts_.room, name, total).and_then(
        [&] { return parts_.access.noted(parts_.temp.begin(name)); });
    if (opened) {
        pending_.emplace(PendingFile{.name = name, .total = total,
                                     .written = core::Size<core::bytes>{0},
                                     .crc = {}});
    }
    return opened;
}

// uses-cert: stamp GOLD B554-A972-0E76-9FC9
std::expected<void, FsFileError> FsFileWriter::append(
    std::span<const std::uint8_t> data)
{
    const auto hold = parts_.access.hold();
    if (!pending_) {
        return std::unexpected{FsFileError::NotOpen};
    }
    if (const auto why = appendRefusal(data)) {
        return dropped(*why);
    }
    const auto added = parts_.access.noted(parts_.temp.append(data));
    if (!added) {
        return dropped(added.error());
    }
    pending_->crc.update(data);
    pending_->written = pending_->written + sizeOf(data);
    return {};
}

// uses-cert: stamp GOLD 9AC6-1A21-6D58-7BCE
std::expected<void, FsFileError> FsFileWriter::commit()
{
    const auto hold = parts_.access.hold();
    if (!pending_) {
        return std::unexpected{FsFileError::NotOpen};
    }
    const auto done = verified().and_then(
        [&] { return parts_.access.noted(parts_.temp.commit()); });
    if (!done) {
        return dropped(done.error());
    }
    pending_.reset();
    publishUsage();
    return {};
}

// uses-cert: stamp GOLD 35F9-99AC-EF3D-8471
void FsFileWriter::abort() noexcept
{
    const auto hold = parts_.access.hold();
    static_cast<void>(dropped(FsFileError::NotOpen));
}

// uses-cert: stamp GOLD DEA4-CA29-71C9-BCED
std::optional<FsFileError> FsFileWriter::blocked() const
{
    if (!parts_.access.mounted()) {
        return FsFileError::NotMounted;
    }
    if (parts_.ota.activity() == OtaActivity::Running) {
        return FsFileError::OtaRunning;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 716B-D23B-CDCC-0B1A
std::optional<FsFileError> FsFileWriter::appendRefusal(
    std::span<const std::uint8_t> data) const
{
    if (const auto why = blocked()) {
        return why;
    }
    if (pending_->written + sizeOf(data) > pending_->total) {
        return FsFileError::TooLarge;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 51FA-F3E4-B094-5394
std::expected<void, FsFileError> FsFileWriter::verified()
{
    if (const auto why = blocked()) {
        return std::unexpected{*why};
    }
    if (pending_->written != pending_->total) {
        return std::unexpected{FsFileError::VerifyFailed};
    }
    const std::uint32_t expected = pending_->crc.value();
    return parts_.access.noted(parts_.temp.sync())
        .and_then([&] { return readBackCrc(); })
        .and_then([&](std::uint32_t back) -> std::expected<void, FsFileError> {
            if (back != expected) {
                return std::unexpected{FsFileError::VerifyFailed};
            }
            return {};
        });
}

// uses-cert: stamp GOLD 843B-F712-E157-68FD
std::expected<std::uint32_t, FsFileError> FsFileWriter::readBackCrc()
{
    Crc32 back;
    for (core::Size<core::bytes> at{0}; at < pending_->total;) {
        const auto part = std::span{block_}.first(
            blockAfter(at, pending_->total, block_.size()));
        const auto got = parts_.access.noted(parts_.temp.readAt(at, part));
        if (!got) {
            return std::unexpected{got.error()};
        }
        if (*got != sizeOf(part)) {
            return std::unexpected{FsFileError::VerifyFailed};
        }
        back.update(part);
        at = at + sizeOf(part);
    }
    return back.value();
}

// uses-cert: stamp GOLD 57EB-70C8-2C7B-ECD6
std::unexpected<FsFileError> FsFileWriter::dropped(FsFileError why) noexcept
{
    if (pending_) {
        parts_.temp.abort();
        pending_.reset();
    }
    return std::unexpected{why};
}

// uses-cert: stamp GOLD CBCD-F1B5-7CC5-E836
void FsFileWriter::publishUsage() const
{
    FsSnapshot now = parts_.access.box().read();
    if (const auto usage = parts_.room.volume.usage()) {
        now.usage = *usage;
    }
    parts_.access.box().publish(now);
}

}  // namespace storage
