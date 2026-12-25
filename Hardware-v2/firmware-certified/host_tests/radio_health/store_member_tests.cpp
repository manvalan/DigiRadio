// uses-cert: stamp-file GOLD 11C7-FCD0-FDC4-E6A0
/// @file
/// Exact text of the "store" member of the radio object.

#include <cstddef>
#include <utility>

#include <gtest/gtest.h>

#include "../radio_core/store_test_values.hpp"
#include "image_test_constants.hpp"
#include "radio_health/store_member.hpp"
#include "radio_health/store_member_constants.hpp"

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

/// The internal copy, in use by priority, with this store.
// uses-cert: stamp GOLD 0D74-FD4F-F12B-9FCD
radio::ImagesReport internalCopy(const radio::StoreReport& store)
{
    return {radio::SourceChoice::internal(radio::FallbackReason::Priority),
            store};
}

}  // namespace

/// An absent store has nothing to say about its images.
// uses-cert: stamp GOLD 0F00-A474-93A4-5A16
TEST(StoreMember, saysOnlyThatTheStoreIsAbsent)
{
    EXPECT_EQ(renderStoreMember(internalCopy(radio::StoreReport{})),
              R"({"state":"absent","source":"internal",)"
              R"("reason":"priority"})");
}

/// A valid store lists every image with its size and CRC.
// uses-cert: stamp GOLD 9419-2711-9EC2-047B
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
// uses-cert: stamp GOLD E7BF-9D4D-AF1C-6870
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
// uses-cert: stamp GOLD 09C2-F321-67F8-198E
TEST(StoreMember, namesTheCopyOnU3WithoutAReason)
{
    EXPECT_EQ(renderStoreMember({radio::SourceChoice::u3(), {}}),
              R"({"state":"absent","source":"u3"})");
}

/// Every reason has its name.
// uses-cert: stamp GOLD 15E2-135F-3E49-9B8C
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

/// The outcome of the first copy is named, where a copy is composed.
// uses-cert: stamp GOLD 556A-FBC3-CCDB-E8C2
TEST(StoreMember, namesWhatTheFirstCopyDid)
{
    const radio::ImagesReport pending{radio::SourceChoice::u3(), {},
                                      radio::MirrorOutcome::Pending};
    const radio::ImagesReport low{radio::SourceChoice::u3(), {},
                                  radio::MirrorOutcome::BatteryLow};
    EXPECT_EQ(renderStoreMember(pending),
              R"({"state":"absent","source":"u3","mirror":"pending"})");
    EXPECT_EQ(renderStoreMember(low),
              R"({"state":"absent","source":"u3","mirror":"battery_low"})");
}

/// Every outcome of the copy has a name.
// uses-cert: stamp GOLD 0B2C-CDFB-39C4-0A35
TEST(StoreMember, hasANameForEveryOutcomeOfTheCopy)
{
    EXPECT_EQ(radio_health::kMirrorOutcomeNames.size(),
              std::to_underlying(radio::MirrorOutcome::Failed) + 1U);
}
