// uses-cert: stamp-file GOLD A6A2-45D7-6EF4-1EC0
/// @file
/// Tests of the split of a transfer into blocks and safeload groups.

#include <gtest/gtest.h>

#include <vector>

#include "dsp/sigma_blocks.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// The expected shape of one block.
// uses-cert: stamp GOLD 33B4-B268-E520-FFD1
struct Shape {
    std::uint16_t address;
    std::size_t offset;
    std::size_t size;
    bool operator==(const Shape&) const = default;
};

// uses-cert: stamp GOLD 4029-548D-A56A-A414
std::vector<Shape> shapes(const std::vector<BusBlock>& blocks)
{
    std::vector<Shape> out;
    for (const BusBlock& block : blocks) {
        out.push_back({block.address.value(), block.offset.value(),
                       block.size.value()});
    }
    return out;
}

// uses-cert: stamp GOLD 4D35-08C3-D73D-D677
std::vector<Shape> blocks(std::uint16_t address, std::size_t size)
{
    return shapes(blocksOf(AdauAddress{address}, ByteCount{size}));
}

// uses-cert: stamp GOLD 2281-3ABC-ACEE-D322
std::vector<Shape> groups(std::uint16_t address, std::size_t size)
{
    return shapes(safeloadGroupsOf(AdauAddress{address}, ByteCount{size}));
}

// uses-cert: stamp GOLD A9E9-8181-2D5F-2F17
TEST(SigmaBlocks, KeepsOneLargestBlockWhole)
{
    const std::vector<Shape> one{{kSigmaDm1Address, 0, kSigmaOneBlock}};
    EXPECT_EQ(blocks(kSigmaDm1Address, kSigmaOneBlock), one);
}

// uses-cert: stamp GOLD 4173-044B-CFDF-9D11
TEST(SigmaBlocks, AdvancesByMemoryWords)
{
    const std::vector<Shape> two{
        {kSigmaDm1Address, 0, kSigmaOneBlock},
        {kSigmaDm1Address + kSigmaBlockWords, kSigmaOneBlock,
         kSigmaOneWord}};
    EXPECT_EQ(blocks(kSigmaDm1Address, kSigmaBlockAndWord), two);
}

// uses-cert: stamp GOLD 6AC2-59D3-83F9-307F
TEST(SigmaBlocks, AdvancesByRegisters)
{
    const std::vector<Shape> two{
        {kPllCtrl0Address, 0, kSigmaOneBlock},
        {kPllCtrl0Address + kSigmaBlockRegisters, kSigmaOneBlock, 2}};
    EXPECT_EQ(blocks(kPllCtrl0Address, kSigmaBlockAndRegister), two);
}

// uses-cert: stamp GOLD 73C1-B81F-46BA-7A3F
TEST(SigmaBlocks, GroupsASafeloadByFiveWords)
{
    const std::vector<Shape> three{
        {kSigmaDataAddress, 0, kSigmaFiveWords},
        {kSigmaDataAddress + kSigmaGroupWords, kSigmaFiveWords,
         kSigmaFiveWords},
        {kSigmaDataAddress + kSigmaTwoGroupsWords, 2 * kSigmaFiveWords,
         kSigmaTwoWordBytes}};
    EXPECT_EQ(groups(kSigmaDataAddress, kSigmaTwelveWords), three);
    EXPECT_EQ(groups(kSigmaDataAddress, kSigmaFiveWords).size(), 1);
    EXPECT_EQ(groups(kSigmaDataAddress, kSigmaSixWords).size(), 2);
}

}  // namespace
}  // namespace dsp::test
