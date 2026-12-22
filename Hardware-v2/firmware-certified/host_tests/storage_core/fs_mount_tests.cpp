// uses-cert: stamp-file GOLD A45E-142E-09BE-E6B7
/// @file
/// Host tests of the choice of the filesystem target and of its mount.

#include <array>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_fs_volume.hpp"
#include "storage/fs_mount.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::FlashPart;
using storage::FsMount;
using storage::FsReason;
using storage::FsTarget;
using storage::Verdict;
using storage_test::FakeFsVolume;
using storage_test::FsCall;
using storage_test::FsOp;

using Answer = std::array<std::uint8_t, storage::kJedecIdBytes>;
using Calls = std::vector<FsCall>;

const platform::ExplicitCommand kCommand =
    platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Ble);

/// A fake volume and the mount policy over it.
// uses-cert: stamp GOLD 3E29-4117-DF7C-997D
struct Rig {
    /// The volume.
    FakeFsVolume volume;
    /// The policy under test.
    FsMount fs{volume};
};

/// Expects the decision for a part.
// uses-cert: stamp GOLD 9E7B-758C-6B7F-5AEB
void expectDecision(FlashPart part, FsTarget target, FsReason reason)
{
    const storage::FsDecision got = storage::decideFsTarget(part);
    EXPECT_EQ(got.target, target);
    EXPECT_EQ(got.reason, reason);
}

/// Expects the diagnostic of the policy.
// uses-cert: stamp GOLD 55AB-B8BD-BF76-BDEA
void expectDiag(const FsMount& fs, FsReason reason, FsTarget target)
{
    const storage::FsDiag got = fs.diag();
    const Verdict verdict =
        reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    EXPECT_EQ(got.verdict, verdict);
    EXPECT_EQ(got.reason, reason);
    EXPECT_EQ(got.target, target);
}

/// Expects that the answer of U3 mounts the target and passes.
// uses-cert: stamp GOLD 7ABB-B02D-D7BD-47E7
void expectMounts(const Answer& answer, FsTarget target)
{
    Rig rig;
    EXPECT_TRUE(rig.fs.mountFor(storage::parseJedecId(answer)));
    EXPECT_EQ(rig.volume.calls, (Calls{{FsOp::Mount, target}}));
    expectDiag(rig.fs, FsReason::None, target);
}

