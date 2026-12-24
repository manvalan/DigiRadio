// uses-cert: stamp-file GOLD 8513-CD4A-23B5-0108
/// @file
/// Host tests of the block operations and of the attach of U3.

#include <gtest/gtest.h>

#include <vector>

#include "../storage_core/fake_flash_io.hpp"
#include "../storage_core/fake_ota_state.hpp"
#include "storage_shell/bit_bang_flash_attach.hpp"
#include "storage_shell/u3_block_constants.hpp"
#include "storage_shell/u3_block_ops.hpp"
#include "u3_block_test_constants.hpp"

namespace {

using namespace storage;
using namespace storage_test;
using platform::PlatformError;

/// The ID of the part of the boards.
// uses-cert: stamp GOLD 7604-ED55-4ED1-A9A2
JedecId gd25q128()
{
    return {kMakerGigaDevice, kTypeQ, kCapacity128Mbit};
}

/// Block operations over a fake transport probed with the boards' part.
// uses-cert: stamp GOLD 2BCF-A229-2C1D-17E5
struct Rig {
    /// The transport.
    FakeFlashIo io;
    /// The update state.
    FakeOtaState ota;
    /// The write gate.
    FlashSession gate{io, U3Probe::read(gd25q128()), ota};
    /// The operations under test.
    storage_shell::U3BlockOps ops{io, gate};
};

// uses-cert: stamp GOLD 3590-86B4-3219-D65E
TEST(U3BlockOps, WritesWholePagesThroughOneSession)
{
    Rig rig;
    const std::vector<std::uint8_t> data(
        kWritePages * storage_shell::kBlockWriteBytes, kBlockByte);
    EXPECT_TRUE(rig.ops.write(kBlockPage, data));
    EXPECT_EQ(rig.io.counts.programs, static_cast<int>(kWritePages));
    EXPECT_EQ(rig.io.counts.identityReads, 1);
    std::vector<std::uint8_t> seen(data.size());
    EXPECT_TRUE(rig.ops.read(kBlockPage, seen));
    EXPECT_EQ(seen, data);
}

// uses-cert: stamp GOLD B1C4-4371-22CE-65E0
TEST(U3BlockOps, RefusesPartsOfPagesAndOfSectors)
{
    Rig rig;
    const std::vector<std::uint8_t> half(
        storage_shell::kBlockWriteBytes / 2, kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockPage, half).error(),
              PlatformError::BadArgument);
    const std::vector<std::uint8_t> page(storage_shell::kBlockWriteBytes,
                                         kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockOdd, page).error(),
              PlatformError::BadArgument);
    EXPECT_EQ(rig.ops.erase(kBlockPage, storage_shell::kBlockWriteBytes)
                  .error(),
              PlatformError::BadArgument);
    EXPECT_EQ(rig.io.counts.programs + rig.io.counts.erases, 0);
}

// uses-cert: stamp GOLD 7D3E-97CE-AC79-D99F
TEST(U3BlockOps, ErasesEachSectorInASessionOfItsOwn)
{
    Rig rig;
    EXPECT_TRUE(rig.ops.erase(
        0, kEraseSectors * storage_shell::kBlockEraseBytes));
    EXPECT_EQ(rig.io.counts.erases, static_cast<int>(kEraseSectors));
    EXPECT_EQ(rig.io.counts.identityReads, static_cast<int>(kEraseSectors));
}

// uses-cert: stamp GOLD 7387-3DA7-0B7E-884C
TEST(U3BlockOps, WritesNothingDuringAnUpdate)
{
    Rig rig;
    rig.ota.running = true;
    const std::vector<std::uint8_t> page(storage_shell::kBlockWriteBytes,
                                         kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockPage, page).error(),
              PlatformError::OtaInProgress);
    EXPECT_EQ(rig.ops.erase(0, storage_shell::kBlockEraseBytes).error(),
              PlatformError::OtaInProgress);
    EXPECT_EQ(rig.io.counts.programs + rig.io.counts.erases, 0);
}

// uses-cert: stamp GOLD EAA1-9737-482D-F797
TEST(U3BlockOps, StopsAtTheFirstPageThatFails)
{
    Rig rig;
    rig.io.results.program = std::unexpected{PlatformError::Driver};
    const std::vector<std::uint8_t> data(
        kWritePages * storage_shell::kBlockWriteBytes, kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockPage, data).error(), PlatformError::Driver);
    EXPECT_EQ(rig.io.counts.programs, 1);
}

// uses-cert: stamp GOLD 0901-8C9E-2D19-7338
TEST(U3BlockOps, RefusesAnotherPart)
{
    Rig rig;
    rig.io.results.identity = JedecId{kMakerWinbond, kTypeQ, kCapacity128Mbit};
    const std::vector<std::uint8_t> page(storage_shell::kBlockWriteBytes,
                                         kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockPage, page).error(),
              PlatformError::WrongDevice);
}

// uses-cert: stamp GOLD 8D3A-2583-9E2F-72D7
TEST(BitBangFlashAttach, HandsOutTheDeviceOnlyForTheProbedPart)
{
    FakeFlashIo io;
    int device = 0;
    const auto device_handle = PartitionHandle::make(&device);
    ASSERT_TRUE(device_handle);
    storage_shell::BitBangFlashAttach attach{io, *device_handle};
    const auto handle = attach.attach(gd25q128());
    ASSERT_TRUE(handle);
    EXPECT_EQ(handle->get(), &device);
    io.results.identity = JedecId{kMakerWinbond, kTypeQ, kCapacity128Mbit};
    EXPECT_EQ(attach.attach(gd25q128()).error(), PlatformError::WrongDevice);
}

}  // namespace
