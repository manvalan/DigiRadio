// uses-cert: stamp-file GOLD 7E5E-A7AA-9AB6-0723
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
// uses-cert: stamp GOLD 03C9-75AF-4F32-CEE0
struct Rig {
    /// The volume.
    FakeFsVolume volume;
    /// The policy under test.
    FsMount fs{volume};
};

/// A probe that read the answer.
// uses-cert: stamp GOLD 8174-E0DF-4D13-351B
U3Probe readOf(const Answer& answer)
{
    return U3Probe::read(storage::parseJedecId(answer));
}

/// Expects the diagnostic of the policy.
// uses-cert: stamp GOLD 6159-9E66-2668-4B60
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
// uses-cert: stamp GOLD A340-CDB6-56A0-0608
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
// uses-cert: stamp GOLD C1AB-B30D-C4F5-D13F
void leaveMissing(Rig& rig)
{
    rig.volume.mountResult = std::unexpected{PlatformError::Driver};
    EXPECT_FALSE(rig.fs.mountFor(readOf(storage_test::kGd25q128Answer)));
    rig.volume.calls.clear();
    rig.volume.mountResult = {};
}

// uses-cert: stamp GOLD 76BC-9D40-4016-A980
TEST(FsDecision, OnlyTheBomPartsGetATarget)
{
    for (const FlashPart part : {FlashPart::Gd25q128, FlashPart::W25q128jv}) {
        const auto got = storage::decideFsTarget(part);
        EXPECT_EQ(got.target, FsTarget::ExternalFlash);
        EXPECT_EQ(got.reason, FsReason::None);
    }
}

// uses-cert: stamp GOLD 669F-2073-F5C3-1D14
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

// uses-cert: stamp GOLD FD95-C15A-ED15-62BE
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

// uses-cert: stamp GOLD 8470-8876-91F3-FBC5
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
// uses-cert: stamp GOLD 624D-9CA3-884A-1E6B
TEST(FsMount, MountsNothingWhenU3WasNotRead)
{
    expectRefused(U3Probe::failed(), FsReason::ReadFailed,
                  PlatformError::Driver);
}

// uses-cert: stamp GOLD 5DB4-A3F7-DCB0-F2DA
TEST(FsMount, MountsNothingWhileU3IsBusy)
{
    const auto id =
        storage::parseJedecId(storage_test::kGd25q128Answer);
    expectRefused(U3Probe::busy(id), FsReason::Busy, PlatformError::Busy);
}

// uses-cert: stamp GOLD 5055-FD0A-2454-CB12
TEST(FsMount, HasNoIdBeforeTheFirstProbe)
{
    const Rig rig;
    expectDiag(rig.fs, FsReason::NotRun, FsTarget::None);
    EXPECT_FALSE(rig.fs.diag().readId.has_value());
}

// uses-cert: stamp GOLD 1195-B27D-DAAD-7DDE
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

// uses-cert: stamp GOLD B32C-4BF0-157E-4A1D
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

// uses-cert: stamp GOLD A1F5-CD1A-6E39-C193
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

