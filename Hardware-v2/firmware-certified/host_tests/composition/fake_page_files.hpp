// uses-cert: stamp-file GOLD EB30-6190-2348-9847
/// @file
/// The files of U3 as the page loader sees them, in memory.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "storage/file_reader.hpp"
#include "storage/file_writer.hpp"

namespace composition_test {

/// A size in bytes.
using Bytes = core::Size<core::bytes>;

/// Faults the fake reader answers with.
// uses-cert: stamp GOLD FE2C-19FD-B1CB-BEE9
struct ReaderFaults {
    /// Answered by size(), when set.
    std::optional<storage::FsFileError> size;
    /// Answered by readAt(), when set.
    std::optional<storage::FsFileError> read;
    /// Bytes readAt() leaves out at the end.
    std::size_t cut = 0;
};

/// A volume of named files.
// uses-cert: stamp GOLD 37F8-C444-8993-57F4
class FakeFileReader final : public storage::IFileReader {
public:
    /// The files by name.
    std::map<std::string, std::vector<std::uint8_t>> files;
    /// The faults to answer with.
    ReaderFaults faults;

    /// The size of the file, or nothing.
    [[nodiscard]] std::expected<std::optional<core::Size<core::bytes>>,
                                storage::FsFileError>
    // uses-cert: stamp GOLD 1EE8-1817-7449-DEE8
    size(const storage::FileName& name) const override
    {
        if (faults.size) {
            return std::unexpected(*faults.size);
        }
        const auto found = files.find(name.text());
        if (found == files.end()) {
            return std::nullopt;
        }
        return Bytes{
            static_cast<Bytes::Rep>(found->second.size())};
    }

    /// Copies the file from offset on, less the cut.
    [[nodiscard]] std::expected<core::Size<core::bytes>, storage::FsFileError>
    // uses-cert: stamp GOLD 9B39-0B3B-FE06-5E69
    readAt(const storage::FileName& name, core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override
    {
        if (faults.read) {
            return std::unexpected(*faults.read);
        }
        const auto from = static_cast<std::size_t>(offset.value());
        return Bytes{static_cast<Bytes::Rep>(
            copied(files.at(name.text()), from, out))};
    }

private:
    /// Copies the file from offset on into out, less the cut; the count.
    // uses-cert: stamp GOLD 2CCF-2B76-265C-AB36
    [[nodiscard]] std::size_t copied(const std::vector<std::uint8_t>& file,
                                     std::size_t from,
                                     std::span<std::uint8_t> out) const
    {
        const std::size_t count =
            std::min(out.size(), file.size() - from) - faults.cut;
        std::copy_n(file.begin() + from, count, out.begin());
        return count;
    }
};

/// Faults the fake writer answers with.
// uses-cert: stamp GOLD 9269-0200-1DCE-C548
struct WriterFaults {
    /// Answered by begin(), when set.
    std::optional<storage::FsFileError> begin;
    /// Answered by commit(), when set.
    std::optional<storage::FsFileError> commit;
};

/// Writes into the files of a fake reader, as the fs task writes U3.
// uses-cert: stamp GOLD 1C58-DA97-6632-CCE3
class FakeFileWriter final : public storage::IFileWriter {
public:
    /// Writes into the files of reader, which must outlive the writer.
    // uses-cert: stamp GOLD 2DD4-6420-B623-2657
    explicit FakeFileWriter(FakeFileReader& reader) noexcept
        : volume_(reader)
    {
    }

    /// The faults to answer with.
    WriterFaults faults;
    /// Files committed, in order.
    std::vector<std::string> committed;
    /// Calls of abort().
    std::size_t aborts = 0;

    /// Opens the temporary file.
    // uses-cert: stamp GOLD 24C0-F938-3F43-8DA4
    [[nodiscard]] std::expected<void, storage::FsFileError> begin(
        const storage::FileName& name, Bytes total) override
    {
        if (faults.begin) {
            return std::unexpected(*faults.begin);
        }
        open_ = Open{name.text(), static_cast<std::size_t>(total.value()),
                     {}};
        return {};
    }

    /// Adds the bytes.
    // uses-cert: stamp GOLD ED10-43AE-B8D1-F92B
    [[nodiscard]] std::expected<void, storage::FsFileError> append(
        std::span<const std::uint8_t> data) override
    {
        open_.bytes.insert(open_.bytes.end(), data.begin(), data.end());
        return {};
    }

    /// Makes the file the named one, when whole.
    // uses-cert: stamp GOLD FF24-4C2E-0A73-A692
    [[nodiscard]] std::expected<void, storage::FsFileError> commit() override
    {
        if (faults.commit || open_.bytes.size() != open_.total) {
            return std::unexpected(
                faults.commit.value_or(storage::FsFileError::VerifyFailed));
        }
        volume_.files[open_.name] = open_.bytes;
        committed.push_back(open_.name);
        return {};
    }

    /// Drops the temporary file.
    // uses-cert: stamp GOLD B2A7-6278-15FB-8638
    void abort() noexcept override { aborts += 1; }

private:
    /// The file being written.
    // uses-cert: stamp GOLD 268A-480E-00F8-F9AB
    struct Open {
        /// Its name.
        std::string name;
        /// The bytes begin() announced.
        std::size_t total = 0;
        /// The bytes appended so far.
        std::vector<std::uint8_t> bytes;
    };

    FakeFileReader& volume_;
    Open open_;
};

}  // namespace composition_test
