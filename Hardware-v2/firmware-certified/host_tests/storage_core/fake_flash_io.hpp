// uses-cert: stamp-file GOLD D1F6-0093-5D73-B409
/// @file
/// A transport to U3 that keeps its bytes in memory and fails on demand.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "storage/flash_io.hpp"
#include "storage/flash_ids.hpp"
#include "storage/fs_region.hpp"
#include "storage/write_plan_constants.hpp"

namespace storage_test {

/// IFlashIo over a vector as large as the region of U3, erased at start.
// uses-cert: stamp GOLD 2E42-254E-309E-B84F
class FakeFlashIo final : public storage::IFlashIo {
public:
    /// What the next calls answer.
    // uses-cert: stamp GOLD 5367-53E6-CF62-8646
    struct Results {
        /// Answer of read.
        platform::PlatformStatus read{};
        /// Answer of program.
        platform::PlatformStatus program{};
        /// Answer of eraseSector.
        platform::PlatformStatus erase{};
        /// Answer of identity.
        platform::PlatformResult<storage::JedecId> identity =
            storage::JedecId{storage::kMakerGigaDevice, storage::kTypeQ,
                             storage::kCapacity128Mbit};
    };

    /// How often each call came.
    // uses-cert: stamp GOLD 7066-BB0A-30CC-55D3
    struct Counts {
        /// Reads.
        int reads = 0;
        /// Programs.
        int programs = 0;
        /// Erases.
        int erases = 0;
        /// Identity reads.
        int identityReads = 0;
    };

    /// An erased region.
    // uses-cert: stamp GOLD 238A-1ADB-FB3A-1E48
    FakeFlashIo()
        : bytes(static_cast<std::size_t>(
                    storage::kU3FsRegion.length().value()),
                storage::kErasedByte)
    {
    }

    /// Copies the bytes and answers results.read.
    // uses-cert: stamp GOLD A52D-9C85-F4FA-BEFF
    [[nodiscard]] platform::PlatformStatus read(
        storage::U3Address from, std::span<std::uint8_t> out) override
    {
        if (!from.holds(core::Size<core::bytes>{
                static_cast<std::int64_t>(out.size())})) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        const auto first = indexOf(from);
        std::copy_n(bytes.begin() + first, out.size(), out.begin());
        ++counts.reads;
        return results.read;
    }

    /// ANDs the bytes in, as a NOR flash does, and answers results.program.
    // uses-cert: stamp GOLD A754-3ACA-6708-7C8A
    [[nodiscard]] platform::PlatformStatus program(
        storage::PageAddress at, std::span<const std::uint8_t> data) override
    {
        if (data.empty() || data.size() > storage::kPageBytes) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        const auto first = indexOf(at.address());
        for (std::size_t i = 0; i < data.size(); ++i) {
            bytes[first + i] &= data[i];
        }
        ++counts.programs;
        return results.program;
    }

    /// Sets the sector to FF and answers results.erase.
    // uses-cert: stamp GOLD F288-0382-0ED6-3A0D
    [[nodiscard]] platform::PlatformStatus eraseSector(
        storage::SectorAddress at) override
    {
        const auto first = indexOf(at.address());
        std::fill_n(bytes.begin() + first, storage::kSectorBytes,
                    storage::kErasedByte);
        ++counts.erases;
        return results.erase;
    }

    /// Answers results.identity.
    // uses-cert: stamp GOLD 8BCE-D161-2F75-1C8F
    [[nodiscard]] platform::PlatformResult<storage::JedecId> identity()
        override
    {
        ++counts.identityReads;
        return results.identity;
    }

    /// Index of an address in bytes.
    // uses-cert: stamp GOLD 1305-CC1B-3BE4-40C8
    [[nodiscard]] static std::size_t indexOf(storage::U3Address address)
    {
        return static_cast<std::size_t>(
            (address.offset() - storage::kU3FsRegion.start()).value());
    }

    /// The content of the region.
    std::vector<std::uint8_t> bytes;
    /// What the calls answer.
    Results results;
    /// How often they came.
    Counts counts;
};

}  // namespace storage_test