// uses-cert: stamp GOLD BBD0-A47A-0592-F4B4
TEST(FsFormat, IsRefusedWhileTheVolumeIsThere)
{
    Rig rig;
    EXPECT_TRUE(rig.fs.mountFor(readOf(storage_test::kGd25q128Answer)));
    rig.volume.calls.clear();
    EXPECT_EQ(rig.fs.formatOnCommand(kCommand).error(),
              PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD E506-7CB8-794D-823C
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

// uses-cert: stamp GOLD B981-2D3A-CC3E-F38A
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
// uses-cert: stamp GOLD 46B2-08D5-9CD0-6E62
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
// uses-cert: stamp GOLD 3DB4-1133-7827-F80E
void leaveBlank(Rig& rig)
{
    rig.volume.look.result = storage::FsContent::Blank;
    leaveMissing(rig);
}

/// Expects that the policy would not format on its own, and does not.
// uses-cert: stamp GOLD A8E6-3030-A5AD-97B4
void expectNoOwnFormat(Rig& rig)
{
    rig.volume.calls.clear();
    EXPECT_FALSE(rig.fs.unattendedToFormat());
    EXPECT_EQ(rig.fs.formatUnattended().error(), PlatformError::BadArgument);
    EXPECT_TRUE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD 57D6-69E7-E495-8E59
TEST(FsBlankFormat, ABlankKnownPartIsFormattedAndMounted)
{
    Rig rig;
    leaveBlank(rig);
    EXPECT_TRUE(rig.fs.unattendedToFormat());
    EXPECT_TRUE(rig.fs.formatUnattended());
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Format, FsTarget::ExternalFlash},
                     {FsOp::Mount, FsTarget::ExternalFlash}}));
    expectDiag(rig.fs, FsReason::None, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 24F6-6D6A-3154-549A
TEST(FsBlankFormat, APartWithContentIsLeftAlone)
{
    Rig rig;
    leaveMissing(rig);
    expectNoOwnFormat(rig);
    expectDiag(rig.fs, FsReason::MountFailed, FsTarget::ExternalFlash);
}

// uses-cert: stamp GOLD 105C-4574-8C70-6369
TEST(FsBlankFormat, APartThatCannotBeReadIsLeftAlone)
{
    Rig rig;
    leaveBlank(rig);
    rig.volume.look.result = std::unexpected{PlatformError::Driver};
    expectNoOwnFormat(rig);
}

// uses-cert: stamp GOLD 1659-2084-25E8-D5E0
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

// uses-cert: stamp GOLD 4BCA-7B07-2986-AFC7
TEST(FsBlankFormat, IsNotTriedASecondTime)
{
    Rig rig;
    leaveBlank(rig);
    rig.volume.formatResult = std::unexpected{PlatformError::Driver};
    EXPECT_FALSE(rig.fs.formatUnattended());
    expectDiag(rig.fs, FsReason::FormatFailed, FsTarget::ExternalFlash);
    expectNoOwnFormat(rig);
    leaveMissing(rig);
    expectNoOwnFormat(rig);
}

/// A format cut half way leaves nothing a person could want: it runs again
/// without one, and says why it waits.
// uses-cert: stamp GOLD E097-5AE7-7609-5AAB
TEST(FsBlankFormat, AnInterruptedFormatResumesUnattended)
{
    Rig rig;
    rig.volume.look.result = storage::FsContent::PrefixErased;
    leaveMissing(rig);
    EXPECT_EQ(rig.fs.unattendedReason(), FsReason::FormatInterrupted);
    EXPECT_TRUE(rig.fs.formatUnattended());
    EXPECT_EQ(rig.volume.calls,
              (Calls{{FsOp::Format, FsTarget::ExternalFlash},
                     {FsOp::Mount, FsTarget::ExternalFlash}}));
}

/// A blank part says it waits as a blank one, not as a cut format.
// uses-cert: stamp GOLD B90D-F43F-B8E3-63DC
TEST(FsBlankFormat, ABlankPartWaitsAsBlank)
{
    Rig rig;
    leaveBlank(rig);
    EXPECT_EQ(rig.fs.unattendedReason(), FsReason::BlankWaiting);
}

/// A written part that does not mount gives no reason to format alone.
// uses-cert: stamp GOLD 004F-C084-2971-E60D
TEST(FsBlankFormat, AWrittenPartGivesNoReasonToFormatAlone)
{
    Rig rig;
    leaveMissing(rig);
    EXPECT_EQ(rig.fs.unattendedReason(), std::nullopt);
}

/// Only the reasons of a known part whose volume waits for a format say a
/// sound chip; an absent, wrong or unread part never does.
// uses-cert: stamp GOLD 3631-E649-B223-26E2
TEST(FsReasonWait, OnlyAKnownPartWithoutVolumeWaitsForAFormat)
{
    const std::array waiting{FsReason::MountFailed, FsReason::FormatFailed,
                             FsReason::BlankWaiting,
                             FsReason::FormatInterrupted};
    const std::array others{FsReason::None,        FsReason::NotRun,
                            FsReason::UnknownPart, FsReason::WrongPart,
                            FsReason::Absent,      FsReason::ReadFailed,
                            FsReason::Busy};
    for (const FsReason reason : waiting) {
        EXPECT_TRUE(storage::waitsForFormat(reason));
    }
    for (const FsReason reason : others) {
        EXPECT_FALSE(storage::waitsForFormat(reason));
    }
}

// uses-cert: stamp GOLD 540B-D41A-55CE-3567
TEST(FsUsageValue, NeverUsesMoreThanItHolds)
{
    using Bytes = core::Size<core::bytes>;
    EXPECT_TRUE(storage::FsUsage::make(Bytes{2}, Bytes{2}));
    EXPECT_FALSE(storage::FsUsage::make(Bytes{1}, Bytes{2}));
}

}  // namespace
