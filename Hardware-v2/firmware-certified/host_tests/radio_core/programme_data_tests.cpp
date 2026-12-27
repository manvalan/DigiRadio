// uses-cert: stamp-file GOLD 4871-87B8-979B-8F94
/// @file
/// Host tests of the programme data and of its periodic read.

#include <string>
#include <thread>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "dls_values.hpp"
#include "fake_slide_parts.hpp"
#include "radio/radio_activities.hpp"
#include "radio/service_data_job.hpp"
#include "service_data_values.hpp"
#include "service_rig.hpp"

namespace {

using namespace radio_test;

constexpr radio::DabServiceRef kOnAir{radio::DabServiceId{kDataService},
                                      radio::DabComponentId{kDataComponent}};

/// The first service of the canned ensemble.
constexpr radio::DabServiceRef kService{kFirstServiceId,
                                        kFirstComponents[0]};

/// A label block of the service on air.
// uses-cert: stamp GOLD B5A2-5934-F2FD-0A0E
radio::ServiceDataBlock labelBlock(const DlsPayload& payload)
{
    radio::ServiceDataBlock block;
    block.source = radio::DataSource::PadLabel;
    block.from = kOnAir;
    block.payload = payload;
    return block;
}

/// Data that follows the service on air.
// uses-cert: stamp GOLD 6DF5-AD7C-A873-8B71
struct DataRig {
    // uses-cert: stamp GOLD C69B-FC42-20F7-343A
    DataRig()
    {
        radio::Listening now;
        now.service = kOnAir;
        data.follow(now);
    }

    // uses-cert: stamp GOLD 29AE-4434-82C2-2614
    [[nodiscard]] std::string shown() const
    {
        return std::string(box.metadata().label.text.text());
    }

    radio::MetadataBox box;
    FakeSlideIntake slides;
    radio::ProgrammeData data{box, slides};
    DlsPayload hello = messageOf("Hello");
};

// uses-cert: stamp GOLD 7212-8F3F-AD1C-4171
TEST(ProgrammeData, PublishesTheLabelOfTheServiceOnAir)
{
    DataRig rig;
    rig.data.accept(labelBlock(rig.hello));
    EXPECT_EQ(rig.shown(), "Hello");
    EXPECT_EQ(rig.box.metadata().counters.read, 1U);
}

// uses-cert: stamp GOLD 7E2C-347E-B299-CDC3
TEST(ProgrammeData, DiscardsWhatIsNotAWholeBlockOfTheService)
{
    DataRig rig;
    radio::ServiceDataBlock other = labelBlock(rig.hello);
    other.from.serviceId = radio::DabServiceId{kOtherService};
    radio::ServiceDataBlock broken = labelBlock(rig.hello);
    broken.state = radio::ServiceState::Errored;
    radio::ServiceDataBlock cut = labelBlock(rig.hello);
    cut.part.total = core::Id<radio::BlockTotalTag>{2};
    rig.data.accept(other);
    rig.data.accept(broken);
    rig.data.accept(cut);
    EXPECT_EQ(rig.shown(), "");
    EXPECT_EQ(rig.box.metadata().counters.discarded, kRefusedBlocks);
}

// uses-cert: stamp GOLD 78C7-E968-6F1E-F245
TEST(ProgrammeData, AWrongLabelKeepsTheOldOne)
{
    DataRig rig;
    rig.data.accept(labelBlock(rig.hello));
    const DlsPayload wrong = payloadOf({kPrefixUnknown, kLinkZero});
    rig.data.accept(labelBlock(wrong));
    rig.data.note(radio::DataLoss::Overflow);
    EXPECT_EQ(rig.shown(), "Hello");
    EXPECT_EQ(rig.box.metadata().counters.discarded, 1U);
    EXPECT_EQ(rig.box.metadata().counters.lost, 1U);
}

// uses-cert: stamp GOLD A74E-C9E4-531A-FA71
TEST(ProgrammeData, PublishesTheServiceOnAirAndItsEnd)
{
    DataRig rig;
    EXPECT_EQ(rig.box.metadata().onAir, kOnAir);
    rig.data.follow(radio::Listening{});
    EXPECT_FALSE(rig.box.metadata().onAir.has_value());
}

// uses-cert: stamp GOLD F574-CDA7-144E-C9B4
TEST(ProgrammeData, AnotherServiceOrNoneClearsTheLabel)
{
    DataRig rig;
    rig.data.accept(labelBlock(rig.hello));
    rig.data.follow(radio::Listening{});
    EXPECT_EQ(rig.shown(), "");
}

// uses-cert: stamp GOLD 802C-E1AA-7542-7F4F
TEST(ProgrammeData, GivesTheMotBlocksToTheSlideshow)
{
    DataRig rig;
    auto block = labelBlock(rig.hello);
    block.source = radio::DataSource::PadData;
    rig.data.accept(block);
    EXPECT_TRUE(rig.slides.groups.empty());
    block.dscty = radio::DataServiceType::Mot;
    rig.data.accept(block);
    ASSERT_EQ(rig.slides.groups.size(), 1U);
    EXPECT_EQ(rig.slides.groups.front(), rig.hello);
}

// uses-cert: stamp GOLD CF13-91CC-E9F0-8C37
TEST(ProgrammeData, AServiceChangeResetsTheSlideshowOnce)
{
    DataRig rig;
    const int before = rig.slides.resets;
    rig.data.follow(radio::Listening{});
    rig.data.follow(radio::Listening{});
    EXPECT_EQ(rig.slides.resets, before + 1);
}

// uses-cert: stamp GOLD FA4E-D25A-8D68-6461
TEST(ProgrammeData, IsReadFromAnotherTaskWhileWritten)
{
    DataRig rig;
    std::thread reader([&] {
        for (std::size_t turn = 0; turn < kBlockReads; ++turn) {
            static_cast<void>(rig.box.metadata());
        }
    });
    for (std::size_t turn = 0; turn < kBlockReads; ++turn) {
        rig.data.accept(labelBlock(rig.hello));
    }
    reader.join();
    EXPECT_EQ(rig.shown(), "Hello");
}

/// The whole read over a service that plays.
// uses-cert: stamp GOLD 39C8-BC0D-F09D-5E5D
struct JobRig {
    // uses-cert: stamp GOLD B801-4AF5-4005-5CDA
    JobRig()
    {
        play();
    }

