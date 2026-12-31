// uses-cert: stamp-file GOLD F37D-F096-9679-9559
/// @file
/// Host tests of the ROM download: the request noted by the TinyUSB task
/// and the sequence the USB task makes.

#include <gtest/gtest.h>

#include <string>

#include "usb/deferred_download.hpp"
#include "usb/quiet_download.hpp"
#include "usb/usb_constants.hpp"
#include "usb_fakes.hpp"

using usb::CableState;
using usb_test::Journal;

namespace {

/// The sequence over fakes that write one journal.
// uses-cert: stamp GOLD 1F74-591E-46B8-A666
struct Rig {
    Journal journal;
    usb_test::FakeLink link{journal};
    usb_test::FakeDelay delay{journal};
    usb::LinkKeeper keeper{link, delay};
    usb_test::FakeQuiet quiet{journal};
    usb_test::FakeRom rom{journal};
    usb::QuietDownload download{{quiet, keeper, rom}};
};

}  // namespace

/// Nothing asked at the start; a request is noted and stays.
// uses-cert: stamp GOLD 914D-1EA0-CC99-5F15
TEST(DeferredDownload, NotesTheRequest)
{
    usb::DeferredDownload download;
    EXPECT_FALSE(download.due());
    download.enter();
    EXPECT_TRUE(download.due());
    EXPECT_TRUE(download.due());
}

/// Mute, analog off, the link away from the host, then the ROM: the
/// analog domain is low before the reset (condition 1).
// uses-cert: stamp GOLD 6FA4-FDF3-03BF-9EB1
TEST(QuietDownload, QuietThenLinkAwayThenRom)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.journal.clear();
    rig.download.enter();
    const std::string wait =
        "wait " + std::to_string(usb::kUsbDetachBeforeReset.value());
    EXPECT_EQ(rig.journal, (Journal{"mute", "analog off", "disconnect", wait,
                                    "uninstall", "rom"}));
}