/// Expects that the answer of U3 touches no volume and fails.
// uses-cert: stamp GOLD AC32-318F-34FF-F639
void expectRefused(const Answer& answer, FsReason reason)
{
    Rig rig;
    const storage::JedecId id = storage::parseJedecId(answer);
    EXPECT_EQ(rig.fs.mountFor(id).error(), PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
    expectDiag(rig.fs, reason, FsTarget::None);
    EXPECT_EQ(rig.fs.diag().readId, id);
}

// uses-cert: stamp GOLD 24E6-A077-B4C2-FD8F
TEST(FsDecision, PutsTheBomPartsOnExternalFlash)
{
    expectDecision(
        FlashPart::Gd25q128, FsTarget::ExternalFlash, FsReason::None);
    expectDecision(
        FlashPart::W25q128jv, FsTarget::ExternalFlash, FsReason::None);
}

// uses-cert: stamp GOLD 327D-502D-1391-5BB8
TEST(FsDecision, PutsAnAbsentPartOnTheInternalPartition)
{
    expectDecision(
        FlashPart::Absent, FsTarget::InternalPartition, FsReason::None);
}

// uses-cert: stamp GOLD 00F2-1E93-B710-39FE
TEST(FsDecision, GivesNoTargetToAWrongOrUnknownPart)
{
    expectDecision(FlashPart::W25q16jw, FsTarget::None, FsReason::WrongPart);
    expectDecision(FlashPart::Unknown, FsTarget::None, FsReason::UnknownPart);
}

// uses-cert: stamp GOLD EBDA-4A5F-B51C-4B70
TEST(FsMount, MountsTheBomPartsOnExternalFlash)
{
    expectMounts(storage_test::kGd25q128Answer, FsTarget::ExternalFlash);
    expectMounts(storage_test::kW25q128jvAnswer, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD E213-B8BA-BBBB-E1E1
TEST(FsMount, MountsTheInternalPartitionWhenU3IsAbsent)
{
    expectMounts(storage_test::kHighAnswer, FsTarget::InternalPartition);
    expectMounts(storage_test::kLowAnswer, FsTarget::InternalPartition);
}

// uses-cert: stamp GOLD A3F0-A855-798C-1870
TEST(FsMount, MountsNothingForAWrongOrUnknownPart)
{
    expectRefused(storage_test::kW25q16jwAnswer, FsReason::WrongPart);
    expectRefused(storage_test::kStrangerAnswer, FsReason::UnknownPart);
}

// uses-cert: stamp GOLD 34C4-C6C0-80EE-2E63
TEST(FsMount, NeverFormatsAfterAFailedMount)
{
    Rig rig;
    rig.volume.mountResult = std::unexpected{PlatformError::Driver};
    const auto id = storage::parseJedecId(storage_test::kGd25q128Answer);
    EXPECT_EQ(rig.fs.mountFor(id).error(), PlatformError::Driver);
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Mount, FsTarget::ExternalFlash}}));
    expectDiag(rig.fs, FsReason::MountFailed, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 700C-2EE8-A62D-5A0C
TEST(FsMount, FailsBeforeItRuns)
{
    const Rig rig;
    expectDiag(rig.fs, FsReason::NotRun, FsTarget::None);
}

// uses-cert: stamp GOLD C0AA-0739-652F-CD8D
TEST(FsFormat, FormatsThenMountsOnCommand)
{
    Rig rig;
    rig.volume.mountResult = std::unexpected{PlatformError::Driver};
    const auto id = storage::parseJedecId(storage_test::kHighAnswer);
    EXPECT_FALSE(rig.fs.mountFor(id));
    rig.volume.calls.clear();
    rig.volume.mountResult = {};
    EXPECT_TRUE(rig.fs.formatOnCommand(kCommand));
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Format, FsTarget::InternalPartition},
                     {FsOp::Mount, FsTarget::InternalPartition}}));
    expectDiag(rig.fs, FsReason::None, FsTarget::InternalPartition);
}

// uses-cert: stamp GOLD 9442-7C11-3B3C-D602
TEST(FsFormat, FailsWithoutAMountWhenTheFormatFails)
{
    Rig rig;
    const auto id = storage::parseJedecId(storage_test::kGd25q128Answer);
    EXPECT_TRUE(rig.fs.mountFor(id));
    rig.volume.calls.clear();
    rig.volume.formatResult = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
              PlatformError::Timeout);
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Format, FsTarget::ExternalFlash}}));
    expectDiag(rig.fs, FsReason::FormatFailed, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 62C6-60BA-69F8-8258
TEST(FsFormat, IsRefusedBeforeMountFor)
{
    Rig rig;
    EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
              PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
    expectDiag(rig.fs, FsReason::NotRun, FsTarget::None);
}

// uses-cert: stamp GOLD 29D3-4163-59E2-1FEF
TEST(FsFormat, IsRefusedWithoutATarget)
{
    Rig rig;
    const auto id = storage::parseJedecId(storage_test::kW25q16jwAnswer);
    EXPECT_FALSE(rig.fs.mountFor(id));
    EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
              PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
    expectDiag(rig.fs, FsReason::WrongPart, FsTarget::None);
}

}  // namespace

// A stored preference or an alarm may never erase the files.
// uses-cert: stamp GOLD 2579-4362-1872-F72D
TEST(FsFormat, IsDeniedToAPresetOrAnAlarm)
{
    Rig rig;
    EXPECT_TRUE(rig.fs.mountFor(
        storage::parseJedecId(storage_test::kHighAnswer)));
    rig.volume.calls.clear();
    for (const auto source : {platform::CommandSource::UserPreset,
                              platform::CommandSource::Alarm}) {
        const auto token = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(), source);
        EXPECT_EQ(rig.fs.formatOnCommand(token).error(),
                  PlatformError::Denied);
    }
    EXPECT_TRUE(rig.volume.calls.empty());
}
