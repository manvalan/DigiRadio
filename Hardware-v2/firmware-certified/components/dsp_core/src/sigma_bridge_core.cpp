// uses-cert: stamp-file GOLD 00CA-6C80-6C7F-17A3
/// @file
/// Executes SigmaStudio+ requests on the ADAU1452.

#include "dsp/sigma_bridge_core.hpp"

#include <algorithm>

#include "dsp/big_endian.hpp"
#include "dsp/safeload.hpp"
#include "dsp/sigma_constants.hpp"

namespace dsp {

namespace {

/// The parameter words of the bytes, whose size is a whole number of cells.
// uses-cert: stamp GOLD 2A63-D6CC-35DB-0984
std::vector<std::int32_t> wordsIn(std::span<const std::uint8_t> data)
{
    std::vector<std::int32_t> words;
    for (std::size_t at = 0; at < data.size(); at += kCellBytes) {
        words.push_back(static_cast<std::int32_t>(
            readBigEndian(data.subspan(at, kCellBytes))));
    }
    return words;
}

/// The transfers one write needs.
// uses-cert: stamp GOLD 872D-4B70-EADE-DDA0
std::vector<BusBlock> transfersOf(const SigmaWrite& write)
{
    const AdauAddress first{write.address};
    const ByteCount size{write.data.size()};
    return write.mode == SigmaWriteMode::Safeload
        ? safeloadGroupsOf(first, size)
        : blocksOf(first, size);
}

}  // namespace

// uses-cert: stamp GOLD 6C38-0674-915D-E228
std::expected<void, DspError> SigmaBridgeCore::execute(
    const SigmaRequest& request)
{
    const auto* read = std::get_if<SigmaRead>(&request);
    response_ = read ? encodeReadFailure(read->address, read->length)
                     : std::vector<std::uint8_t>{};
    return policy_.admits(request).and_then([this, &request] {
        return std::visit(
            [this](const auto& asked) { return carryOut(asked); }, request);
    });
}

// uses-cert: stamp GOLD 992E-67BF-6757-F5FF
std::expected<void, DspError> SigmaBridgeCore::carryOut(
    const SigmaRead& read)
{
    std::vector<std::uint8_t> data(read.length);
    const auto done = readBlocks(AdauAddress{read.address}, data);
    if (done) {
        response_ = encodeReadResponse(read.address, data);
    }
    return done;
}

/// The session is marked before the bus is used: a failed write may have
/// changed the program. The wait follows even a failed write.
// uses-cert: stamp GOLD 5B2D-B0BA-C912-A6B0
std::expected<void, DspError> SigmaBridgeCore::carryOut(
    const SigmaWrite& write)
{
    foreign_ = foreign_ || SigmaPolicy::bringsForeignProgram(write);
    const auto done = send(write);
    if (std::ranges::contains(kSigmaSlowRegisters, write.address)) {
        delay_.waitMs(kSigmaSlowRegisterMs);
    }
    return done;
}

// uses-cert: stamp GOLD 12A9-7917-9931-3E6D
std::expected<void, DspError> SigmaBridgeCore::send(const SigmaWrite& write)
{
    for (const BusBlock& block : transfersOf(write)) {
        if (const auto done = sendBlock(write, block); !done) {
            return done;
        }
    }
    return {};
}

// uses-cert: stamp GOLD 977B-2A82-65FA-DFE1
std::expected<void, DspError> SigmaBridgeCore::sendBlock(
    const SigmaWrite& write, const BusBlock& block)
{
    const auto bytes = std::span{write.data}.subspan(
        block.offset.value(), block.size.value());
    if (write.mode == SigmaWriteMode::Block) {
        return bus_.write(block.address.value(), bytes);
    }
    return planSafeload(block.address.value(), wordsIn(bytes))
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        });
}

// uses-cert: stamp GOLD 618E-6EC2-1C9B-05D7
std::expected<void, DspError> SigmaBridgeCore::readBlocks(
    AdauAddress first, std::span<std::uint8_t> out)
{
    for (const BusBlock& block : blocksOf(first, ByteCount{out.size()})) {
        const auto part =
            out.subspan(block.offset.value(), block.size.value());
        const auto done = bus_.read(block.address.value(), part);
        if (!done) {
            return done;
        }
    }
    return {};
}

}  // namespace dsp
