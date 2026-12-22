// uses-cert: stamp-file GOLD F572-2F42-C5CD-C90E
/// @file
/// Host tests of the programme data and of its periodic read.

#include <string>
#include <thread>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "dls_values.hpp"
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
// uses-cert: stamp GOLD A66D-B412-331E-1F7D
radio::ServiceDataBlock labelBlock(const DlsPayload& payload)
{
    radio::ServiceDataBlock block;
    block.source = radio::DataSource::PadLabel;
    block.from = kOnAir;
    block.payload = payload;
    return block;
}

/// Data that follows the service on air.
// uses-cert: stamp GOLD 81DA-3FB9-2C21-B95F
struct DataRig {
    // uses-cert: stamp GOLD 8466-835E-DD2B-798A
    DataRig()
    {
        radio::Listening now;
        now.service = kOnAir;
        data.follow(now);
    }

    // uses-cert: stamp GOLD 09BD-64F4-5274-F8FC
    [[nodiscard]] std::string shown() const
    {
        return std::string(box.metadata().label.text.text());
    }

    radio::MetadataBox box;
    radio::ProgrammeData data{box};
    DlsPayload hello = messageOf("Hello");
};

// uses-cert: stamp GOLD 5741-8117-5B6C-EC9B
TEST(ProgrammeData, PublishesTheLabelOfTheServiceOnAir)
{
    DataRig rig;
    rig.data.accept(labelBlock(rig.hello));
    EXPECT_EQ(rig.shown(), "Hello");
    EXPECT_EQ(rig.box.metadata().counters.read, 1U);
}

// uses-cert: stamp GOLD 9540-459C-F1EC-758E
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

// uses-cert: stamp GOLD 20CF-70C3-C5D2-B55B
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

// uses-cert: stamp GOLD F212-FCF7-04A3-D337
TEST(ProgrammeData, AnotherServiceOrNoneClearsTheLabel)
{
    DataRig rig;
    rig.data.accept(labelBlock(rig.hello));
    rig.data.follow(radio::Listening{});
    EXPECT_EQ(rig.shown(), "");
}

// uses-cert: stamp GOLD 0476-3A50-A1C0-CA07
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
// uses-cert: stamp GOLD 2DE0-5056-BAC7-F343
struct JobRig {
    // uses-cert: stamp GOLD 6396-F4B2-749E-5BFE
    JobRig()
    {
        play();
    }

    // uses-cert: stamp GOLD 99EC-FD4B-2047-155D
    void play()
    {
        const auto channel = *radio::DabChannel::fromIndex(kLastIndex);
        ASSERT_TRUE(radio.service.handle(radio::command::TuneDab{channel})
                        .outcome);
    }

    ServiceRig radio;
    radio::ServiceBlockBuffer buffer;
    radio::MetadataBox box;
    radio::ProgrammeData data{box};
    radio::ServiceDataJob job{buffer, data};
};

/// A label payload as bytes of the chip.
// uses-cert: stamp GOLD 8236-DA7F-06D4-8C0A
Bytes bytesFor(const DlsPayload& label)
{
    Bytes payload;
    for (const std::byte each : label) {
        payload.push_back(std::to_integer<std::uint8_t>(each));
    }
    return payload;
}

// uses-cert: stamp GOLD 9FC8-821F-9397-DDD6
TEST(ServiceDataJob, WithNoServiceUsesNoBus)
{
    JobRig rig;
    const auto transfers = rig.radio.chip.transfers();
    EXPECT_TRUE(rig.radio.service.poll(rig.job));
    EXPECT_EQ(rig.radio.chip.transfers(), transfers);
}

// uses-cert: stamp GOLD 9A6E-AFE9-F6D5-3EFA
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
