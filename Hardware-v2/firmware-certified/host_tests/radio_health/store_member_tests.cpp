// uses-cert: stamp-file GOLD EAF6-0DF6-831B-27C4
/// @file
/// Exact text of the "store" member of the radio object.

#include <cstddef>

#include <gtest/gtest.h>

#include "../radio_core/store_test_values.hpp"
#include "image_test_constants.hpp"
#include "radio_health/store_member.hpp"

namespace {

using radio_health::renderStoreMember;

/// A valid store with the synthetic images of the tests.
// uses-cert: stamp GOLD 81DF-C776-821D-1F8C
radio::StoreReport validStore()
{
    radio::StoreReport store{.state = radio::StoreState::Valid};
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        store.images[i] = {
            .size = radio_test::sizeOf(radio_test::kImageSizes[i]),
            .crc32 = radio_test::crcOf(radio_test::kImageCrcs[i]),
                           .verdict = radio::ImageVerdict::Good};
    }
    return store;
}

}  // namespace

/// An absent store has nothing to say about its images.
// uses-cert: stamp GOLD 6047-DFCD-2695-DC4F
TEST(StoreMember, saysOnlyThatTheStoreIsAbsent)
{
    EXPECT_EQ(renderStoreMember(radio::StoreReport{}),
              R"({"state":"absent"})");
}

/// A valid store lists every image with its size and CRC.
// uses-cert: stamp GOLD 242E-C0E1-2B57-26EF
TEST(StoreMember, listsTheImagesOfAValidStore)
{
    EXPECT_EQ(renderStoreMember(validStore()),
              R"({"state":"valid",)"
              R"("patch":{"size":100,"crc":"0x821D3E85"},)"
              R"("dab":{"size":5000,"crc":"0xA9B24858"},)"
              R"("fm":{"size":12,"crc":"0x51FA9C22"}})");
}

/// Only the image whose CRC differs is marked.
// uses-cert: stamp GOLD D519-4AB7-EC2B-F45C
TEST(StoreMember, marksTheBadImageOnly)
{
    radio::StoreReport store = validStore();
    store.state = radio::StoreState::CrcBad;
    store.images[1].verdict = radio::ImageVerdict::Bad;
    EXPECT_EQ(renderStoreMember(store),
              R"({"state":"crc_bad",)"
              R"("patch":{"size":100,"crc":"0x821D3E85"},)"
              R"("dab":{"size":5000,"crc":"0xA9B24858","ok":false},)"
              R"("fm":{"size":12,"crc":"0x51FA9C22"}})");
}
