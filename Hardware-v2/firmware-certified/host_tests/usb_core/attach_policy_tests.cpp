// uses-cert: stamp-file GOLD F836-FD2B-BDFA-A1E3
/// @file
/// Host tests of the attach policy: every cable state against every link
/// state.

#include <gtest/gtest.h>

#include <array>

#include "usb/attach_policy.hpp"

using usb::AttachAction;
using usb::CableState;
using usb::LinkState;

namespace {

/// One transition: the cable read, the link as it is, the action.
// uses-cert: stamp GOLD 816B-3F1B-ECD8-2F94
struct Transition {
    CableState cable;
    LinkState link;
    AttachAction action;
};

/// The whole table: three cable states by four link states.
constexpr auto kTransitions = std::to_array<Transition>({
    {CableState::Present, LinkState::Off, AttachAction::Install},
    {CableState::Present, LinkState::Installed, AttachAction::Connect},
    {CableState::Present, LinkState::Connected, AttachAction::Keep},
    {CableState::Present, LinkState::Mounted, AttachAction::Keep},
    {CableState::Absent, LinkState::Off, AttachAction::Keep},
    {CableState::Absent, LinkState::Installed, AttachAction::Keep},
    {CableState::Absent, LinkState::Connected, AttachAction::Disconnect},
    {CableState::Absent, LinkState::Mounted, AttachAction::Disconnect},
    {CableState::Unknown, LinkState::Off, AttachAction::Keep},
    {CableState::Unknown, LinkState::Installed, AttachAction::Keep},
    {CableState::Unknown, LinkState::Connected, AttachAction::Keep},
    {CableState::Unknown, LinkState::Mounted, AttachAction::Keep},
});

}  // namespace

/// Every transition gives the action of the table.
// uses-cert: stamp GOLD 4D2E-32EE-1D4A-EE62
TEST(AttachPolicy, FollowsTheWholeTable)
{
    const usb::AttachPolicy policy;
    for (const Transition& step : kTransitions) {
        EXPECT_EQ(policy.next(step.cable, step.link), step.action)
            << static_cast<int>(step.cable) << ' '
            << static_cast<int>(step.link);
    }
}

/// A cable plugged into a radio that never had one: install, then
/// connect, then nothing while it stays.
// uses-cert: stamp GOLD E688-73B0-906C-B425
TEST(AttachPolicy, FirstCableInstallsThenConnects)
{
    const usb::AttachPolicy policy;
    EXPECT_EQ(policy.next(CableState::Present, LinkState::Off),
              AttachAction::Install);
    EXPECT_EQ(policy.next(CableState::Present, LinkState::Installed),
              AttachAction::Connect);
    EXPECT_EQ(policy.next(CableState::Present, LinkState::Mounted),
              AttachAction::Keep);
}

/// A reading that fails never moves the link: no disconnect on a lost
/// charger, no install without a cable seen.
// uses-cert: stamp GOLD 058D-1B9B-7C70-C015
TEST(AttachPolicy, UnknownCableKeepsTheLink)
{
    const usb::AttachPolicy policy;
    EXPECT_EQ(policy.next(CableState::Unknown, LinkState::Mounted),
              AttachAction::Keep);
    EXPECT_EQ(policy.next(CableState::Unknown, LinkState::Off),
              AttachAction::Keep);
}
