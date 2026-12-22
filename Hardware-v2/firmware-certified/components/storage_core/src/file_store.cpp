// uses-cert: stamp-file GOLD 3233-1EE0-738D-20EE
/// @file
/// Compare, check the room, write a temporary file, rename it.
#include "storage/file_store.hpp"

#include <algorithm>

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

// uses-cert: stamp GOLD BF81-FC97-E35C-5D4A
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

// uses-cert: stamp GOLD 222A-E047-5286-1AFD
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

// uses-cert: stamp GOLD B078-BE0A-3C0F-D4A5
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

// uses-cert: stamp GOLD A114-251A-2E83-9CBF
std::expected<void, FsFileError> FileStore::remove(const FileName& name)
{
    if (!volume_.usage()) {
        return failed(FsFileError::NotMounted);
    }
    return io_.remove(name);
}

// uses-cert: stamp GOLD 7046-8C54-A759-675C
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

// uses-cert: stamp GOLD 6CD6-AB3B-5980-FDDE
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

// uses-cert: stamp GOLD B68A-E385-7F1E-BD6B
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

// uses-cert: stamp GOLD EE02-6666-FEBB-2506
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

// uses-cert: stamp GOLD E6B9-1E29-D652-7AE1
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

// uses-cert: stamp GOLD B269-42DB-7298-9DD9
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
