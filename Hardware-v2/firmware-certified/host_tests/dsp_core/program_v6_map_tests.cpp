// uses-cert: stamp-file GOLD D0A5-F8D0-EDBE-B5D9
/// @file
/// Host tests of the v6 cell maps against the PARAM header of the export and
/// of the values the downloaded image leaves in the cells.

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <optional>
#include <regex>
#include <string>
#include <vector>

#include "dsp/big_endian.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/program_image.hpp"
#include "export_v6_text.hpp"
#include "program_v6_map_test_constants.hpp"

namespace {

using Buffer = std::vector<std::uint8_t>;

/// The number the PARAM header of the export gives for a name.
// uses-cert: stamp GOLD 9879-2260-718E-5F37
std::optional<unsigned> definedIn(const std::string& text, std::string name)
{
    const std::regex line{"#define " + name + "\\s+([0-9]+)"};
    std::smatch found;
    if (!std::regex_search(text, found, line)) {
        return std::nullopt;
    }
    return static_cast<unsigned>(std::stoul(found[1].str()));
}

/// The committed image of program v6, parsed.
// uses-cert: stamp GOLD C015-F4C9-9CD0-26C3
class ProgramV6Image : public ::testing::Test {
protected:
    /// The word the download leaves in a parameter cell, if it writes it.
    // uses-cert: stamp GOLD AF99-F772-D735-F9A9
    std::optional<std::int32_t> wordAt(unsigned cell) const
    {
        std::optional<std::int32_t> word;
        for (const dsp::ImageRecord& record : image_->records()) {
            const unsigned words = record.data.size() / dsp::test::kWordBytes;
            if (record.kind != dsp::RecordKind::Write
                || cell < record.address || cell >= record.address + words) {
                continue;
            }
            const std::size_t at =
                (cell - record.address) * dsp::test::kWordBytes;
            word = static_cast<std::int32_t>(dsp::readBigEndian(
                record.data.subspan(at, dsp::test::kWordBytes)));
        }
        return word;
    }

    /// Every stage of a bank holds in the image the words of its table.
    template <class Bases, class Words>
    // uses-cert: stamp GOLD C48D-8EB7-B8B2-9628
    void expectBank(const Bases& bases, const Words& defaults) const
    {
        for (std::size_t stage = 0; stage < bases.size(); ++stage) {
            for (std::size_t slot = 0; slot < defaults[stage].size();
                 ++slot) {
                EXPECT_EQ(wordAt(bases[stage] + slot), defaults[stage][slot])
                    << bases[stage] << " " << slot;
            }
        }
    }

    Buffer bytes_ = [] {
        std::ifstream file{DSP_PROGRAM_V6_PATH, std::ios::binary};
        return Buffer{std::istreambuf_iterator<char>{file}, {}};
    }();
    std::expected<dsp::ProgramImage, dsp::DspError> image_ =
        dsp::ProgramImage::parse(bytes_);
};

}  // namespace

/// Spot checks: the generated addresses are those of the PARAM header.
// uses-cert: stamp GOLD 3E58-1250-75B5-564B
TEST(CellMapV6, AddressesAreThoseOfTheExport)
{
    const std::string text = dsp::test::exportV6(dsp::test::kParamSuffix);
    for (const dsp::test::NamedCell& cell : dsp::test::kSpotCells) {
        EXPECT_EQ(definedIn(text, cell.define), cell.address) << cell.define;
    }
}

/// The volumes, mutes, bypasses, bank levels and test choice as downloaded.
// uses-cert: stamp GOLD E017-BF97-44DA-CFB1
TEST_F(ProgramV6Image, LeavesTheDefaultsTheFirmwareReliesOn)
{
    ASSERT_TRUE(image_);
    for (const dsp::test::CellDefault& cell : dsp::test::kDefaults) {
        EXPECT_EQ(wordAt(cell.address), cell.word) << cell.address;
    }
}

/// The words of every bank in the map are those the image writes.
// uses-cert: stamp GOLD 54CF-075D-35D2-0E5B
TEST_F(ProgramV6Image, LeavesTheBanksAsTheMapStatesThem)
{
    ASSERT_TRUE(image_);
    expectBank(dsp::v6::kEqABase, dsp::v6::kEqADefaults);
    expectBank(dsp::v6::kEqBBase, dsp::v6::kEqBDefaults);
    expectBank(dsp::v6::kSubsonicBase, dsp::v6::kSubsonicDefaults);
    expectBank(
        dsp::v6::kOutEqBluetoothBase, dsp::v6::kOutEqBluetoothDefaults);
    expectBank(dsp::v6::kOutEqEsp32Base, dsp::v6::kOutEqEsp32Defaults);
    expectBank(dsp::v6::kOutEqToslinkBase, dsp::v6::kOutEqToslinkDefaults);
}

/// The download never writes the S/PDIF output enable: it stays at reset.
// uses-cert: stamp GOLD 36BF-6EBD-D2D9-A7C6
TEST_F(ProgramV6Image, DoesNotTouchTheSpdifOutputEnable)
{
    ASSERT_TRUE(image_);
    const unsigned enable = dsp::test::kSpdifTxEnableRegister;
    EXPECT_TRUE(std::ranges::none_of(
        image_->records(), [enable](const dsp::ImageRecord& record) {
            const unsigned registers =
                record.data.size() / dsp::kRegisterBytes;
            return record.kind == dsp::RecordKind::Write
                && enable >= record.address
                && enable < record.address + registers;
        }));
}
