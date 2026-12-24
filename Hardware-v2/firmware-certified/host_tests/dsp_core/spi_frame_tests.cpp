// uses-cert: stamp-file GOLD 934C-ED7B-1B86-6D3B
/// @file
/// Host tests of the 3-byte header of the ADAU1452 SPI slave port.

#include <cstdint>

#include <gtest/gtest.h>

#include "dsp/spi_frame.hpp"
#include "dsp_test_constants.hpp"

/// A write to PLL_CTRL0 starts with chip address 0, write, then 0xF000.
// uses-cert: stamp GOLD DB0C-24F8-AFBA-6C38
TEST(SpiFrame, WriteToPllControlHasTheDocumentedBytes)
{
    const auto header = dsp::spiHeader(dsp::SpiOp::Write, dsp::kRegPllCtrl0);
    EXPECT_EQ(header[0], dsp::test::kWritePllFirst);
    EXPECT_EQ(header[1], dsp::test::kPllHigh);
    EXPECT_EQ(header[2], dsp::test::kPllLow);
}

/// A read sets the R/W bit and leaves the address bytes alone.
// uses-cert: stamp GOLD A57D-BF92-ACD8-FE7D
TEST(SpiFrame, ReadSetsOnlyTheReadBit)
{
    const auto header = dsp::spiHeader(dsp::SpiOp::Read, dsp::kRegPllCtrl0);
    EXPECT_EQ(header[0], dsp::test::kReadFirst);
    EXPECT_EQ(header[1], dsp::test::kPllHigh);
    EXPECT_EQ(header[2], dsp::test::kPllLow);
}

/// The address goes out high byte first.
// uses-cert: stamp GOLD 36CF-5C29-AF55-747C
TEST(SpiFrame, AddressIsBigEndian)
{
    const auto header =
        dsp::spiHeader(dsp::SpiOp::Write, dsp::test::kDistinctAddress);
    EXPECT_EQ(header[1], dsp::test::kDistinctHigh);
    EXPECT_EQ(header[2], dsp::test::kDistinctLow);
}

/// Both ends of the address space are carried unchanged.
// uses-cert: stamp GOLD 36D7-C206-51C6-5C5E
TEST(SpiFrame, ExtremeAddressesAreCarriedUnchanged)
{
    const auto low =
        dsp::spiHeader(dsp::SpiOp::Write, dsp::test::kLowestAddress);
    const auto high =
        dsp::spiHeader(dsp::SpiOp::Write, dsp::test::kHighestAddress);
    EXPECT_EQ(low[1], 0);
    EXPECT_EQ(low[2], 0);
    EXPECT_EQ(high[1], dsp::test::kFullByte);
    EXPECT_EQ(high[2], dsp::test::kFullByte);
}

/// The header length is the one the data sheet gives.
// uses-cert: stamp GOLD B41D-8267-4979-3016
TEST(SpiFrame, HeaderHasTheDocumentedLength)
{
    const auto header = dsp::spiHeader(dsp::SpiOp::Read, 0);
    EXPECT_EQ(header.size(), dsp::test::kHeaderSize);
    EXPECT_EQ(dsp::kHeaderBytes, dsp::test::kHeaderSize);
}
