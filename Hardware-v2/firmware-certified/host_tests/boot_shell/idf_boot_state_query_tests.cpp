// uses-cert: stamp-file GOLD CCAF-7792-4CD9-5DB9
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
// uses-cert: stamp GOLD 6BD8-7383-3294-0761
class IdfBootStateQueryTest : public boot_shell_test::OtaFixture {
protected:
    /// Sets the state the OTA seam reports and reads it through the adapter.
    // uses-cert: stamp GOLD 916F-26AE-9ABC-CCC5
    BootImageState stateOf(boot_shell::EspCode code)
    {
        ota_.state.runningImage = code;
        return query_.runningState();
    }

    boot_shell::IdfBootStateQuery query_{ota_};
};

/// An image awaiting its first confirm is PendingVerify.
// uses-cert: stamp GOLD 120A-F0FB-DE4C-6CE9
TEST_F(IdfBootStateQueryTest, PendingVerifyCodeIsPendingVerify)
{
    EXPECT_EQ(stateOf(boot_shell_test::kEspOtaImgPendingVerify),
              BootImageState::PendingVerify);
}

/// A confirmed image is Valid.
// uses-cert: stamp GOLD 71A6-8C73-C983-E755
TEST_F(IdfBootStateQueryTest, ValidCodeIsValid)
{
    EXPECT_EQ(stateOf(boot_shell_test::kEspOtaImgValid),
              BootImageState::Valid);
}

/// Every other state, including a new or invalid image, is Other: none of
/// them counts as confirmed.
// uses-cert: stamp GOLD BEF9-A816-8239-6B05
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
// uses-cert: stamp GOLD 87E4-8554-024A-009D
TEST_F(IdfBootStateQueryTest, FailedReadIsOther)
{
    ota_.state.partitionFaults.imageState = boot_shell_test::kEspErrFlashFailed;
    EXPECT_EQ(query_.runningState(), BootImageState::Other);
}

/// Reading the state many times calls no write, mark, boot or abort on the
/// OTA seam, and the state the seam reports stays the same.
// uses-cert: stamp GOLD 9848-8E88-AA6E-F898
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
