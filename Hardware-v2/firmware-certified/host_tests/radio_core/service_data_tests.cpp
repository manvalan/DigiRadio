// uses-cert: stamp-file GOLD 03BB-3069-2C27-0CEA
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
// uses-cert: stamp GOLD 16A2-CF6F-B377-5D42
class RecordingSink final : public radio::IServiceDataSink {
public:
    // uses-cert: stamp GOLD A902-B120-01FD-E66A
    void accept(const radio::ServiceDataBlock& block) override
    {
        blocks.push_back(block);
        sizes.push_back(block.payload.size());
    }

    // uses-cert: stamp GOLD 8135-173B-3377-4F85
    void note(radio::DataLoss loss) override { losses.push_back(loss); }

    std::vector<radio::ServiceDataBlock> blocks;
    std::vector<std::size_t> sizes;
    std::vector<radio::DataLoss> losses;
};

/// A reader over a chip that runs DAB.
// uses-cert: stamp GOLD 7D10-1AF0-F8E8-1F85
struct ReaderRig {
    TunerRig chip{radio::BootState::booted(radio::Band::Dab)};
    radio::ServiceBlockBuffer buffer;
    radio::ServiceDataReader reader{buffer};
    radio::TunerLink link{chip.transport, chip.boot, chip.stc,
                          radio::Band::Dab};
    RecordingSink sink;

    // uses-cert: stamp GOLD D342-EE8B-E03F-DD5D
    void queue(const HeaderFields& fields)
    {
        chip.spi.addReply(blockReply(fields, {}), kReadsPerPeek);
    }

    // uses-cert: stamp GOLD 067E-AC94-AF54-20C2
    void block(const HeaderFields& fields)
    {
        chip.spi.addReply(blockReply(fields, kBlockPayload), kReadsPerTake);
    }
};

// uses-cert: stamp GOLD 902A-8C37-0912-59A5
radio::RadioResult<std::optional<radio::ServiceDataBlock>> parsed(
    const Bytes& raw)
{
    return radio::SiReply::parse(raw).and_then(radio::parseServiceBlock);
}

// uses-cert: stamp GOLD 7A2D-AFF5-7593-D489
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

// uses-cert: stamp GOLD 21F0-CACD-8C3E-76A2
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

// uses-cert: stamp GOLD 7826-D518-4F11-F433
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

// uses-cert: stamp GOLD 9249-2FC0-B2CF-89B1
TEST(ServiceDataReader, AnEmptyQueueIsOnlyLookedAt)
{
    ReaderRig rig;
    rig.queue({.waiting = 0});
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    EXPECT_EQ(rig.chip.writes().size(), 1U);
    EXPECT_TRUE(rig.sink.blocks.empty());
}

// uses-cert: stamp GOLD 6700-B2AC-DDF1-5527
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

// uses-cert: stamp GOLD E0A2-7F81-274E-84C6
TEST(ServiceDataReader, DiscardsABlockLongerThanItsBuffer)
{
    ReaderRig rig;
    rig.queue({});
    rig.chip.spi.addReply(dataHeader({}, kTooLong), kReadsPerPeek);
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    ASSERT_EQ(rig.sink.losses.size(), 1U);
    EXPECT_EQ(rig.sink.losses.front(), radio::DataLoss::Discarded);
}

// uses-cert: stamp GOLD C406-832B-05EF-CC8C
TEST(ServiceDataReader, DiscardsAMalformedBlock)
{
    ReaderRig rig;
    rig.queue({});
    rig.block({.source = kSrcReserved});
    EXPECT_TRUE(rig.reader.drain(rig.link, rig.sink));
    ASSERT_EQ(rig.sink.losses.size(), 1U);
    EXPECT_TRUE(rig.sink.blocks.empty());
}

// uses-cert: stamp GOLD 2E01-C574-6760-779F
TEST(ServiceDataReader, TouchesNoBusOutOfItsBand)
{
    ReaderRig rig;
    rig.chip.boot = FakeBootStatus{radio::BootState::booted(radio::Band::Fm)};
    EXPECT_FALSE(rig.reader.drain(rig.link, rig.sink));
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

// uses-cert: stamp GOLD E2A5-7E8B-31E5-D7E5
TEST(ServiceDataReader, FailsWithTheBus)
{
    ReaderRig rig;
    rig.chip.spi.breakBus();
    EXPECT_FALSE(rig.reader.drain(rig.link, rig.sink));
}

}  // namespace
