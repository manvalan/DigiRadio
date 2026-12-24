// uses-cert: stamp-file GOLD 0B23-1561-DED0-DE89
/// @file
/// Files of a volume kept in memory, with faults on request.
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "storage/file_io.hpp"

namespace storage_test {

/// Bytes of one file.
using Content = std::vector<std::uint8_t>;

/// In-memory IFileIo that counts its writes.
// uses-cert: stamp GOLD 8355-29B8-BCD7-E139
class FakeFileIo final : public storage::IFileIo {
public:
    [[nodiscard]] std::expected<std::optional<core::Size<core::bytes>>,
                                storage::FsFileError>
    // uses-cert: stamp GOLD B088-2CAB-8420-D59A
    size(const storage::FileName& name) const override
    {
        const auto found = files.find(name.text());
        if (found == files.end()) {
            return std::nullopt;
        }
        return core::Size<core::bytes>(
            static_cast<std::int64_t>(found->second.size()));
    }

    [[nodiscard]] std::expected<core::Size<core::bytes>, storage::FsFileError>
    // uses-cert: stamp GOLD 6D26-0BCE-13E4-83A6
    readAt(const storage::FileName& name, core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override
    {
        const Content& file = files.at(name.text());
        const auto from = static_cast<std::size_t>(offset.value());
        const std::size_t count = std::min(out.size(), file.size() - from);
        std::copy_n(file.begin() + from, count, out.begin());
        return core::Size<core::bytes>(static_cast<std::int64_t>(count));
    }

    // uses-cert: stamp GOLD 69E1-CF42-A758-ADB9
    [[nodiscard]] std::expected<void, storage::FsFileError> writeTemp(
        const storage::FileName& name,
        std::span<const std::uint8_t> data) override
    {
        ++writes;
        temps[name.text()] = Content(data.begin(), data.end());
        return writeResult;
    }

    // uses-cert: stamp GOLD 6F22-1A03-0FA8-BC49
    [[nodiscard]] std::expected<void, storage::FsFileError> commitTemp(
        const storage::FileName& name) override
    {
        if (commitResult) {
            files[name.text()] = temps.at(name.text());
            temps.erase(name.text());
        }
        return commitResult;
    }

    // uses-cert: stamp GOLD F2B6-A191-8079-9937
    [[nodiscard]] std::expected<void, storage::FsFileError> remove(
        const storage::FileName& name) override
    {
        if (files.erase(name.text()) == 0) {
            return std::unexpected{storage::FsFileError::NotFound};
        }
        return {};
    }

    [[nodiscard]] std::expected<storage::FileCount, storage::FsFileError>
    // uses-cert: stamp GOLD 396E-5155-511B-8A8B
    fileCount() const override
    {
        return storage::FileCount{files.size()};
    }

    // uses-cert: stamp GOLD A126-35EA-E823-D24D
    [[nodiscard]] std::expected<void, storage::FsFileError> removeLeftovers()
        override
    {
        ++cleanups;
        temps.clear();
        return {};
    }

    std::map<std::string, Content, std::less<>> files;
    std::map<std::string, Content, std::less<>> temps;
    int writes = 0;
    int cleanups = 0;
    std::expected<void, storage::FsFileError> writeResult{};
    std::expected<void, storage::FsFileError> commitResult{};
};

}  // namespace storage_test
