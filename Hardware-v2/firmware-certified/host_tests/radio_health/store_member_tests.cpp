// uses-cert: stamp-file GOLD 8D71-3FE9-0568-7C3B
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
// uses-cert: stamp GOLD F7C3-6B19-860B-1A67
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

/// The internal copy, in use by priority, with this store.
// uses-cert: stamp GOLD 4204-5586-5D6A-2330
radio::ImagesReport internalCopy(const radio::StoreReport& store)
{
    return {radio::SourceChoice::internal(radio::FallbackReason::Priority),
            store};
}

}  // namespace

/// An absent store has nothing to say about its images.
// uses-cert: stamp GOLD C6F1-74D8-D9F3-25B8
TEST(StoreMember, saysOnlyThatTheStoreIsAbsent)
{
    EXPECT_EQ(renderStoreMember(internalCopy(radio::StoreReport{})),
              R"({"state":"absent","source":"internal",)"
              R"("reason":"priority"})");
}

/// A valid store lists every image with its size and CRC.
// uses-cert: stamp GOLD 61CC-E849-89EB-7AD3
TEST(StoreMember, listsTheImagesOfAValidStore)
{
    EXPECT_EQ(renderStoreMember(internalCopy(validStore())),
              R"({"state":"valid","source":"internal",)"
              R"("reason":"priority",)"
              R"("patch":{"size":100,"crc":"0x821D3E85"},)"
              R"("dab":{"size":5000,"crc":"0xA9B24858"},)"
              R"("fm":{"size":12,"crc":"0x51FA9C22"}})");
}

/// Only the image whose CRC differs is marked.
// uses-cert: stamp GOLD E3D8-B207-8A26-9350
TEST(StoreMember, marksTheBadImageOnly)
{
    radio::StoreReport store = validStore();
    store.state = radio::StoreState::CrcBad;
    store.images[1].verdict = radio::ImageVerdict::Bad;
    EXPECT_EQ(renderStoreMember(internalCopy(store)),
              R"({"state":"crc_bad","source":"internal",)"
              R"("reason":"priority",)"
              R"("patch":{"size":100,"crc":"0x821D3E85"},)"
              R"("dab":{"size":5000,"crc":"0xA9B24858","ok":false},)"
              R"("fm":{"size":12,"crc":"0x51FA9C22"}})");
}

/// The copy on U3 carries no reason.
// uses-cert: stamp GOLD AB30-ED3F-00C8-49E3
TEST(StoreMember, namesTheCopyOnU3WithoutAReason)
{
    EXPECT_EQ(renderStoreMember({radio::SourceChoice::u3(), {}}),
              R"({"state":"absent","source":"u3"})");
}

/// Every reason has its name.
// uses-cert: stamp GOLD 7234-DBE6-4AB0-E5D1
TEST(StoreMember, namesWhyU3IsNotUsed)
{
    const radio::ImagesReport notMounted{
        radio::SourceChoice::internal(radio::FallbackReason::NotMounted),
        {}};
    const radio::ImagesReport readFailed{
        radio::SourceChoice::internal(radio::FallbackReason::ReadFailed),
        {}};
    EXPECT_EQ(renderStoreMember(notMounted),
              R"({"state":"absent","source":"internal",)"
              R"("reason":"not_mounted"})");
    EXPECT_EQ(renderStoreMember(readFailed),
              R"({"state":"absent","source":"internal",)"
              R"("reason":"read_failed"})");
}
