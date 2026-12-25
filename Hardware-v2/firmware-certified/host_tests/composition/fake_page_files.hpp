// uses-cert: stamp-file GOLD 31AC-F7FB-27EC-0926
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

}  // namespace composition_test
