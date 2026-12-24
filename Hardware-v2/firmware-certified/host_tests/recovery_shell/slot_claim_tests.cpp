// uses-cert: stamp-file GOLD C25C-36F0-5196-A52C
/// @file
/// One writer of the other slot at a time, and the lock of the gate.

#include <gtest/gtest.h>

#include "../boot_core/fake_update_power.hpp"
#include "../boot_core/fakes_io.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/esp_values.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "recovery_shell/claiming_ota_sink.hpp"
#include "recovery_shell/install_lock.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;
using recovery_shell::FlashUser;

/// A sink that answers what the test chose and counts its aborts.
// uses-cert: stamp GOLD 2DB0-DDDB-0395-D385
class CountingSink final : public boot::IOtaSink {
public:
    std::expected<void, boot::SinkError> answer;
    int begins = 0;
    int aborts = 0;

    // uses-cert: stamp GOLD D6A1-A739-1273-95FB
    std::expected<void, boot::SinkError> begin(
        boot::SlotNumber, core::Size<core::bytes>) override
    {
        ++begins;
        return answer;
    }
    // uses-cert: stamp GOLD 49F3-E88B-C004-55E9
    std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t>) override
    {
        return answer;
    }
    // uses-cert: stamp GOLD 8B20-252E-6341-642D
    std::expected<void, boot::SinkError> finish() override
    {
        return answer;
    }
    // uses-cert: stamp GOLD 69E9-D6CF-1001-4739
    void abort() noexcept override { ++aborts; }
};

// uses-cert: stamp GOLD 50FD-130B-F8C7-2B7A
struct Rig {
    platform_test::FakePowerDomain power;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{power.gate, claim};
    CountingSink inner;
    recovery_shell::ClaimingOtaSink sink{inner, claim};

    /// A person asks for the analog section.
    // uses-cert: stamp GOLD 688B-D44B-69DF-A652
    platform::PlatformResult<platform::PowerChange> analogOn()
    {
        return power.gate.enableAnalog(
            power_test::command(),
            core::Instant<core::ms>{kCommandedAt});
    }

    // uses-cert: stamp GOLD 0C1F-0872-E1C9-53D6
    auto upload()
    {
        return sink.begin(boot::SlotNumber{1}, kUploadBytes);
    }
};

/// The upload route of the radio over the claim: the production image runs
/// beside the recovery image, as when the installer is at work.
// uses-cert: stamp GOLD 0E36-E591-134A-C7EE
struct UploadRig : Rig {
    fakes::CallLog log;
    fakes::FakeSlotTable slots{log};
    fakes::FakeBootControl control{log};
    fakes::FakeUpdatePower battery;
    boot::OtaEndpoint endpoint{slots, sink, control, battery};

    // uses-cert: stamp GOLD 6C9A-1782-B0C6-5251
    UploadRig() { fakes::arrangeProductionRunningBesideSafe(slots); }

    /// A person sends an image.
    // uses-cert: stamp GOLD 757B-B117-5833-D84B
    boot::HttpResponse post()
    {
        fakes::FakeBodyReader body(kUploadBodyBytes, kUploadBodyBytes,
                                   kUploadBodyBytes);
        return endpoint.upload(body);
    }
};

/// True when the answer is the conflict with this code.
// uses-cert: stamp GOLD 22DD-05E5-8B7F-2500
bool refusedAs(const boot::HttpResponse& response, std::string_view code)
{
    return response.status == boot::HttpStatus::Conflict &&
           response.body.find(code) != std::string::npos;
}

}  // namespace

// uses-cert: stamp GOLD 746D-96FC-C6DE-AE96
TEST(InstallLock, AnAnalogOnIsRefusedWhileItIsHeld)
{
    Rig rig;

    rig.lock.take();

    EXPECT_EQ(rig.analogOn().error(),
              platform::PlatformError::OtaInProgress);
    EXPECT_FALSE(rig.power.gate.analogEnabled());
    EXPECT_FALSE(rig.lock.takenByOthers());
    rig.lock.release();
    EXPECT_TRUE(rig.analogOn().has_value());
}

// uses-cert: stamp GOLD 3F00-B5E8-3F7B-0D8F
TEST(InstallLock, IsReleasedWhenItEnds)
{
    Rig rig;
    {
        recovery_shell::InstallLock lock{rig.power.gate, rig.claim};
        lock.take();
        EXPECT_TRUE(rig.power.gate.otaLocked());
    }
    EXPECT_FALSE(rig.power.gate.otaLocked());
    EXPECT_EQ(rig.claim.holder(), FlashUser::Nobody);
}

