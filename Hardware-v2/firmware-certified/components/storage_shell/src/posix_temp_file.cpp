// uses-cert: stamp-file GOLD 622A-6D8F-27BD-BDD5
/// @file
/// The temporary file kept open while it is written, read back through a
/// second stream, renamed on commit.
#include "storage_shell/posix_temp_file.hpp"

#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>

#include "storage_shell/posix_paths.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {
namespace {

using storage::FsFileError;

/// The failure of the volume.
// uses-cert: stamp GOLD FF2F-F60C-CF47-855E
std::unexpected<FsFileError> ioFailure() noexcept
{
    return std::unexpected{FsFileError::Io};
}

}  // namespace

// uses-cert: stamp GOLD 82C8-4194-36B2-661A
std::expected<void, FsFileError> PosixTempFile::begin(
    const storage::FileName& name)
{
    abort();
    if (::mkdir(root_.c_str(), kDirectoryMode) != 0 && errno != EEXIST) {
        return ioFailure();
    }
    stream_.reset(std::fopen(tempPathIn(root_, name).c_str(), "wb"));
    if (!stream_) {
        return ioFailure();
    }
    name_ = name;
    return {};
}

// uses-cert: stamp GOLD FE44-208A-C8D0-8F36
std::expected<void, FsFileError> PosixTempFile::append(
    std::span<const std::uint8_t> data)
{
    if (!stream_) {
        return std::unexpected{FsFileError::NotOpen};
    }
    if (std::fwrite(data.data(), 1, data.size(), stream_.get()) !=
        data.size()) {
        return ioFailure();
    }
    return {};
}

// uses-cert: stamp GOLD 593D-60A0-B823-4343
std::expected<void, FsFileError> PosixTempFile::sync()
{
    if (!stream_) {
        return std::unexpected{FsFileError::NotOpen};
    }
    if (std::fflush(stream_.get()) != 0 ||
        ::fsync(::fileno(stream_.get())) != 0) {
        return ioFailure();
    }
    return {};
}

// uses-cert: stamp GOLD D6D2-C829-1FBF-E5CA
std::expected<core::Size<core::bytes>, FsFileError> PosixTempFile::readAt(
    core::Size<core::bytes> offset, std::span<std::uint8_t> out) const
{
    if (!name_) {
        return std::unexpected{FsFileError::NotOpen};
    }
    const Stream back{std::fopen(tempPathIn(root_, *name_).c_str(), "rb")};
    if (!back ||
        std::fseek(back.get(), static_cast<long>(offset.value()),
                   SEEK_SET) != 0) {
        return ioFailure();
    }
    const std::size_t got = std::fread(out.data(), 1, out.size(), back.get());
    if (std::ferror(back.get()) != 0) {
        return ioFailure();
    }
    return core::Size<core::bytes>{static_cast<std::int64_t>(got)};
}

// uses-cert: stamp GOLD 2C8C-37DF-7471-508B
std::expected<void, FsFileError> PosixTempFile::commit()
{
    if (!stream_ || !name_) {
        return std::unexpected{FsFileError::NotOpen};
    }
    const bool closed = std::fclose(stream_.release()) == 0;
    const std::string from = tempPathIn(root_, *name_);
    if (!closed || std::rename(from.c_str(), pathIn(root_, *name_).c_str())) {
        abort();
        return ioFailure();
    }
    name_.reset();
    return {};
}

// uses-cert: stamp GOLD 3851-5E54-2700-0662
void PosixTempFile::abort() noexcept
{
    stream_.reset();
    if (name_) {
        static_cast<void>(::unlink(tempPathIn(root_, *name_).c_str()));
        name_.reset();
    }
}

}  // namespace storage_shell
