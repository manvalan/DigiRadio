// uses-cert: stamp-file GOLD F7F9-4FF3-6A72-C3C7
/// @file
/// Compare, check the room, write a temporary file, rename it.
#include "storage/file_store.hpp"

#include <algorithm>

#include "storage/file_room.hpp"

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

// uses-cert: stamp GOLD 7AC2-8B57-609F-7B4E
std::expected<ReplaceOutcome, FsFileError> FileStore::replace(
    const FileName& name, std::span<const std::uint8_t> data)
{
    const auto same = requireMounted().and_then(
        [&] { return holds(name, data); });
    if (!same) {
        return failed(same.error());
    }
    if (*same) {
        return ReplaceOutcome::Unchanged;
    }
    return requireRoom({.io = io_, .volume = volume_}, name, sizeOf(data))
        .and_then([&] { return io_.writeTemp(name, data); })
        .and_then([&] { return io_.commitTemp(name); })
        .transform([] { return ReplaceOutcome::Written; });
}

// uses-cert: stamp GOLD FD35-5C65-65CE-2106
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

// uses-cert: stamp GOLD 7CD2-9D3D-4D9B-9497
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

// uses-cert: stamp GOLD 2451-6070-D504-40E4
std::expected<void, FsFileError> FileStore::remove(const FileName& name)
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    return io_.remove(name);
}

// uses-cert: stamp GOLD 2FA9-3FEA-9C83-82B2
std::expected<void, FsFileError> FileStore::requireMounted() const
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    return {};
}

// uses-cert: stamp GOLD A4A3-F5DF-DF63-28C6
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

// uses-cert: stamp GOLD B477-B54D-3A88-D9BE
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

// uses-cert: stamp GOLD 78AE-0BE6-BE27-8122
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

}  // namespace storage
