// uses-cert: stamp-file GOLD 315F-821A-678D-CF92
/// @file
/// Host tests of the data blocks and of their reader.

#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "radio/service_data_reader.hpp"
#include "service_data_values.hpp"
#include "tuner_rig.hpp"

namespace {

using namespace radio_test;

/// Keeps what it is given.
// uses-cert: stamp GOLD 6EBD-AB07-15B7-F4A7
class RecordingSink final : public radio::IServiceDataSink {
public:
    // uses-cert: stamp GOLD E220-7A57-28C6-26BD
    void accept(const radio::ServiceDataBlock& block) override
    {
        blocks.push_back(block);
        sizes.push_back(block.payload.size());
    }

    // uses-cert: stamp GOLD E2F4-CC28-1DE6-2BB1
    void note(radio::DataLoss loss) override { losses.push_back(loss); }

    std::vector<radio::ServiceDataBlock> blocks;
    std::vector<std::size_t> sizes;
    std::vector<radio::DataLoss> losses;
};

/// A reader over a chip that runs DAB.
// uses-cert: stamp GOLD 63DD-58E6-5BC5-5F4C
struct ReaderRig {
    TunerRig chip{radio::BootState::booted(radio::Band::Dab)};
    radio::ServiceBlockBuffer buffer;
    radio::ServiceDataReader reader{buffer};
    radio::TunerLink link{chip.transport, chip.boot, chip.stc,
                          radio::Band::Dab};
    RecordingSink sink;

    // uses-cert: stamp GOLD DBEC-45CF-3783-8C8A
    void queue(const HeaderFields& fields)
    {
        chip.spi.addReply(blockReply(fields, {}), kReadsPerPeek);
    }

    // uses-cert: stamp GOLD 5AF4-332B-BD68-49FA
    void block(const HeaderFields& fields)
    {
        chip.spi.addReply(blockReply(fields, kBlockPayload), kReadsPerTake);
    }
};

// uses-cert: stamp GOLD B1BB-11B1-B678-4622
radio::RadioResult<std::optional<radio::ServiceDataBlock>> parsed(
    const Bytes& raw)
{
    return radio::SiReply::parse(raw).and_then(radio::parseServiceBlock);
}

// uses-cert: stamp GOLD D937-1791-F926-8A00
TEST(ServiceData, CommandBytes)
{
    const Bytes peek = {kDataOpcode, kPeekArg};
    const Bytes take = {kDataOpcode, kTakeArg};
    EXPECT_EQ(bytesOf(radio::peekServiceData().bytes()), peek);
    EXPECT_EQ(bytesOf(radio::takeServiceData(
                          radio::ServiceDataAck::Acknowledge)
                          .bytes()),
              take);
}

// uses-cert: stamp GOLD C254-E34A-12FF-FF64
TEST(ServiceData, ReadsTheHeader)
{
    const Bytes raw = blockReply({.source = kSrcPadMot, .total = 2},
                                 kBlockPayload);
    const auto block = parsed(raw);
    ASSERT_TRUE(block.has_value() && block->has_value());
    EXPECT_EQ((*block)->source, radio::DataSource::PadData);
    EXPECT_EQ((*block)->dscty, radio::DataServiceType::Mot);
    EXPECT_EQ((*block)->from.serviceId.value(), kDataService);
    EXPECT_EQ((*block)->from.componentId.value(), kDataComponent);
    EXPECT_EQ((*block)->part.total.value(), 2);
    EXPECT_EQ((*block)->payload.size(), kBlockPayload.size());
}

// uses-cert: stamp GOLD DE15-E294-A38F-E5BD
TEST(ServiceData, RefusesWhatItCannotRead)
{
    EXPECT_FALSE(parsed(blockReply({.source = kSrcReserved}, kBlockPayload)));
    EXPECT_FALSE(parsed(blockReply({.state = kStateBeyond}, kBlockPayload)));
    EXPECT_FALSE(parsed(dataHeader({}, kTooLong)));
    Bytes cut = dataHeader({}, 0);
    cut.pop_back();
    EXPECT_FALSE(parsed(cut));
    const auto empty = parsed(dataHeader({}, 0));
    ASSERT_TRUE(empty.has_value());
    EXPECT_FALSE(empty->has_value());
}

// uses-cert: stamp GOLD 8F96-8A1C-465E-86B3
TEST(ServiceDataReader, AnEmptyQueueIsOnlyLookedAt)
{
    ReaderRig rig;
    rig.queue({.waiting = 0});
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    EXPECT_EQ(rig.chip.writes().size(), 1U);
    EXPECT_TRUE(rig.sink.blocks.empty());
}

// uses-cert: stamp GOLD C5A2-A32A-775F-5D63
TEST(ServiceDataReader, TakesAtMostEightBlocksATurn)
{
    ReaderRig rig;
    rig.queue({.flags = kOvfl, .waiting = kNineBlocks});
    rig.block({});
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    EXPECT_EQ(rig.sink.blocks.size(), kEightBlocks);
    EXPECT_EQ(rig.sink.sizes.front(), kBlockPayload.size());
    ASSERT_EQ(rig.sink.losses.size(), 1U);
    EXPECT_EQ(rig.sink.losses.front(), radio::DataLoss::Overflow);
}

// uses-cert: stamp GOLD C4B5-4347-A119-D3D1
TEST(ServiceDataReader, DiscardsABlockLongerThanItsBuffer)
{
    ReaderRig rig;
    rig.queue({});
    rig.chip.spi.addReply(dataHeader({}, kTooLong), kReadsPerPeek);
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    ASSERT_EQ(rig.sink.losses.size(), 1U);
    EXPECT_EQ(rig.sink.losses.front(), radio::DataLoss::Discarded);
}

// uses-cert: stamp GOLD AFE5-36D5-E66B-9826
TEST(ServiceDataReader, DiscardsAMalformedBlock)
{
    ReaderRig rig;
    rig.queue({});
    rig.block({.source = kSrcReserved});
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    ASSERT_EQ(rig.sink.losses.size(), 1U);
    EXPECT_TRUE(rig.sink.blocks.empty());
}

// uses-cert: stamp GOLD 4C19-141A-A90F-66BF
TEST(ServiceDataReader, TouchesNoBusOutOfItsBand)
{
    ReaderRig rig;
    rig.chip.boot = FakeBootStatus{radio::BootState::booted(radio::Band::Fm)};
    EXPECT_FALSE(rig.reader.drain(rig.link, rig.sink));
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

// uses-cert: stamp GOLD B1CA-09E7-BD8E-8E13
TEST(ServiceDataReader, FailsWithTheBus)
{
    ReaderRig rig;
    rig.chip.spi.breakBus();
    EXPECT_FALSE(rig.reader.drain(rig.link, rig.sink));
}

}  // namespace
