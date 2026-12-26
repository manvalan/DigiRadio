// uses-cert: stamp-file GOLD 7C9C-08EA-8CB3-3FE1
/// @file
/// The whole program v5 sent as SigmaStudio+ messages reaches a fake chip
/// unchanged.

#include <gtest/gtest.h>

#include <fstream>
#include <iterator>

#include <algorithm>

#include "dsp/program_image.hpp"
#include "dsp/sigma_bridge_core.hpp"
#include "dsp/sigma_parser.hpp"
#include "fakes.hpp"
#include "service_bench.hpp"
#include "sigma_frames.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// The bytes the bus received, joined over the blocks of one message.
// uses-cert: stamp GOLD 718F-8135-9C37-BADB
Buffer joined(const std::vector<fakes::BusWrite>& writes)
{
    Buffer all;
    for (const auto& write : writes) {
        all.insert(all.end(), write.data.begin(), write.data.end());
    }
    return all;
}

/// The committed image of program v5.
// uses-cert: stamp GOLD 8B87-6A15-A851-8E5B
Buffer v5Image()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// A bridge on a fresh fake chip.
// uses-cert: stamp GOLD 5A73-4F10-510E-6510
struct Chip {
    fakes::CallLog log;
    fakes::FakeAdauBus bus{log};
    fakes::FakeDelay delay{log};
    fakes::FakeAnalogPower power;
    ProgramOriginTracker origin;
    SigmaBridgeCore bridge{bus, delay, SigmaPolicy{power}, origin};
};

/// Sends one record of the image as one message and checks what arrives.
// uses-cert: stamp GOLD E6D9-4302-5FD7-ED72
void expectDownloaded(const ImageRecord& record)
{
    Chip chip;
    Frame frame = writeFrame(record.address, record.data.size());
    std::ranges::copy(record.data, frame.begin() + kSigmaHeaderSize);
    SigmaFrameParser parser;
    ASSERT_TRUE(parser.feed(frame).has_value());
    ASSERT_TRUE(chip.bridge.execute(
        parser.next().value(), BridgeScope::Program).has_value());
    EXPECT_EQ(joined(chip.bus.writes()),
              Buffer(record.data.begin(), record.data.end()));
}

// uses-cert: stamp GOLD 18F7-650D-1330-CB41
TEST(SigmaDownload, CarriesEveryRecordOfProgramV5)
{
    const Buffer bytes = v5Image();
    const auto image = ProgramImage::parse(bytes);
    ASSERT_TRUE(image.has_value());
    std::size_t largest = 0;
    for (const ImageRecord& record : image->records()) {
        if (record.kind == RecordKind::Write) {
            largest = std::max(largest, record.data.size());
            expectDownloaded(record);
        }
    }
    EXPECT_EQ(largest, kSigmaV5LargestBytes);
}

}  // namespace
}  // namespace dsp::test
