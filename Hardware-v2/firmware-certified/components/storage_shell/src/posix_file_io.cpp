// uses-cert: stamp-file GOLD AB31-D7EC-05CA-EB43
/// @file
/// File calls of the adapter; every failure of the C library is reported.
#include "storage_shell/posix_file_io.hpp"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <memory>
#include <string_view>
#include <vector>

#include "storage/fs_limits.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {
namespace {

using storage::FsFileError;

/// Closes a stream that no one closed by hand.
// uses-cert: stamp GOLD C9BB-951A-4700-5F72
struct StreamCloser {
    // uses-cert: stamp GOLD A4A8-F8C7-87EB-0931
    void operator()(std::FILE* stream) const noexcept
    {
        static_cast<void>(std::fclose(stream));
    }
};

using Stream = std::unique_ptr<std::FILE, StreamCloser>;
using Names = std::vector<std::string>;

/// The failure of the last C call: NotFound for a missing file, else Io.
// uses-cert: stamp GOLD BF48-74F8-028E-C7CA
std::unexpected<FsFileError> lastFailure() noexcept
{
    return std::unexpected{errno == ENOENT ? FsFileError::NotFound
                                           : FsFileError::Io};
}

/// The names in the directory; none when the directory is not there.
// uses-cert: stamp GOLD F7BF-460C-AABB-95E9
std::expected<Names, FsFileError> namesIn(const std::string& root)
{
    Names names;
    DIR* directory = ::opendir(root.c_str());
    if (directory == nullptr) {
        if (errno == ENOENT) {
            return names;
        }
        return std::unexpected{FsFileError::Io};
    }
    while (const dirent* entry = ::readdir(directory)) {
        const std::string_view name{entry->d_name};
        if (!name.starts_with('.')) {
            names.emplace_back(name);
        }
    }
    static_cast<void>(::closedir(directory));
    return names;
}

/// Writes all of data, syncs it and closes the stream.
// uses-cert: stamp GOLD C474-2C45-7659-F6D3
std::expected<void, FsFileError> writeAll(
    Stream stream, std::span<const std::uint8_t> data)
{
    const std::size_t written =
        std::fwrite(data.data(), 1, data.size(), stream.get());
    const bool synced = written == data.size() &&
                        std::fflush(stream.get()) == 0 &&
                        ::fsync(::fileno(stream.get())) == 0;
    const bool closed = std::fclose(stream.release()) == 0;
    if (!synced || !closed) {
        return std::unexpected{FsFileError::Io};
    }
    return {};
}

}  // namespace

std::expected<std::optional<core::Size<core::bytes>>, FsFileError>
// uses-cert: stamp GOLD 0DBE-2D67-E1BE-FE87
PosixFileIo::size(const storage::FileName& name) const
{
    struct stat facts {};
    if (::stat(pathOf(name).c_str(), &facts) == 0) {
        return core::Size<core::bytes>{facts.st_size};
    }
    if (errno == ENOENT) {
        return std::nullopt;
    }
    return std::unexpected{FsFileError::Io};
}

// uses-cert: stamp GOLD E149-6B6A-BDC5-CC31
std::expected<core::Size<core::bytes>, FsFileError> PosixFileIo::readAt(
    const storage::FileName& name, core::Size<core::bytes> offset,
    std::span<std::uint8_t> out) const
{
    const Stream stream{std::fopen(pathOf(name).c_str(), "rb")};
    if (!stream) {
        return lastFailure();
    }
    const auto from = static_cast<long>(offset.value());
    if (std::fseek(stream.get(), from, SEEK_SET) != 0) {
        return std::unexpected{FsFileError::Io};
    }
    const std::size_t got =
        std::fread(out.data(), 1, out.size(), stream.get());
    if (std::ferror(stream.get()) != 0) {
        return std::unexpected{FsFileError::Io};
    }
    return core::Size<core::bytes>{static_cast<std::int64_t>(got)};
}

// uses-cert: stamp GOLD 1855-C2B9-75F3-8AA3
std::expected<void, FsFileError> PosixFileIo::writeTemp(
    const storage::FileName& name, std::span<const std::uint8_t> data)
{
    if (::mkdir(root_.c_str(), kDirectoryMode) != 0 && errno != EEXIST) {
        return std::unexpected{FsFileError::Io};
    }
    Stream stream{std::fopen(tempPathOf(name).c_str(), "wb")};
    if (!stream) {
        return std::unexpected{FsFileError::Io};
    }
    return writeAll(std::move(stream), data);
}

// uses-cert: stamp GOLD 8ABF-D3F3-E0EE-21A7
std::expected<void, FsFileError> PosixFileIo::commitTemp(
    const storage::FileName& name)
{
    if (std::rename(tempPathOf(name).c_str(), pathOf(name).c_str()) != 0) {
        return std::unexpected{FsFileError::Io};
    }
    return {};
}

// uses-cert: stamp GOLD 89E1-DB4E-B02A-C0A4
std::expected<void, FsFileError> PosixFileIo::remove(
    const storage::FileName& name)
{
    if (::unlink(pathOf(name).c_str()) != 0) {
        return lastFailure();
    }
    return {};
}

// uses-cert: stamp GOLD 6F82-556B-8554-6A0B
std::expected<storage::FileCount, FsFileError> PosixFileIo::fileCount() const
{
    const auto names = namesIn(root_);
    if (!names) {
        return std::unexpected{names.error()};
    }
    std::size_t count = 0;
    for (const std::string& name : *names) {
        count += name.ends_with(storage::kTempSuffix) ? 0 : 1;
    }
    return storage::FileCount{count};
}

// uses-cert: stamp GOLD 4124-0C0C-34B1-BBBD
std::expected<void, FsFileError> PosixFileIo::removeLeftovers()
{
    const auto names = namesIn(root_);
    if (!names) {
        return std::unexpected{names.error()};
    }
    std::expected<void, FsFileError> result{};
    for (const std::string& name : *names) {
        if (name.ends_with(storage::kTempSuffix) &&
            ::unlink((root_ + '/' + name).c_str()) != 0) {
            result = std::unexpected{FsFileError::Io};
        }
    }
    return result;
}

// uses-cert: stamp GOLD 2875-EAF2-3256-BD03
std::string PosixFileIo::pathOf(const storage::FileName& name) const
{
    return root_ + '/' + name.text();
}

// uses-cert: stamp GOLD 251C-DCE8-1848-19C3
std::string PosixFileIo::tempPathOf(const storage::FileName& name) const
{
    return pathOf(name) + std::string{storage::kTempSuffix};
}

}  // namespace storage_shell
