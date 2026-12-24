// uses-cert: stamp-file GOLD 519D-845C-EFC7-BFE9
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
// uses-cert: stamp GOLD 9DB6-98E1-D740-0D55
struct Rig {
    net_shell::FixedPage normal{
        std::as_bytes(std::span{net_shell_test::kFakePage})};
    net_shell::FixedPage setup{
        std::as_bytes(std::span{net_shell_test::kFakeSetupPage})};
    net_shell_test::FakeAccessPointState ap;
    net_shell::SwitchedPage page{normal, setup, ap};
};

}  // namespace

// uses-cert: stamp GOLD 7CF7-7E0A-F31F-BBE9
TEST(SwitchedPage, WithTheAccessPointOffServesTheNormalPage)
{
    const Rig rig;

    EXPECT_EQ(rig.page.page().data(), rig.normal.page().data());
    EXPECT_EQ(rig.page.page().size(), rig.normal.page().size());
}

// uses-cert: stamp GOLD FE87-0CD5-AED3-1F2D
TEST(SwitchedPage, WithTheAccessPointOnServesTheSetupPage)
{
    Rig rig;
    rig.ap.state = AccessPointState::On;

    EXPECT_EQ(rig.page.page().data(), rig.setup.page().data());
}

// uses-cert: stamp GOLD 9E76-96AF-3F8C-2A32
TEST(SwitchedPage, IsReadAtEveryCall)
{
    Rig rig;
    rig.ap.state = AccessPointState::On;
    static_cast<void>(rig.page.page());
    rig.ap.state = AccessPointState::Off;

    EXPECT_EQ(rig.page.page().data(), rig.normal.page().data());
}
