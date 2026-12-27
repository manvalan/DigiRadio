// uses-cert: stamp-file GOLD 032A-9951-2BB6-6935
/// @file
/// Audio and title come out the same wherever the reads are cut.

#include <gtest/gtest.h>

#include <algorithm>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "stream/icy_demux.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::IcyDemux;
using stream::IcyMetaInterval;
using namespace stream_test;

using Bytes = std::vector<std::uint8_t>;

// uses-cert: stamp GOLD AB84-F558-8983-0E0F
class CollectedAudio : public stream::IAudioBytes {
public:
    // uses-cert: stamp GOLD 9F76-7613-C417-B912
    void appendAudio(std::span<const std::uint8_t> bytes) override
    {
        EXPECT_FALSE(bytes.empty());
        heard.append(bytes.begin(), bytes.end());
    }

    std::string heard;
};

// uses-cert: stamp GOLD 2A75-B65E-1DCB-5F3C
void add(Bytes& wire, std::string_view text)
{
    wire.insert(wire.end(), text.begin(), text.end());
}

/// A block of metadata: its length byte and the text padded with zeros.
// uses-cert: stamp GOLD 9E7E-18A0-638D-D441
void addBlock(Bytes& wire, std::string text)
{
    const std::size_t units =
        (text.size() + kLengthUnit - 1) / kLengthUnit;
    text.resize(units * kLengthUnit, '\0');
    wire.push_back(static_cast<std::uint8_t>(units));
    add(wire, text);
}

// uses-cert: stamp GOLD 47E6-B05C-722D-C71D
IcyDemux demuxEvery(std::string_view interval)
{
    return IcyDemux(IcyMetaInterval::parse(interval).value());
}

/// Four audio stretches of kShortInterval bytes, then three more bytes.
// uses-cert: stamp GOLD 8823-A392-6BE6-4F6E
Bytes wholeStream()
{
    Bytes wire;
    add(wire, "aaaaaaaaaaaaaaaa");
    addBlock(wire, "StreamTitle='First';StreamUrl='';");
    add(wire, "bbbbbbbbbbbbbbbb");
    addBlock(wire, "");
    add(wire, "cccccccccccccccc");
    addBlock(wire, "StreamTitle='Don't stop';");
    add(wire, "dddddddddddddddd");
    addBlock(wire, "");
    add(wire, "eee");
    return wire;
}

const std::string kWholeAudio = "aaaaaaaaaaaaaaaabbbbbbbbbbbbbbbb"
                                "ccccccccccccccccddddddddddddddddeee";

// uses-cert: stamp GOLD 5F94-2F28-C976-CCA5
void expectWholeStream(const IcyDemux& demux, const CollectedAudio& out)
{
    EXPECT_EQ(out.heard, kWholeAudio);
    EXPECT_EQ(demux.title().text(), "Don't stop");
    EXPECT_EQ(demux.titleChanges(), 2);
}

// uses-cert: stamp GOLD 4D85-CCC0-7356-5215
TEST(IcyDemux, SeparatesAudioFromTheTitle)
{
    IcyDemux demux = demuxEvery(kShortInterval);
    CollectedAudio out;
    demux.push(wholeStream(), out);
    expectWholeStream(demux, out);
}

// uses-cert: stamp GOLD AC08-ECD6-3FAD-1682
TEST(IcyDemux, GivesTheSameWhereverTheStreamIsCutInTwo)
{
    const Bytes wire = wholeStream();
    const std::span<const std::uint8_t> all(wire);
    for (std::size_t cut = 0; cut <= wire.size(); ++cut) {
        SCOPED_TRACE(cut);
        IcyDemux demux = demuxEvery(kShortInterval);
        CollectedAudio out;
        demux.push(all.first(cut), out);
        demux.push(all.subspan(cut), out);
        expectWholeStream(demux, out);
    }
}

// uses-cert: stamp GOLD 8053-3542-EFF8-EE36
TEST(IcyDemux, GivesTheSameOneByteAtATime)
{
    IcyDemux demux = demuxEvery(kShortInterval);
    CollectedAudio out;
    for (const std::uint8_t byte : wholeStream()) {
        demux.push(std::span(&byte, 1), out);
    }
    expectWholeStream(demux, out);
}

// uses-cert: stamp GOLD 953D-91E5-A1A1-51E2
TEST(IcyDemux, PassesEverythingWithoutIcy)
{
    IcyDemux demux(IcyMetaInterval::none());
    CollectedAudio out;
    const Bytes wire = wholeStream();
    demux.push(wire, out);
    demux.push({}, out);
    EXPECT_EQ(out.heard, std::string(wire.begin(), wire.end()));
    EXPECT_TRUE(demux.title().empty());
    EXPECT_EQ(demux.titleChanges(), 0);
}

// uses-cert: stamp GOLD E715-E302-23DE-7199
TEST(IcyDemux, CountsOnlyRealChanges)
{
    IcyDemux demux = demuxEvery("1");
    CollectedAudio out;
    Bytes wire;
    for (const std::string_view block :
         {"StreamTitle='A';", "StreamTitle='A';", "StreamUrl='x';",
          "StreamTitle='cut", "StreamTitle='';"}) {
        add(wire, "z");
        addBlock(wire, std::string(block));
    }
    demux.push(wire, out);
    EXPECT_EQ(out.heard, "zzzzz");
    EXPECT_TRUE(demux.title().empty());
    EXPECT_EQ(demux.titleChanges(), 2);
}

// uses-cert: stamp GOLD 27D4-EDE2-2DC8-231A
TEST(IcyDemux, TakesTheLargestBlock)
{
    IcyDemux demux = demuxEvery("1");
    CollectedAudio out;
    std::string text = "StreamTitle='Long';";
    text.resize(kLargestBlock, ' ');
    Bytes wire;
    add(wire, "x");
    addBlock(wire, text);
    add(wire, "y");
    demux.push(wire, out);
    EXPECT_EQ(out.heard, "xy");
    EXPECT_EQ(demux.title().text(), "Long");
}

}  // namespace
