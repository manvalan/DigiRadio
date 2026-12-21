// uses-cert: stamp-file GOLD C784-B4EF-FADC-6D81
/// @file
/// Exact text of the "store" member of the radio object.

#include <cstddef>

#include <gtest/gtest.h>

#include "image_test_constants.hpp"
#include "radio_health/store_member.hpp"

namespace {

using radio_health::renderStoreMember;

/// A valid store with the synthetic images of the tests.
// uses-cert: stamp GOLD 188B-FDE6-CE0C-D8EC
radio::StoreReport validStore()
{
    radio::StoreReport store{.state = radio::StoreState::Valid};
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        store.images[i] = {.size = radio_test::kImageSizes[i],
                           .crc32 = radio_test::kImageCrcs[i],
                           .ok = true};
    }
    return store;
}

}  // namespace

/// An absent store has nothing to say about its images.
// uses-cert: stamp GOLD 29A9-0BA0-6FE1-923C
TEST(StoreMember, saysOnlyThatTheStoreIsAbsent)
{
    EXPECT_EQ(renderStoreMember(radio::StoreReport{}),
              R"({"state":"absent"})");
}

/// A valid store lists every image with its size and CRC.
// uses-cert: stamp GOLD 2DAF-9CFA-660D-7233
TEST(StoreMember, listsTheImagesOfAValidStore)
{
    EXPECT_EQ(renderStoreMember(validStore()),
              R"({"state":"valid",)"
              R"("patch":{"size":100,"crc":"0x821D3E85"},)"
              R"("dab":{"size":5000,"crc":"0xA9B24858"},)"
              R"("fm":{"size":12,"crc":"0x51FA9C22"}})");
}

/// Only the image whose CRC differs is marked.
// uses-cert: stamp GOLD F834-C119-BDC6-6BE4
TEST(StoreMember, marksTheBadImageOnly)
{
    radio::StoreReport store = validStore();
    store.state = radio::StoreState::CrcBad;
    store.images[1].ok = false;
    EXPECT_EQ(renderStoreMember(store),
              R"({"state":"crc_bad",)"
              R"("patch":{"size":100,"crc":"0x821D3E85"},)"
              R"("dab":{"size":5000,"crc":"0xA9B24858","ok":false},)"
              R"("fm":{"size":12,"crc":"0x51FA9C22"}})");
}
