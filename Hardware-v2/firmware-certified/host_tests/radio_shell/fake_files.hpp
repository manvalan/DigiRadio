// uses-cert: stamp-file GOLD 05A8-EB8F-BF07-E9C4
/// @file
/// Fake files of the volume: one reader and one writer over a map in RAM.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "storage/file_reader.hpp"
#include "storage/file_writer.hpp"

namespace radio_shell_test {

using storage::FsFileError;
using Bytes = core::Size<core::bytes>;

/// Failures a test makes the fake answer.
// uses-cert: stamp GOLD F48E-2E78-59EB-C1EB
struct FileFailures {
    /// Answer of size().
    std::optional<FsFileError> size;
    /// Answer of readAt().
    std::optional<FsFileError> read;
    /// Answer of begin().
    std::optional<FsFileError> begin;
    /// Answer of commit().
    std::optional<FsFileError> commit;
};

/// The files by name; a commit makes the temporary file the named one.
// uses-cert: stamp GOLD 52CA-628F-2946-E499
class FakeFiles final : public storage::IFileReader,
                        public storage::IFileWriter {
public:
    /// The size of the file, or the failure set.
    // uses-cert: stamp GOLD 9A9D-2867-7F5F-41A8
    [[nodiscard]] std::expected<std::optional<Bytes>, FsFileError> size(
        const storage::FileName& name) const override
    {
        if (fail.size) {
            return std::unexpected(*fail.size);
        }
        const auto found = files.find(name.text());
        if (found == files.end()) {
            return std::optional<Bytes>{};
        }
        return std::optional<Bytes>{bytesOf(found->second.size())};
    }

    /// Copies from offset on, or the failure set.
    // uses-cert: stamp GOLD B21F-157A-9979-0B2A
    [[nodiscard]] std::expected<Bytes, FsFileError> readAt(
        const storage::FileName& name, Bytes offset,
        std::span<std::uint8_t> out) const override
    {
        const auto found = files.find(name.text());
        if (fail.read || found == files.end()) {
            return std::unexpected(fail.read.value_or(FsFileError::NotFound));
        }
        return copyFrom(found->second, offset, out);
    }

    /// Copies the bytes from offset on into out.
    // uses-cert: stamp GOLD CF7D-D2DB-A430-5BBB
    [[nodiscard]] static Bytes copyFrom(
        const std::vector<std::uint8_t>& bytes, Bytes offset,
        std::span<std::uint8_t> out)
    {
        const std::size_t from = std::min(
            static_cast<std::size_t>(offset.value()), bytes.size());
        const std::size_t count = std::min(out.size(), bytes.size() - from);
        std::ranges::copy(std::span(bytes).subspan(from, count), out.begin());
        return bytesOf(count);
    }

    /// Opens the temporary file, or the failure set.
    // uses-cert: stamp GOLD AAC2-8F01-C214-0B07
    [[nodiscard]] std::expected<void, FsFileError> begin(
        const storage::FileName& name, Bytes total) override
    {
        ++begins;
        if (fail.begin) {
            return std::unexpected(*fail.begin);
        }
        open = name.text();
        temp.clear();
        temp.reserve(static_cast<std::size_t>(total.value()));
        return {};
    }

    /// Adds to the temporary file.
    // uses-cert: stamp GOLD CBB7-6A42-63AD-6285
    [[nodiscard]] std::expected<void, FsFileError> append(
        std::span<const std::uint8_t> data) override
    {
        temp.insert(temp.end(), data.begin(), data.end());
        return {};
    }

    /// Renames the temporary file over the named one, or the failure set.
    // uses-cert: stamp GOLD 2680-8C8A-8094-2F07
    [[nodiscard]] std::expected<void, FsFileError> commit() override
    {
        if (fail.commit) {
            return std::unexpected(*fail.commit);
        }
        files[*open] = temp;
        open.reset();
        return {};
    }

    /// Drops the temporary file.
    // uses-cert: stamp GOLD 8F8B-21D3-B62D-1F91
    void abort() noexcept override
    {
        ++aborts;
        open.reset();
    }

    /// Bytes of a count.
    // uses-cert: stamp GOLD AD95-0AC3-ADEE-DB10
    [[nodiscard]] static Bytes bytesOf(std::size_t count)
    {
        return Bytes{static_cast<Bytes::Rep>(count)};
    }

    /// The files.
    std::map<std::string, std::vector<std::uint8_t>> files;
    /// The failures set by the test.
    FileFailures fail;
    /// Name of the open temporary file.
    std::optional<std::string> open;
    /// Bytes of the temporary file.
    std::vector<std::uint8_t> temp;
    /// Calls of begin() and of abort().
    int begins = 0;
    int aborts = 0;
};

}  // namespace radio_shell_test
