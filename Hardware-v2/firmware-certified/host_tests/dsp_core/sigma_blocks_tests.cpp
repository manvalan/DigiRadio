// uses-cert: stamp-file GOLD 4A6E-1A8B-ECF2-282F
/// @file
/// Tests of the split of a transfer into blocks and safeload groups.

#include <gtest/gtest.h>

#include <vector>

#include "dsp/sigma_blocks.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// The expected shape of one block.
// uses-cert: stamp GOLD 1B39-B77B-F270-B52D
struct Shape {
    std::uint16_t address;
    std::size_t offset;
    std::size_t size;
    bool operator==(const Shape&) const = default;
};

// uses-cert: stamp GOLD 5343-6EAA-AE9B-D12C
std::vector<Shape> shapes(const std::vector<BusBlock>& blocks)
{
    std::vector<Shape> out;
    for (const BusBlock& block : blocks) {
        out.push_back({block.address.value(), block.offset.value(),
                       block.size.value()});
    }
    return out;
}

// uses-cert: stamp GOLD BEF9-4851-C409-62C6
std::vector<Shape> blocks(std::uint16_t address, std::size_t size)
{
    return shapes(blocksOf(AdauAddress{address}, ByteCount{size}));
}

// uses-cert: stamp GOLD F5C0-D9DE-E939-6273
std::vector<Shape> groups(std::uint16_t address, std::size_t size)
{
    return shapes(safeloadGroupsOf(AdauAddress{address}, ByteCount{size}));
}

// uses-cert: stamp GOLD C0AB-6DB8-A0CC-5201
TEST(SigmaBlocks, KeepsOneLargestBlockWhole)
{
    const std::vector<Shape> one{{kSigmaDm1Address, 0, kSigmaOneBlock}};
    EXPECT_EQ(blocks(kSigmaDm1Address, kSigmaOneBlock), one);
}

// uses-cert: stamp GOLD D77D-DD45-A0AC-6F00
TEST(SigmaBlocks, AdvancesByMemoryWords)
{
    const std::vector<Shape> two{
        {kSigmaDm1Address, 0, kSigmaOneBlock},
        {kSigmaDm1Address + kSigmaBlockWords, kSigmaOneBlock,
         kSigmaOneWord}};
    EXPECT_EQ(blocks(kSigmaDm1Address, kSigmaBlockAndWord), two);
}

// uses-cert: stamp GOLD 08AB-6932-B551-7404
TEST(SigmaBlocks, AdvancesByRegisters)
{
    const std::vector<Shape> two{
        {kPllCtrl0Address, 0, kSigmaOneBlock},
        {kPllCtrl0Address + kSigmaBlockRegisters, kSigmaOneBlock, 2}};
    EXPECT_EQ(blocks(kPllCtrl0Address, kSigmaBlockAndRegister), two);
}

// uses-cert: stamp GOLD B75A-8593-746D-5FC8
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
