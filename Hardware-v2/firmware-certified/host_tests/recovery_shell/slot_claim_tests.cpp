// uses-cert: stamp-file GOLD F91E-5005-C8BF-440E
/// @file
/// One writer of the other slot at a time, and the lock of the gate.

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD C7DA-86CD-F568-C1D5
class CountingSink final : public boot::IOtaSink {
public:
    std::expected<void, boot::SinkError> answer;
    int begins = 0;
    int aborts = 0;

    // uses-cert: stamp GOLD 8720-8663-2684-FE0B
    std::expected<void, boot::SinkError> begin(
        boot::SlotNumber, core::Size<core::bytes>) override
    {
        ++begins;
        return answer;
    }
    // uses-cert: stamp GOLD 0432-C470-5AA8-E7AF
    std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t>) override
    {
        return answer;
    }
    // uses-cert: stamp GOLD 0FA7-A7E2-3F17-62F3
    std::expected<void, boot::SinkError> finish() override
    {
        return answer;
    }
    // uses-cert: stamp GOLD 6D38-C70F-A64A-B44C
    void abort() noexcept override { ++aborts; }
};

// uses-cert: stamp GOLD 7AB1-C9E7-30B0-CB34
struct Rig {
    platform_test::FakePowerDomain power;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{power.gate, claim};
    CountingSink inner;
    recovery_shell::ClaimingOtaSink sink{inner, claim};

    /// A person asks for the analog section.
    // uses-cert: stamp GOLD E83D-0923-9647-BC21
    platform::PlatformResult<platform::PowerChange> analogOn()
    {
        return power.gate.enableAnalog(
            power_test::command(),
            core::Instant<core::ms>{kCommandedAt});
    }

    // uses-cert: stamp GOLD 450A-870F-C93E-B182
    auto upload()
    {
        return sink.begin(boot::SlotNumber{1}, kUploadBytes);
    }
};

}  // namespace

// uses-cert: stamp GOLD 8708-3F72-52CB-2786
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

// uses-cert: stamp GOLD 6ED5-ED84-AC21-3D0E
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

// uses-cert: stamp GOLD 7970-24DD-29DD-B766
TEST(InstallLock, LeavesTheLockOfAnotherAlone)
{
    Rig rig;
    rig.power.gate.lockForOta();

    rig.lock.take();
    rig.lock.release();

    EXPECT_TRUE(rig.power.gate.otaLocked());
    EXPECT_TRUE(rig.lock.takenByOthers());
}

// uses-cert: stamp GOLD 0DAE-1F79-DD27-E392
TEST(ClaimingOtaSink, AnUploadIsRefusedWhileTheInstallerWrites)
{
    Rig rig;
    rig.lock.take();

    EXPECT_EQ(rig.upload().error(), boot::SinkError::Rejected);
    rig.sink.abort();

    EXPECT_EQ(rig.inner.begins, 0);
    EXPECT_EQ(rig.claim.holder(), FlashUser::Installer);
}

// uses-cert: stamp GOLD 7321-0D36-60D3-0A22
TEST(ClaimingOtaSink, TheInstallerCannotTakeTheSlotOfAnUpload)
{
    Rig rig;
    ASSERT_TRUE(rig.upload());

    rig.lock.take();

    EXPECT_TRUE(rig.lock.takenByOthers());
    EXPECT_FALSE(rig.power.gate.otaLocked());
}

// uses-cert: stamp GOLD 853C-03C3-C0B8-E83E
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

// uses-cert: stamp GOLD 24FE-D689-9A94-4114
TEST(ClaimingOtaSink, ARefusedBeginLeavesTheSlotFree)
{
    Rig rig;
    rig.inner.answer = std::unexpected(boot::SinkError::StorageFailed);

    EXPECT_FALSE(rig.upload());

    EXPECT_EQ(rig.claim.holder(), FlashUser::Nobody);
}
