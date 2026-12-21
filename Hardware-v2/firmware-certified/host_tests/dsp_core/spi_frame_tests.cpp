// uses-cert: stamp-file GOLD B926-0426-9902-319C
/// @file
/// Host tests of the 3-byte header of the ADAU1452 SPI slave port.

#include <cstdint>

#include <gtest/gtest.h>

#include "dsp/spi_frame.hpp"
#include "dsp_test_constants.hpp"

/// A write to PLL_CTRL0 starts with chip address 0, write, then 0xF000.
// uses-cert: stamp GOLD 1901-66A8-7787-5853
TEST(SpiFrame, WriteToPllControlHasTheDocumentedBytes)
{
    const auto header = dsp::spiHeader(dsp::SpiOp::Write, dsp::kRegPllCtrl0);
    EXPECT_EQ(header[0], dsp::test::kWritePllFirst);
    EXPECT_EQ(header[1], dsp::test::kPllHigh);
    EXPECT_EQ(header[2], dsp::test::kPllLow);
}

/// A read sets the R/W bit and leaves the address bytes alone.
// uses-cert: stamp GOLD 0EC9-8EB2-6118-BD20
TEST(SpiFrame, ReadSetsOnlyTheReadBit)
{
    const auto header = dsp::spiHeader(dsp::SpiOp::Read, dsp::kRegPllCtrl0);
    EXPECT_EQ(header[0], dsp::test::kReadFirst);
    EXPECT_EQ(header[1], dsp::test::kPllHigh);
    EXPECT_EQ(header[2], dsp::test::kPllLow);
}

/// The address goes out high byte first.
// uses-cert: stamp GOLD 7B4E-5C5C-C392-8AB0
TEST(SpiFrame, AddressIsBigEndian)
{
    const auto header =
        dsp::spiHeader(dsp::SpiOp::Write, dsp::test::kDistinctAddress);
    EXPECT_EQ(header[1], dsp::test::kDistinctHigh);
    EXPECT_EQ(header[2], dsp::test::kDistinctLow);
}

/// Both ends of the address space are carried unchanged.
// uses-cert: stamp GOLD 39E8-4C58-F8B2-DBE5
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
// uses-cert: stamp GOLD AA4B-6EDC-6F3D-C91D
TEST(SpiFrame, HeaderHasTheDocumentedLength)
{
    const auto header = dsp::spiHeader(dsp::SpiOp::Read, 0);
    EXPECT_EQ(header.size(), dsp::test::kHeaderSize);
    EXPECT_EQ(dsp::kHeaderBytes, dsp::test::kHeaderSize);
}
