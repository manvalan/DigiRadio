// uses-cert: stamp-file GOLD 99C2-53E3-D6F6-F7AB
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
// uses-cert: stamp GOLD B7FC-FEA3-2B4F-E87C
struct TempFaults {
    /// Answer of append.
    std::expected<void, storage::FsFileError> append{};
    /// Answer of commit.
    std::expected<void, storage::FsFileError> commit{};
    /// When set, the read-back returns this byte in place of the first.
    std::optional<std::uint8_t> flipFirst;
    /// When set, the read-back fills every byte but says it read that many
    /// fewer.
    std::optional<std::size_t> shortBy;
};

/// The count a read-back of count bytes says it read, under the faults.
// uses-cert: stamp GOLD 82E8-0093-A102-4723
inline core::Size<core::bytes> toldCount(std::size_t count,
                                         const TempFaults& faults)
{
    const std::size_t missing = std::min(count, faults.shortBy.value_or(0));
    return core::Size<core::bytes>(
        static_cast<std::int64_t>(count - missing));
}

/// ITempFile over FakeFileIo: a commit stores the bytes as the file.
// uses-cert: stamp GOLD 1A9E-7A9F-46E1-AC6D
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
    // uses-cert: stamp GOLD 13BF-66ED-E17F-E133
    readAt(core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override
    {
        const auto from = static_cast<std::size_t>(offset.value());
        const std::size_t count = std::min(out.size(), bytes.size() - from);
        std::copy_n(bytes.begin() + from, count, out.begin());
        if (faults.flipFirst && from == 0 && count > 0) {
            out[0] = *faults.flipFirst;
        }
        return toldCount(count, faults);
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
