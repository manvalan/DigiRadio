// uses-cert: stamp-file GOLD 1217-90D9-6AE9-10C8
/// @file
/// The stream writer: room and refusals at begin, CRC-32 while appending,
/// read-back before the rename.
#include "storage/fs_file_writer.hpp"

#include <algorithm>

namespace storage {
namespace {

/// The size of a buffer as a typed size.
// uses-cert: stamp GOLD 2AE1-B43F-EDB1-A533
core::Size<core::bytes> sizeOf(std::span<const std::uint8_t> data) noexcept
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(data.size())};
}

/// The bytes of a block of room bytes that are left after done.
// uses-cert: stamp GOLD A60A-F808-790C-BC68
std::size_t blockAfter(core::Size<core::bytes> done,
                       core::Size<core::bytes> total, std::size_t room)
{
    return std::min(room, static_cast<std::size_t>((total - done).value()));
}

}  // namespace

// uses-cert: stamp GOLD AEA1-5987-BBD1-9E4B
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

// uses-cert: stamp GOLD A6C4-F80C-4F22-44C8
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

// uses-cert: stamp GOLD 5016-C31C-1960-BDC3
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

// uses-cert: stamp GOLD 2297-A147-6EF7-5F44
void FsFileWriter::abort() noexcept
{
    const auto hold = parts_.access.hold();
    static_cast<void>(dropped(FsFileError::NotOpen));
}

// uses-cert: stamp GOLD 3795-CD9B-4674-807E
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

// uses-cert: stamp GOLD E6F0-D706-8C6A-D3FA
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

// uses-cert: stamp GOLD 102C-EC7A-9D75-FA33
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

// uses-cert: stamp GOLD 8683-860F-5FA0-EDF7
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

// uses-cert: stamp GOLD 6AF4-F866-D38C-3B76
std::unexpected<FsFileError> FsFileWriter::dropped(FsFileError why) noexcept
{
    if (pending_) {
        parts_.temp.abort();
        pending_.reset();
    }
    return std::unexpected{why};
}

// uses-cert: stamp GOLD 94E1-5AD9-7827-ADF0
void FsFileWriter::publishUsage() const
{
    FsSnapshot now = parts_.access.box().read();
    if (const auto usage = parts_.room.volume.usage()) {
        now.usage = *usage;
    }
    parts_.access.box().publish(now);
}

}  // namespace storage
