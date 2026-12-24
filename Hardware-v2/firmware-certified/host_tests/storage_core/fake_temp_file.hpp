// uses-cert: stamp-file GOLD 688C-A984-283F-5673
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
// uses-cert: stamp GOLD 69DC-F6E3-F47D-AF98
struct TempFaults {
    /// Answer of append.
    std::expected<void, storage::FsFileError> append{};
    /// Answer of commit.
    std::expected<void, storage::FsFileError> commit{};
    /// When set, the read-back returns this byte in place of the first.
    std::optional<std::uint8_t> flipFirst;
};

/// ITempFile over FakeFileIo: a commit stores the bytes as the file.
// uses-cert: stamp GOLD 3FF4-91B1-7977-BE1D
class FakeTempFile final : public storage::ITempFile {
public:
    /// The files that a commit fills; they must outlive the fake.
    // uses-cert: stamp GOLD 5914-BD69-2813-A7BA
    explicit FakeTempFile(FakeFileIo& files) noexcept : files_{files} {}

    // uses-cert: stamp GOLD 281E-EE37-6C54-996A
    [[nodiscard]] std::expected<void, storage::FsFileError> begin(
        const storage::FileName& name) override
    {
        name_ = name.text();
        bytes.clear();
        return {};
    }

    // uses-cert: stamp GOLD 4D84-9FB0-7A4C-7A9C
    [[nodiscard]] std::expected<void, storage::FsFileError> append(
        std::span<const std::uint8_t> data) override
    {
        bytes.insert(bytes.end(), data.begin(), data.end());
        return faults.append;
    }

    // uses-cert: stamp GOLD A932-EAA2-0341-C104
    [[nodiscard]] std::expected<void, storage::FsFileError> sync() override
    {
        ++syncs;
        return {};
    }

    [[nodiscard]] std::expected<core::Size<core::bytes>, storage::FsFileError>
    // uses-cert: stamp GOLD C174-35E6-BA77-35E3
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

    // uses-cert: stamp GOLD 7819-D7B3-A987-BD9F
    [[nodiscard]] std::expected<void, storage::FsFileError> commit() override
    {
        if (faults.commit) {
            files_.files[name_] = bytes;
            name_.clear();
        }
        return faults.commit;
    }

    // uses-cert: stamp GOLD 3CA8-24B4-4C15-979F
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
