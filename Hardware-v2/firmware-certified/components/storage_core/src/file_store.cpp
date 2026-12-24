// uses-cert: stamp-file GOLD 9C66-3FA1-5A34-253C
/// @file
/// Compare, check the room, write a temporary file, rename it.
#include "storage/file_store.hpp"

#include <algorithm>

#include "storage/file_room.hpp"

namespace storage {
namespace {

/// The size of a buffer as a typed size.
// uses-cert: stamp GOLD 46A5-CE78-97E6-E157
core::Size<core::bytes> sizeOf(std::span<const std::uint8_t> data) noexcept
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(data.size())};
}

/// The failure with this error.
// uses-cert: stamp GOLD 9EA1-5C1D-7BA9-B449
std::unexpected<FsFileError> failed(FsFileError error) noexcept
{
    return std::unexpected{error};
}

}  // namespace

// uses-cert: stamp GOLD 9D3F-2038-E7C2-1428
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

// uses-cert: stamp GOLD CE64-85DB-9C9D-2654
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

// uses-cert: stamp GOLD 9623-9A03-3B03-5C42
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

// uses-cert: stamp GOLD D61F-7D51-B488-891E
std::expected<void, FsFileError> FileStore::remove(const FileName& name)
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    return io_.remove(name);
}

// uses-cert: stamp GOLD EDF6-908C-C4C9-2010
std::expected<void, FsFileError> FileStore::requireMounted() const
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    return {};
}

// uses-cert: stamp GOLD 8766-DC7E-8D53-F1E2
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

// uses-cert: stamp GOLD 1039-66C8-BBD2-1063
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

// uses-cert: stamp GOLD 713F-3D26-6C05-287B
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
