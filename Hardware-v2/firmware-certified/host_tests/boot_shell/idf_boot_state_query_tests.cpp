// uses-cert: stamp-file GOLD 2C19-88F6-CAA8-0CD4
/// @file
/// Host tests of the adapter that reads the image state of the running
/// firmware: each OTA state maps to PendingVerify, Valid or Other, a failed
/// read is Other, and reading changes no image.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_state_query.hpp"
#include "boot_shell/idf_boot_state_query.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::BootImageState;

}  // namespace

/// Fixture: the adapter over the fake OTA seam of the OTA fixture.
// uses-cert: stamp GOLD 61CC-2348-BC3A-6AEE
class IdfBootStateQueryTest : public boot_shell_test::OtaFixture {
protected:
    /// Sets the state the OTA seam reports and reads it through the adapter.
    // uses-cert: stamp GOLD B6CC-1A16-6EEF-A35C
    BootImageState stateOf(boot_shell::EspCode code)
    {
        ota_.state.runningImage = code;
        return query_.runningState();
    }

    boot_shell::IdfBootStateQuery query_{ota_};
};

/// An image awaiting its first confirm is PendingVerify.
// uses-cert: stamp GOLD CF36-9ECE-1760-C08D
TEST_F(IdfBootStateQueryTest, PendingVerifyCodeIsPendingVerify)
{
    EXPECT_EQ(stateOf(boot_shell_test::kEspOtaImgPendingVerify),
              BootImageState::PendingVerify);
}

/// A confirmed image is Valid.
// uses-cert: stamp GOLD 3894-6817-925C-1F35
TEST_F(IdfBootStateQueryTest, ValidCodeIsValid)
{
    EXPECT_EQ(stateOf(boot_shell_test::kEspOtaImgValid),
              BootImageState::Valid);
}

/// Every other state, including a new or invalid image, is Other: none of
/// them counts as confirmed.
// uses-cert: stamp GOLD C59E-8FAB-591E-5D61
TEST_F(IdfBootStateQueryTest, EveryOtherStateIsOther)
{
    const boot_shell::EspCode others[] = {
        boot_shell_test::kEspOtaImgNew, boot_shell_test::kEspOtaImgInvalid,
        boot_shell_test::kEspOtaImgAborted,
        boot_shell_test::kEspOtaImgUndefined};
    for (const boot_shell::EspCode code : others) {
        EXPECT_EQ(stateOf(code), BootImageState::Other);
    }
}

/// A state that cannot be read is Other, so the image is not confirmed.
// uses-cert: stamp GOLD 1E6F-2DFE-0F5E-1C4A
TEST_F(IdfBootStateQueryTest, FailedReadIsOther)
{
    ota_.state.partitionFaults.imageState = boot_shell_test::kEspErrFlashFailed;
    EXPECT_EQ(query_.runningState(), BootImageState::Other);
}

/// Reading the state many times calls no write, mark, boot or abort on the
/// OTA seam, and the state the seam reports stays the same.
// uses-cert: stamp GOLD FB85-4536-8513-A461
TEST_F(IdfBootStateQueryTest, ReadsChangeNoImage)
{
    ota_.state.runningImage = boot_shell_test::kEspOtaImgValid;
    for (std::size_t read = 0; read < boot_shell_test::kRepeatedProbes;
         ++read) {
        static_cast<void>(query_.runningState());
    }
    EXPECT_EQ(ota_.state.calls.markValids, 0);
    EXPECT_EQ(ota_.state.calls.markInvalids, 0);
    EXPECT_EQ(ota_.state.calls.setBoots, 0);
    EXPECT_EQ(ota_.state.calls.aborts, 0);
    EXPECT_EQ(query_.runningState(), BootImageState::Valid);
}
