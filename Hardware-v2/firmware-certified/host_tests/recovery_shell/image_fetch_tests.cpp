// uses-cert: stamp-file GOLD 11EC-699E-A189-933A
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
// uses-cert: stamp GOLD EF60-ABE5-76D2-1102
struct Rig {
    boot_shell_test::FakeTimeline time;
    boot_shell_test::FakeEspSiteApi api{time};
    FakeHeap heap;
    recovery_shell::HttpsImageFetch fetch{{api, heap, time}};
    recovery_test::Bytes image = recovery_test::recoveryImage();
    recovery::RecoveryEntry entry = recovery_test::entryOf(image);

    // uses-cert: stamp GOLD 7CE6-2806-ECC5-C4D4
    Rig() { serve(image.size()); }

    /// A body of that many bytes, those of the image first.
    // uses-cert: stamp GOLD F1E0-53E4-D12B-3AD1
    void serve(std::size_t length)
    {
        api.body.assign(reinterpret_cast<const char*>(image.data()),
                        image.size());
        api.body.resize(length);
    }

    /// The fetch failed and left nothing behind.
    // uses-cert: stamp GOLD 1155-D76F-1D7A-140E
    void expectNothingKept()
    {
        EXPECT_FALSE(fetch.fetch(entry));
        EXPECT_TRUE(fetch.image().empty());
        EXPECT_EQ(heap.blocks.live, 0);
    }
};

}  // namespace

// uses-cert: stamp GOLD FD64-7EE2-C0DF-893A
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

// uses-cert: stamp GOLD 646A-1419-2BAC-9ED2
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

// uses-cert: stamp GOLD D0F9-7BB1-E404-EE1F
TEST(HttpsImageFetch, ADiscardedImageIsGone)
{
    Rig rig;
    ASSERT_TRUE(rig.fetch.fetch(rig.entry));

    rig.fetch.discard();

    EXPECT_TRUE(rig.fetch.image().empty());
    EXPECT_EQ(rig.heap.blocks.live, 0);
}

// uses-cert: stamp GOLD 90CC-427D-DC62-C0CB
TEST(HttpsImageFetch, ABodyTooShortOrTooLongIsAFailure)
{
    Rig rig;
    rig.serve(rig.image.size() - 1);
    rig.expectNothingKept();

    rig.serve(rig.image.size() + 1);
    rig.api.traffic.served = 0;
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD 88AE-3843-0893-CE4C
TEST(HttpsImageFetch, ARefusedRequestIsAFailure)
{
    Rig rig;
    rig.api.status = kNotFoundStatus;
    rig.expectNothingKept();

    rig.api.status = std::unexpected(boot_shell::kEspFail);
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD 3D21-F573-179B-F590
TEST(HttpsImageFetch, ABrokenBodyIsAFailure)
{
    Rig rig;
    rig.api.readFailure = boot_shell::kEspFail;
    rig.expectNothingKept();

    rig.api.readFailure.reset();
    rig.api.whole = false;
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD 911C-D814-95FE-B50B
TEST(HttpsImageFetch, ADownloadPastItsDeadlineIsGivenUp)
{
    Rig rig;
    rig.api.step = kSlowStep;
    rig.expectNothingKept();
}

// uses-cert: stamp GOLD E96F-7A9F-9EAF-31A9
TEST(HttpsImageFetch, NoRoomMeansNoRequest)
{
    Rig rig;
    rig.heap.full = true;

    rig.expectNothingKept();

    EXPECT_TRUE(rig.api.traffic.url.empty());
}
