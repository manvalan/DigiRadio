// uses-cert: stamp-file GOLD 8527-3F4B-119F-6115
/// @file
/// Host tests of the committed image of program v6 against its export.

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include "dsp/dsp_image_constants.hpp"
#include "dsp/program_image.hpp"
#include "export_v6_text.hpp"
#include "program_v6_test_constants.hpp"

namespace {

using Buffer = std::vector<std::uint8_t>;

/// The committed image of program v6.
// uses-cert: stamp GOLD 3338-12FF-47BB-73A6
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V6_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// Every number the pattern finds in the text, in order.
// uses-cert: stamp GOLD 873C-CC0C-938E-7A92
std::vector<unsigned> numbersIn(const std::string& text, const char* pattern)
{
    const std::regex token{pattern};
    std::vector<unsigned> found;
    for (std::sregex_iterator at{text.begin(), text.end(), token}, end;
         at != end; ++at) {
        found.push_back(static_cast<unsigned>(
            std::stoul(at->str(), nullptr, 0)));
    }
    return found;
}

/// The bytes of TxBuffer.dat: every entry is an address and its data.
// uses-cert: stamp GOLD 10E4-9E42-9AA3-0A66
Buffer txBytes()
{
    Buffer bytes;
    for (const unsigned byte :
         numbersIn(dsp::test::exportV6(dsp::test::kTxSuffix),
                   dsp::test::kByteToken)) {
        bytes.push_back(static_cast<std::uint8_t>(byte));
    }
    return bytes;
}

/// The records written one after the other as TxBuffer writes its entries.
// uses-cert: stamp GOLD 635B-ACCA-B34D-F656
Buffer asTxBytes(const dsp::ProgramImage& image)
{
    Buffer bytes;
    for (const dsp::ImageRecord& record : image.records()) {
        bytes.push_back(
            static_cast<std::uint8_t>(record.address >> dsp::kByteBits));
        bytes.push_back(
            static_cast<std::uint8_t>(record.address & dsp::kByteMask));
        bytes.insert(bytes.end(), record.data.begin(), record.data.end());
    }
    return bytes;
}

}  // namespace

/// The committed file is the one whose digest the firmware names.
// uses-cert: stamp GOLD 6820-A5A9-7471-18EE
TEST(ProgramImageV6, CommittedFileHasTheExpectedDigest)
{
    EXPECT_EQ(std::string_view{DSP_PROGRAM_V6_SHA256}, dsp::kImageV6Sha256);
}

/// The records are the entries of the download of the export, in order.
// uses-cert: stamp GOLD 9FE0-D8D8-4733-37FD
TEST(ProgramImageV6, DownloadIsTheTxBufferOfTheExport)
{
    const Buffer bytes = committedImage();
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    const auto counts = numbersIn(
        dsp::test::exportV6(dsp::test::kNumBytesSuffix),
        dsp::test::kCountToken);
    ASSERT_EQ(image->records().size(), counts.size());
    EXPECT_TRUE(std::ranges::equal(image->records(), counts, {},
        [](const dsp::ImageRecord& record) { return record.data.size(); }));
    EXPECT_EQ(asTxBytes(*image), txBytes());
}
