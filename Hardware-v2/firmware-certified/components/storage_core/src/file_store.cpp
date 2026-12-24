// uses-cert: stamp-file GOLD 79DC-DA04-19E3-0DDB
/// @file
/// Compare, check the room, write a temporary file, rename it.
#include "storage/file_store.hpp"

#include <algorithm>

namespace storage {
namespace {

/// The size of a buffer as a typed size.
// uses-cert: stamp GOLD 468C-61DA-6AE9-6033
core::Size<core::bytes> sizeOf(std::span<const std::uint8_t> data) noexcept
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(data.size())};
}

/// The failure with this error.
// uses-cert: stamp GOLD 2458-1962-DFA6-7CA7
std::unexpected<FsFileError> failed(FsFileError error) noexcept
{
    return std::unexpected{error};
}

}  // namespace

// uses-cert: stamp GOLD 0EFC-8D3B-9BEF-900D
std::expected<ReplaceOutcome, FsFileError> FileStore::replace(
    const FileName& name, std::span<const std::uint8_t> data)
{
    const auto same = requireAccepted(data).and_then(
        [&] { return holds(name, data); });
    if (!same) {
        return failed(same.error());
    }
    if (*same) {
        return ReplaceOutcome::Unchanged;
    }
    return requireRoom(name, data)
        .and_then([&] { return io_.writeTemp(name, data); })
        .and_then([&] { return io_.commitTemp(name); })
        .transform([] { return ReplaceOutcome::Written; });
}

// uses-cert: stamp GOLD FA47-82E8-85DE-DA31
std::expected<core::Size<core::bytes>, FsFileError> FileStore::read(
    const FileName& name, std::span<std::uint8_t> out) const
{
    const auto length = storedSize(name);
    if (!length) {
        return failed(length.error());
    }
    const auto bytes = static_cast<std::size_t>(length->value());
    if (bytes > out.size()) {
        return failed(FsFileError::BufferTooSmall);
    }
    return io_.readAt(name, core::Size<core::bytes>{0}, out.first(bytes));
}

// uses-cert: stamp GOLD 2E3E-5915-6FF1-DF0D
std::expected<core::Size<core::bytes>, FsFileError> FileStore::storedSize(
    const FileName& name) const
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    const auto size = io_.size(name);
    if (!size) {
        return failed(size.error());
    }
    if (!*size) {
        return failed(FsFileError::NotFound);
    }
    return **size;
}

// uses-cert: stamp GOLD 33AB-DCF7-FA3D-CBAF
std::expected<void, FsFileError> FileStore::remove(const FileName& name)
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    return io_.remove(name);
}

// uses-cert: stamp GOLD 873B-83E9-BFB0-3145
std::expected<void, FsFileError> FileStore::requireAccepted(
    std::span<const std::uint8_t> data) const
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    if (data.size() > kMaxFileBytes) {
        return failed(FsFileError::TooLarge);
    }
    return {};
}

// uses-cert: stamp GOLD A23A-B625-8F2B-039F
std::expected<bool, FsFileError> FileStore::holds(
    const FileName& name, std::span<const std::uint8_t> data)
{
    const auto size = io_.size(name);
    if (!size) {
        return failed(size.error());
    }
    if (*size != sizeOf(data)) {
        return false;
    }
    return holdsAll(name, data);
}

// uses-cert: stamp GOLD F74A-B873-A704-1C52
std::expected<bool, FsFileError> FileStore::holdsAll(
    const FileName& name, std::span<const std::uint8_t> data)
{
    std::expected<bool, FsFileError> same{true};
    for (std::size_t at = 0; same.value_or(false) && at < data.size();
         at += block_.size()) {
        const auto part =
            data.subspan(at, std::min(block_.size(), data.size() - at));
        same = holdsBlock(name, sizeOf(data.first(at)), part);
    }
    return same;
}

// uses-cert: stamp GOLD 4EAC-5E0D-30F9-4A5C
std::expected<bool, FsFileError> FileStore::holdsBlock(
    const FileName& name, core::Size<core::bytes> offset,
    std::span<const std::uint8_t> part)
{
    const auto held = std::span{block_}.first(part.size());
    const auto got = io_.readAt(name, offset, held);
    if (!got) {
        return failed(got.error());
    }
    return *got == sizeOf(part) && std::ranges::equal(held, part);
}

// uses-cert: stamp GOLD 155B-FF02-3230-D550
std::expected<void, FsFileError> FileStore::requireRoom(
    const FileName& name, std::span<const std::uint8_t> data) const
{
    const auto usage = volume_.usage();
    if (!usage) {
        return failed(FsFileError::NotMounted);
    }
    if (usage->free() < sizeOf(data) + sizeOf(data)) {
        return failed(FsFileError::Full);
    }
    return requireSlot(name);
}

// uses-cert: stamp GOLD 286F-2B9F-6474-96AA
std::expected<void, FsFileError> FileStore::requireSlot(
    const FileName& name) const
{
    const auto present = io_.size(name);
    const auto count = io_.fileCount();
    if (!present || !count) {
        return failed(FsFileError::Io);
    }
    if (!*present && count->value() >= kMaxFiles) {
        return failed(FsFileError::Full);
    }
    return {};
}

}  // namespace storage
