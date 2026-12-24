// uses-cert: stamp-file GOLD 95E6-FC3E-FA94-D94F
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
// uses-cert: stamp GOLD 5121-569E-96BE-8A77
JedecId gd25q128()
{
    return {kMakerGigaDevice, kTypeQ, kCapacity128Mbit};
}

/// Block operations over a fake transport probed with the boards' part.
// uses-cert: stamp GOLD CBB1-2212-7C2F-90B8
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

// uses-cert: stamp GOLD 323C-8CE0-AA39-1B7C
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

// uses-cert: stamp GOLD BC81-EC88-1273-9BE4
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

// uses-cert: stamp GOLD 4F21-B16D-7BD7-824F
TEST(U3BlockOps, ErasesEachSectorInASessionOfItsOwn)
{
    Rig rig;
    EXPECT_TRUE(rig.ops.erase(
        0, kEraseSectors * storage_shell::kBlockEraseBytes));
    EXPECT_EQ(rig.io.counts.erases, static_cast<int>(kEraseSectors));
    EXPECT_EQ(rig.io.counts.identityReads, static_cast<int>(kEraseSectors));
}

// uses-cert: stamp GOLD 746D-2970-FAE8-01DA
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

// uses-cert: stamp GOLD BAF6-E1C9-A56F-7711
TEST(U3BlockOps, StopsAtTheFirstPageThatFails)
{
    Rig rig;
    rig.io.results.program = std::unexpected{PlatformError::Driver};
    const std::vector<std::uint8_t> data(
        kWritePages * storage_shell::kBlockWriteBytes, kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockPage, data).error(), PlatformError::Driver);
    EXPECT_EQ(rig.io.counts.programs, 1);
}

// uses-cert: stamp GOLD 3F5E-2A67-A56A-B654
TEST(U3BlockOps, RefusesAnotherPart)
{
    Rig rig;
    rig.io.results.identity = JedecId{kMakerWinbond, kTypeQ, kCapacity128Mbit};
    const std::vector<std::uint8_t> page(storage_shell::kBlockWriteBytes,
                                         kBlockByte);
    EXPECT_EQ(rig.ops.write(kBlockPage, page).error(),
              PlatformError::WrongDevice);
}

// uses-cert: stamp GOLD E8CB-9AB6-5848-95AD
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
