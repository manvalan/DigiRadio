// uses-cert: stamp-file GOLD 3512-A340-CF87-F5BB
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
using storage::U3Probe;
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

/// A probe that read the answer.
// uses-cert: stamp GOLD A3A1-3677-7A50-D615
U3Probe readOf(const Answer& answer)
{
    return U3Probe::read(storage::parseJedecId(answer));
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

/// Expects that the probe touches no volume and fails.
// uses-cert: stamp GOLD 29FC-077C-9B16-533B
void expectRefused(const U3Probe& probe, FsReason reason,
                   PlatformError error)
{
    Rig rig;
    EXPECT_EQ(rig.fs.mountFor(probe).error(), error);
    EXPECT_TRUE(rig.volume.calls.empty());
    expectDiag(rig.fs, reason, FsTarget::None);
    EXPECT_EQ(rig.fs.diag().readId, probe.id());
}

/// A rig whose U3 is the BOM part with a volume that does not mount.
// uses-cert: stamp GOLD 199B-1C4A-8FCA-B95C
void leaveMissing(Rig& rig)
{
    rig.volume.mountResult = std::unexpected{PlatformError::Driver};
    EXPECT_FALSE(rig.fs.mountFor(readOf(storage_test::kGd25q128Answer)));
    rig.volume.calls.clear();
    rig.volume.mountResult = {};
}

// uses-cert: stamp GOLD A84E-D6E5-CF20-F274
TEST(FsDecision, OnlyTheBomPartsGetATarget)
{
    for (const FlashPart part : {FlashPart::Gd25q128, FlashPart::W25q128jv}) {
        const auto got = storage::decideFsTarget(part);
        EXPECT_EQ(got.target, FsTarget::ExternalFlash);
        EXPECT_EQ(got.reason, FsReason::None);
    }
}

// uses-cert: stamp GOLD B24E-8DB7-F616-FF45
TEST(FsDecision, NamesWhyThereIsNoTarget)
{
    using Row = std::pair<FlashPart, FsReason>;
    for (const Row& row : {Row{FlashPart::Absent, FsReason::Absent},
                           Row{FlashPart::W25q16jw, FsReason::WrongPart},
                           Row{FlashPart::Unknown, FsReason::UnknownPart}}) {
        const auto got = storage::decideFsTarget(row.first);
        EXPECT_EQ(got.target, FsTarget::None);
        EXPECT_EQ(got.reason, row.second);
    }
}

// uses-cert: stamp GOLD AF91-0A3E-CAC6-B036
TEST(FsMount, MountsTheBomPartsOnExternalFlash)
{
    for (const Answer& answer : {storage_test::kGd25q128Answer,
                                 storage_test::kW25q128jvAnswer}) {
        Rig rig;
        EXPECT_TRUE(rig.fs.mountFor(readOf(answer)));
        EXPECT_EQ(rig.volume.calls,
                  (Calls{{FsOp::Mount, FsTarget::ExternalFlash}}));
        expectDiag(rig.fs, FsReason::None, FsTarget::ExternalFlash);
    }
}

// uses-cert: stamp GOLD 4346-F92B-2847-B747
TEST(FsMount, MountsNothingWithoutAKnownPart)
{
    expectRefused(readOf(storage_test::kHighAnswer), FsReason::Absent,
                  PlatformError::BadArgument);
    expectRefused(readOf(storage_test::kW25q16jwAnswer),
                  FsReason::WrongPart, PlatformError::BadArgument);
    expectRefused(readOf(storage_test::kStrangerAnswer),
                  FsReason::UnknownPart, PlatformError::BadArgument);
}

// A failed SPI exchange must never look like an absent part.
// uses-cert: stamp GOLD B983-DBA8-1CD7-95A7
TEST(FsMount, MountsNothingWhenU3WasNotRead)
{
    expectRefused(U3Probe::failed(), FsReason::ReadFailed,
                  PlatformError::Driver);
}

// uses-cert: stamp GOLD 0294-DDB4-BAE6-6E3E
TEST(FsMount, MountsNothingWhileU3IsBusy)
{
    const auto id =
        storage::parseJedecId(storage_test::kGd25q128Answer);
    expectRefused(U3Probe::busy(id), FsReason::Busy, PlatformError::Busy);
}

// uses-cert: stamp GOLD 6CAB-1E14-6242-2C6C
TEST(FsMount, HasNoIdBeforeTheFirstProbe)
{
    const Rig rig;
    expectDiag(rig.fs, FsReason::NotRun, FsTarget::None);
    EXPECT_FALSE(rig.fs.diag().readId.has_value());
}

// uses-cert: stamp GOLD 8129-3975-ED20-A191
TEST(FsMount, RefusesASecondMountOfAMountedVolume)
{
    Rig rig;
    EXPECT_TRUE(rig.fs.mountFor(readOf(storage_test::kGd25q128Answer)));
    rig.volume.calls.clear();
    EXPECT_EQ(rig.fs.mountFor(U3Probe::failed()).error(),
              PlatformError::Busy);
    EXPECT_TRUE(rig.volume.calls.empty());
    expectDiag(rig.fs, FsReason::None, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD DC84-EDD5-5D9C-20CB
TEST(FsMount, NeverFormatsAfterAFailedMount)
{
    Rig rig;
    rig.volume.mountResult = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(
        rig.fs.mountFor(readOf(storage_test::kGd25q128Answer)).error(),
        PlatformError::Driver);
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Mount, FsTarget::ExternalFlash}}));
    expectDiag(rig.fs, FsReason::MountFailed, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 6B49-A114-C2A1-54F2
TEST(FsFormat, FormatsThenMountsAMissingVolumeOnCommand)
{
    Rig rig;
    leaveMissing(rig);
    EXPECT_TRUE(rig.fs.formatOnCommand(kCommand));
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Format, FsTarget::ExternalFlash},
                     {FsOp::Mount, FsTarget::ExternalFlash}}));
    expectDiag(rig.fs, FsReason::None, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 4EEA-CB15-9273-7A89
TEST(FsFormat, IsRefusedWhileTheVolumeIsThere)
{
    Rig rig;
    EXPECT_TRUE(rig.fs.mountFor(readOf(storage_test::kGd25q128Answer)));
    rig.volume.calls.clear();
    EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
              PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD 9750-A9AE-C009-7D11
TEST(FsFormat, CanBeRepeatedAfterAFailedFormat)
{
    Rig rig;
    leaveMissing(rig);
    rig.volume.formatResult = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
              PlatformError::Timeout);
    expectDiag(rig.fs, FsReason::FormatFailed, FsTarget::ExternalFlash);
    rig.volume.formatResult = {};
    EXPECT_TRUE(rig.fs.formatOnCommand(kCommand));
}

// uses-cert: stamp GOLD 708A-3AEA-BF32-9C58
TEST(FsFormat, IsRefusedWithoutATarget)
{
    Rig rig;
    for (const U3Probe& probe : {U3Probe::failed(),
                                 readOf(storage_test::kStrangerAnswer),
                                 readOf(storage_test::kLowAnswer)}) {
        EXPECT_FALSE(rig.fs.mountFor(probe));
        EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
                  PlatformError::BadArgument);
    }
    EXPECT_TRUE(rig.volume.calls.empty());
}

