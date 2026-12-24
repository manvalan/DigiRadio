// uses-cert: stamp-file GOLD 0116-7EA6-7A0D-301A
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
#include "storage_shell/posix_paths.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {
namespace {

using storage::FsFileError;

/// Closes a stream that no one closed by hand.
// uses-cert: stamp GOLD DBD7-EF82-51FB-00DA
struct StreamCloser {
    // uses-cert: stamp GOLD BADF-28FD-4F42-5C65
    void operator()(std::FILE* stream) const noexcept
    {
        static_cast<void>(std::fclose(stream));
    }
};

using Stream = std::unique_ptr<std::FILE, StreamCloser>;
using Names = std::vector<std::string>;

/// The failure of the last C call: NotFound for a missing file, else Io.
// uses-cert: stamp GOLD E701-892F-6A84-1D50
std::unexpected<FsFileError> lastFailure() noexcept
{
    return std::unexpected{errno == ENOENT ? FsFileError::NotFound
                                           : FsFileError::Io};
}

/// The names in the directory; none when the directory is not there.
// uses-cert: stamp GOLD 8378-AFEB-2FE6-CF40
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
// uses-cert: stamp GOLD DCBF-F317-18EB-9CE9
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
// uses-cert: stamp GOLD FA2C-4B98-BEDC-6C5E
PosixFileIo::size(const storage::FileName& name) const
{
    struct stat facts {};
    if (::stat(pathIn(root_, name).c_str(), &facts) == 0) {
        return core::Size<core::bytes>{facts.st_size};
    }
    if (errno == ENOENT) {
        return std::nullopt;
    }
    return std::unexpected{FsFileError::Io};
}

// uses-cert: stamp GOLD 4949-F68D-6821-4315
std::expected<core::Size<core::bytes>, FsFileError> PosixFileIo::readAt(
    const storage::FileName& name, core::Size<core::bytes> offset,
    std::span<std::uint8_t> out) const
{
    const Stream stream{std::fopen(pathIn(root_, name).c_str(), "rb")};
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

// uses-cert: stamp GOLD 8DD8-7E4C-6D6D-FAAC
std::expected<void, FsFileError> PosixFileIo::writeTemp(
    const storage::FileName& name, std::span<const std::uint8_t> data)
{
    if (::mkdir(root_.c_str(), kDirectoryMode) != 0 && errno != EEXIST) {
        return std::unexpected{FsFileError::Io};
    }
    Stream stream{std::fopen(tempPathIn(root_, name).c_str(), "wb")};
    if (!stream) {
        return std::unexpected{FsFileError::Io};
    }
    return writeAll(std::move(stream), data);
}

// uses-cert: stamp GOLD 898E-4AED-F2CA-BDA6
std::expected<void, FsFileError> PosixFileIo::commitTemp(
    const storage::FileName& name)
{
    const std::string from = tempPathIn(root_, name);
    if (std::rename(from.c_str(), pathIn(root_, name).c_str()) != 0) {
        return std::unexpected{FsFileError::Io};
    }
    return {};
}

// uses-cert: stamp GOLD 02AE-4E54-63C4-F3A0
std::expected<void, FsFileError> PosixFileIo::remove(
    const storage::FileName& name)
{
    if (::unlink(pathIn(root_, name).c_str()) != 0) {
        return lastFailure();
    }
    return {};
}

// uses-cert: stamp GOLD 05BD-2E74-031F-3EB5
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

// uses-cert: stamp GOLD 53E2-8442-A30F-6285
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

}  // namespace storage_shell
