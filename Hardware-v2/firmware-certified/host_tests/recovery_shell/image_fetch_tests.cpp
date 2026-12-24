// uses-cert: stamp-file GOLD 0515-5524-F80B-D127
/// @file
/// The buffer in external RAM and the download that fills it.

#include <gtest/gtest.h>

#include <string>

#include "../recovery_core/image_fixtures.hpp"
#include "fake_esp_site_api.hpp"
#include "recovery_shell/https_image_fetch.hpp"
#include "recovery_shell_test_constants.hpp"
#include "shell_fakes.hpp"

namespace {

using namespace recovery_shell_test;

/// The site serves the recovery image of the entry.
// uses-cert: stamp GOLD 2BE8-E2C7-677F-8379
struct Rig {
    boot_shell_test::FakeTimeline time;
    boot_shell_test::FakeEspSiteApi api{time};
    FakeHeap heap;
    recovery_shell::HttpsImageFetch fetch{{api, heap, time}};
    recovery_test::Bytes image = recovery_test::recoveryImage();
    recovery::RecoveryEntry entry = recovery_test::entryOf(image);

    // uses-cert: stamp GOLD C0EE-DC16-5DF3-5675
    Rig() { serve(image.size()); }

    /// A body of that many bytes, those of the image first.
    // uses-cert: stamp GOLD 22E1-7529-9D63-76DD
    void serve(std::size_t length)
    {
        api.body.assign(reinterpret_cast<const char*>(image.data()),
                        image.size());
        api.body.resize(length);
    }

    /// The fetch failed and left nothing behind.
    // uses-cert: stamp GOLD 3E84-0630-2C61-5231
    void expectNothingKept()
    {
        EXPECT_FALSE(fetch.fetch(entry));
        EXPECT_TRUE(fetch.image().empty());
        EXPECT_EQ(heap.blocks.live, 0);
    }
};

}  // namespace

// uses-cert: stamp GOLD D356-325B-0B1A-67B0
TEST(HttpsImageFetch, KeepsExactlyTheBytesOfTheEntry)
{
    Rig rig;

    ASSERT_TRUE(rig.fetch.fetch(rig.entry));

    EXPECT_EQ(recovery_test::Bytes(rig.fetch.image().begin(),
                                   rig.fetch.image().end()),
              rig.image);
    EXPECT_EQ(rig.api.traffic.url, rig.entry.url().text());
    EXPECT_EQ(rig.api.traffic.closed, 1);
}

// uses-cert: stamp GOLD 2CF8-1AF0-617B-2C5A
TEST(HttpsImageFetch, DiscardAndTheEndFreeTheBuffer)
{
    FakeHeap heap;
    {
        recovery_shell::PsramImage image{heap};
        image.reserve(kBufferBytes);
        image.reserve(kBufferBytes);
        EXPECT_EQ(image.bytes().size(), kBufferBytes);
        EXPECT_EQ(heap.blocks.live, 1);
        image.clear();
        EXPECT_TRUE(image.bytes().empty());
        image.reserve(kBufferBytes);
    }
    EXPECT_EQ(heap.blocks.live, 0);
}

// uses-cert: stamp GOLD 990F-A979-4CF0-2A14
TEST(HttpsImageFetch, ADiscardedImageIsGone)
{
    Rig rig;
    ASSERT_TRUE(rig.fetch.fetch(rig.entry));

    rig.fetch.discard();

    EXPECT_TRUE(rig.fetch.image().empty());
    EXPECT_EQ(rig.heap.blocks.live, 0);
}

// uses-cert: stamp GOLD 1B18-5E63-58B0-86FE
TEST(HttpsImageFetch, ABodyTooShortOrTooLongIsAFailure)
{
    Rig rig;
    rig.serve(rig.image.size() - 1);
    rig.expectNothingKept();

    rig.serve(rig.image.size() + 1);
    rig.api.traffic.served = 0;
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD BF27-67C3-5E3C-3177
TEST(HttpsImageFetch, ARefusedRequestIsAFailure)
{
    Rig rig;
    rig.api.status = kNotFoundStatus;
    rig.expectNothingKept();

    rig.api.status = std::unexpected(boot_shell::kEspFail);
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD 5573-1D03-D1F0-F20E
TEST(HttpsImageFetch, ABrokenBodyIsAFailure)
{
    Rig rig;
    rig.api.readFailure = boot_shell::kEspFail;
    rig.expectNothingKept();

    rig.api.readFailure.reset();
    rig.api.whole = false;
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD 4F35-70C9-8829-BEBA
TEST(HttpsImageFetch, ADownloadPastItsDeadlineIsGivenUp)
{
    Rig rig;
    rig.api.step = kSlowStep;
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD DC09-F04F-7E02-9128
TEST(HttpsImageFetch, NoRoomMeansNoRequest)
{
    Rig rig;
    rig.heap.full = true;

    rig.expectNothingKept();

    EXPECT_TRUE(rig.api.traffic.url.empty());
}
