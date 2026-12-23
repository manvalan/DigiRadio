// uses-cert: stamp-file GOLD 0ACD-FDC1-547D-DF76
/// @file
/// GET /: the page follows the state of the access point.

#include <gtest/gtest.h>

#include <span>
#include <string_view>

#include "fake_access_point_state.hpp"
#include "net_shell/switched_page.hpp"
#include "net_shell_test_constants.hpp"

namespace {

using net_shell::AccessPointState;

/// The selector over two fake pages.
// uses-cert: stamp GOLD 6BD6-F930-3168-A4BE
struct Rig {
    net_shell::FixedPage normal{
        std::as_bytes(std::span{net_shell_test::kFakePage})};
    net_shell::FixedPage setup{
        std::as_bytes(std::span{net_shell_test::kFakeSetupPage})};
    net_shell_test::FakeAccessPointState ap;
    net_shell::SwitchedPage page{normal, setup, ap};
};

}  // namespace

// uses-cert: stamp GOLD 35C8-4BD2-403C-46CF
TEST(SwitchedPage, WithTheAccessPointOffServesTheNormalPage)
{
    const Rig rig;

    EXPECT_EQ(rig.page.page().data(), rig.normal.page().data());
    EXPECT_EQ(rig.page.page().size(), rig.normal.page().size());
}

// uses-cert: stamp GOLD 99C6-5578-BDCC-7FE1
TEST(SwitchedPage, WithTheAccessPointOnServesTheSetupPage)
{
    Rig rig;
    rig.ap.state = AccessPointState::On;

    EXPECT_EQ(rig.page.page().data(), rig.setup.page().data());
}

// uses-cert: stamp GOLD 3C56-0125-5B21-B198
TEST(SwitchedPage, IsReadAtEveryCall)
{
    Rig rig;
    rig.ap.state = AccessPointState::On;
    static_cast<void>(rig.page.page());
    rig.ap.state = AccessPointState::Off;

    EXPECT_EQ(rig.page.page().data(), rig.normal.page().data());
}
