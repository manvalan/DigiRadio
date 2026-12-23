// uses-cert: stamp-file GOLD ABF9-2968-AFBE-70DA
/// @file
/// Files of a volume kept in memory, with faults on request.
#pragma once

#include <functional>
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
// uses-cert: stamp GOLD F53A-2E0C-1179-E531
class FakeFileIo final : public storage::IFileIo {
public:
    [[nodiscard]] std::expected<std::optional<core::Size<core::bytes>>,
                                storage::FsFileError>
    // uses-cert: stamp GOLD 1AD4-D8F7-3615-7E7B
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
    // uses-cert: stamp GOLD 1840-43B4-4026-816E
    readAt(const storage::FileName& name, core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override
    {
        const Content& file = files.at(name.text());
        const auto from = static_cast<std::size_t>(offset.value());
        const std::size_t count = std::min(out.size(), file.size() - from);
        std::copy_n(file.begin() + from, count, out.begin());
        return core::Size<core::bytes>(static_cast<std::int64_t>(count));
    }

    // uses-cert: stamp GOLD 39B0-D60A-3AB5-11FC
    [[nodiscard]] std::expected<void, storage::FsFileError> writeTemp(
        const storage::FileName& name,
        std::span<const std::uint8_t> data) override
    {
        ++writes;
        temps[name.text()] = Content(data.begin(), data.end());
        return writeResult;
    }

    // uses-cert: stamp GOLD 93FA-960D-C1CA-89EC
    [[nodiscard]] std::expected<void, storage::FsFileError> commitTemp(
        const storage::FileName& name) override
    {
        if (commitResult) {
            files[name.text()] = temps.at(name.text());
            temps.erase(name.text());
        }
        return commitResult;
    }

    // uses-cert: stamp GOLD ED46-BBFB-2588-CF92
    [[nodiscard]] std::expected<void, storage::FsFileError> remove(
        const storage::FileName& name) override
    {
        if (files.erase(name.text()) == 0) {
            return std::unexpected{storage::FsFileError::NotFound};
        }
        return {};
    }

    [[nodiscard]] std::expected<storage::FileCount, storage::FsFileError>
    // uses-cert: stamp GOLD E6AD-8104-AE15-62F3
    fileCount() const override
    {
        return storage::FileCount{files.size()};
    }

    // uses-cert: stamp GOLD 78EF-E872-C396-570F
    [[nodiscard]] std::expected<void, storage::FsFileError> removeLeftovers()
        override
    {
        ++cleanups;
        if (duringCleanup) {
            duringCleanup();
        }
        temps.clear();
        return {};
    }

    std::map<std::string, Content, std::less<>> files;
    std::map<std::string, Content, std::less<>> temps;
    int writes = 0;
    int cleanups = 0;
    /// Runs inside removeLeftovers, when set.
    std::function<void()> duringCleanup;
    std::expected<void, storage::FsFileError> writeResult{};
    std::expected<void, storage::FsFileError> commitResult{};
};

}  // namespace storage_test