// A stored preference or an alarm may never erase the files.
// uses-cert: stamp GOLD BAB0-0FBA-D561-1EAD
TEST(FsFormat, IsDeniedToAPresetOrAnAlarm)
{
    Rig rig;
    leaveMissing(rig);
    for (const auto source : {platform::CommandSource::UserPreset,
                              platform::CommandSource::Alarm}) {
        const auto token = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(), source);
        EXPECT_EQ(rig.fs.formatOnCommand(token).error(),
                  PlatformError::Denied);
    }
    EXPECT_TRUE(rig.volume.calls.empty());
}

/// A rig whose U3 is the BOM part, blank and so not mountable.
// uses-cert: stamp GOLD 9DE8-244A-866A-33DB
void leaveBlank(Rig& rig)
{
    rig.volume.look.result = storage::FsContent::Blank;
    leaveMissing(rig);
}

/// Expects that the policy would not format on its own, and does not.
// uses-cert: stamp GOLD 04F9-9106-3F13-90A5
void expectNoOwnFormat(Rig& rig)
{
    rig.volume.calls.clear();
    EXPECT_FALSE(rig.fs.blankToFormat());
    EXPECT_EQ(rig.fs.formatBlank().error(), PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD 43AC-BDA2-11E9-90BE
TEST(FsBlankFormat, ABlankKnownPartIsFormattedAndMounted)
{
    Rig rig;
    leaveBlank(rig);
    EXPECT_TRUE(rig.fs.blankToFormat());
    EXPECT_TRUE(rig.fs.formatBlank());
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Format, FsTarget::ExternalFlash},
                     {FsOp::Mount, FsTarget::ExternalFlash}}));
    expectDiag(rig.fs, FsReason::None, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 1FD7-D855-418D-1EFB
TEST(FsBlankFormat, APartWithContentIsLeftAlone)
{
    Rig rig;
    leaveMissing(rig);
    expectNoOwnFormat(rig);
    expectDiag(rig.fs, FsReason::MountFailed, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD F13A-E516-EC11-0246
TEST(FsBlankFormat, APartThatCannotBeReadIsLeftAlone)
{
    Rig rig;
    leaveBlank(rig);
    rig.volume.look.result = std::unexpected{PlatformError::Driver};
    expectNoOwnFormat(rig);
}

// uses-cert: stamp GOLD B353-5976-EAE8-34A8
TEST(FsBlankFormat, DoesNotEvenLookWithoutAMissingVolume)
{
    for (const U3Probe& probe :
         {U3Probe::failed(), readOf(storage_test::kHighAnswer),
          readOf(storage_test::kStrangerAnswer),
          readOf(storage_test::kGd25q128Answer)}) {
        Rig rig;
        rig.volume.look.result = storage::FsContent::Blank;
        static_cast<void>(rig.fs.mountFor(probe));
        expectNoOwnFormat(rig);
        EXPECT_TRUE(rig.volume.look.seen.empty());
    }
}

// uses-cert: stamp GOLD 10E2-64FC-30BB-2E20
TEST(FsBlankFormat, IsNotTriedASecondTime)
{
    Rig rig;
    leaveBlank(rig);
    rig.volume.formatResult = std::unexpected{PlatformError::Driver};
    EXPECT_FALSE(rig.fs.formatBlank());
    expectDiag(rig.fs, FsReason::FormatFailed, FsTarget::ExternalFlash);
    expectNoOwnFormat(rig);
    leaveMissing(rig);
    expectNoOwnFormat(rig);
}

// uses-cert: stamp GOLD D1FC-1EB0-A737-E799
TEST(FsUsageValue, NeverUsesMoreThanItHolds)
{
    using Bytes = core::Size<core::bytes>;
    EXPECT_TRUE(storage::FsUsage::make(Bytes{2}, Bytes{2}));
    EXPECT_FALSE(storage::FsUsage::make(Bytes{1}, Bytes{2}));
}

}  // namespace