// uses-cert: stamp GOLD 1B9C-FD14-9E90-3852
TEST(InstallLock, LeavesTheLockOfAnotherAlone)
{
    Rig rig;
    rig.power.gate.lockForOta();

    rig.lock.take();
    rig.lock.release();

    EXPECT_TRUE(rig.power.gate.otaLocked());
    EXPECT_TRUE(rig.lock.takenByOthers());
}

// uses-cert: stamp GOLD 5DFB-6682-F74D-C5FF
TEST(ClaimingOtaSink, AnUploadIsRefusedWhileTheInstallerWrites)
{
    Rig rig;
    rig.lock.take();

    EXPECT_EQ(rig.upload().error(), boot::SinkError::RecoveryInstalling);
    rig.sink.abort();

    EXPECT_EQ(rig.inner.begins, 0);
    EXPECT_EQ(rig.claim.holder(), FlashUser::Installer);
}

// uses-cert: stamp GOLD 155F-CCAB-3B1F-041F
TEST(ClaimingOtaSink, TheInstallerCannotTakeTheSlotOfAnUpload)
{
    Rig rig;
    ASSERT_TRUE(rig.upload());

    rig.lock.take();

    EXPECT_TRUE(rig.lock.takenByOthers());
    EXPECT_FALSE(rig.power.gate.otaLocked());
}

// uses-cert: stamp GOLD 75A7-F682-268A-88D8
TEST(ClaimingOtaSink, FinishAndAbortFreeTheSlot)
{
    Rig rig;
    ASSERT_TRUE(rig.upload());
    EXPECT_TRUE(rig.sink.write({}));
    EXPECT_TRUE(rig.sink.finish());
    EXPECT_EQ(rig.claim.holder(), FlashUser::Nobody);

    ASSERT_TRUE(rig.upload());
    rig.sink.abort();
    EXPECT_EQ(rig.claim.holder(), FlashUser::Nobody);
    EXPECT_EQ(rig.inner.aborts, 1);
}

// uses-cert: stamp GOLD 945E-0B19-69DD-AE46
TEST(ClaimingOtaSink, ARefusedBeginLeavesTheSlotFree)
{
    Rig rig;
    rig.inner.answer = std::unexpected(boot::SinkError::StorageFailed);

    EXPECT_FALSE(rig.upload());

    EXPECT_EQ(rig.claim.holder(), FlashUser::Nobody);
}

/// The download holds no slot, yet the installer is at work.
// uses-cert: stamp GOLD DA45-3BBE-6406-38DE
TEST(ClaimingOtaSink, AnUploadIsRefusedWhileTheInstallerDownloads)
{
    Rig rig;

    rig.lock.announce();

    EXPECT_EQ(rig.sink.ready().error(),
              boot::SinkError::RecoveryInstalling);
    EXPECT_EQ(rig.upload().error(), boot::SinkError::RecoveryInstalling);
    EXPECT_EQ(rig.inner.begins, 0);
    rig.lock.withdraw();
    EXPECT_TRUE(rig.sink.ready());
    EXPECT_TRUE(rig.upload());
}

/// A slot held by another upload is no installation.
// uses-cert: stamp GOLD B946-DCA2-3E3E-5A08
TEST(ClaimingOtaSink, ASecondUploadIsOnlyRejected)
{
    Rig rig;
    ASSERT_TRUE(rig.upload());

    EXPECT_TRUE(rig.sink.ready());
    EXPECT_EQ(rig.upload().error(), boot::SinkError::Rejected);
}

/// The route answers by name while the installer works, and as before once
/// it rests.
// uses-cert: stamp GOLD 4D00-9972-2592-7B47
TEST(ClaimingOtaSink, TheUploadRouteNamesTheInstallation)
{
    UploadRig rig;
    rig.lock.announce();
    EXPECT_TRUE(refusedAs(rig.post(), "recovery_installing"));

    rig.lock.take();
    EXPECT_TRUE(refusedAs(rig.post(), "recovery_installing"));

    rig.lock.release();
    rig.lock.withdraw();
    EXPECT_TRUE(refusedAs(rig.post(), "reboot_into_safe_first"));
}