    // uses-cert: stamp GOLD A986-08E2-FAD4-16AF
    void play()
    {
        const auto channel = *radio::DabChannel::fromIndex(kLastIndex);
        ASSERT_TRUE(radio.service
                        .handle(radio::command::TuneDab{
                            channel, radio::TuneOrigin::Person})
                        .outcome);
    }

    ServiceRig radio;
    radio::ServiceBlockBuffer buffer;
    radio::MetadataBox box;
    FakeSlideIntake slides;
    radio::ProgrammeData data{box, slides};
    radio::ServiceDataJob job{buffer, data};
};

/// A label payload as bytes of the chip.
// uses-cert: stamp GOLD 4C62-BDFB-39A3-7408
Bytes bytesFor(const DlsPayload& label)
{
    Bytes payload;
    for (const std::byte each : label) {
        payload.push_back(std::to_integer<std::uint8_t>(each));
    }
    return payload;
}

// uses-cert: stamp GOLD 6B13-BD7F-4750-88EA
TEST(ServiceDataJob, WithNoServiceUsesNoBus)
{
    JobRig rig;
    const auto transfers = rig.radio.chip.transfers();
    EXPECT_TRUE(rig.radio.service.poll(rig.job));
    EXPECT_EQ(rig.radio.chip.transfers(), transfers);
}

// uses-cert: stamp GOLD 80F1-53F8-6449-FBE0
TEST(ServiceDataJob, ReadsTheLabelAndForgetsItWithTheService)
{
    JobRig rig;
    ASSERT_TRUE(
        rig.radio.service.handle(radio::command::LoadServices{}).outcome);
    ASSERT_TRUE(rig.radio.service
                    .handle(radio::command::StartService{kService})
                    .outcome);
    const Bytes payload = bytesFor(messageOf("Hello"));
    HeaderFields fields;
    fields.service = kService.serviceId.value();
    fields.component = kService.componentId.value();
    rig.radio.chip.replies().answerWith(radio_test::kSeenData,
                                        blockReply(fields, payload));
    EXPECT_TRUE(rig.radio.service.poll(rig.job));
    EXPECT_EQ(rig.box.metadata().label.text.text(), "Hello");
    ASSERT_TRUE(
        rig.radio.service.handle(radio::command::StopService{}).outcome);
    EXPECT_TRUE(rig.radio.service.poll(rig.job));
    EXPECT_TRUE(rig.box.metadata().label.text.empty());
}

}  // namespace
