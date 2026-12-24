// uses-cert: stamp-file GOLD 5B10-C8E9-8757-DF1D
/// @file
/// A temporary file kept in memory, with faults on request.
#pragma once

#include <algorithm>
#include <expected>
#include <optional>
#include <string>

#include "fake_file_io.hpp"
#include "storage/temp_file.hpp"

namespace storage_test {

/// Faults the fake answers with.
// uses-cert: stamp GOLD 66EC-6499-3414-5375
struct TempFaults {
    /// Answer of append.
    std::expected<void, storage::FsFileError> append{};
    /// Answer of commit.
    std::expected<void, storage::FsFileError> commit{};
    /// When set, the read-back returns this byte in place of the first.
    std::optional<std::uint8_t> flipFirst;
};

/// ITempFile over FakeFileIo: a commit stores the bytes as the file.
// uses-cert: stamp GOLD C83B-1252-35BE-75DC
class FakeTempFile final : public storage::ITempFile {
public:
    /// The files that a commit fills; they must outlive the fake.
    // uses-cert: stamp GOLD DCB7-0029-00D9-EC03
    explicit FakeTempFile(FakeFileIo& files) noexcept : files_{files} {}

    // uses-cert: stamp GOLD 4839-2B0F-70F4-6DE9
    [[nodiscard]] std::expected<void, storage::FsFileError> begin(
        const storage::FileName& name) override
    {
        name_ = name.text();
        bytes.clear();
        return {};
    }

    // uses-cert: stamp GOLD 3CD7-FEA4-E71D-F2BA
    [[nodiscard]] std::expected<void, storage::FsFileError> append(
        std::span<const std::uint8_t> data) override
    {
        bytes.insert(bytes.end(), data.begin(), data.end());
        return faults.append;
    }

    // uses-cert: stamp GOLD FDF9-7542-A4EB-DF0E
    [[nodiscard]] std::expected<void, storage::FsFileError> sync() override
    {
        ++syncs;
        return {};
    }

    [[nodiscard]] std::expected<core::Size<core::bytes>, storage::FsFileError>
    // uses-cert: stamp GOLD 4120-1B7C-7855-6269
    readAt(core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override
    {
        const auto from = static_cast<std::size_t>(offset.value());
        const std::size_t count = std::min(out.size(), bytes.size() - from);
        std::copy_n(bytes.begin() + from, count, out.begin());
        if (faults.flipFirst && from == 0 && count > 0) {
            out[0] = *faults.flipFirst;
        }
        return core::Size<core::bytes>(static_cast<std::int64_t>(count));
    }

    // uses-cert: stamp GOLD D261-02A3-D482-6AF1
    [[nodiscard]] std::expected<void, storage::FsFileError> commit() override
    {
        if (faults.commit) {
            files_.files[name_] = bytes;
            name_.clear();
        }
        return faults.commit;
    }

    // uses-cert: stamp GOLD ED88-10C1-CAD8-80B9
    void abort() noexcept override
    {
        ++aborts;
        name_.clear();
        bytes.clear();
    }

    /// The bytes appended since begin.
    Content bytes;
    /// The faults.
    TempFaults faults;
    /// Syncs and aborts seen.
    int syncs = 0;
    /// Aborts seen.
    int aborts = 0;

private:
    FakeFileIo& files_;
    std::string name_;
};

}  // namespace storage_test
