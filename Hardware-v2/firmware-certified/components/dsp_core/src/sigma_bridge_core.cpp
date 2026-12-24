// uses-cert: stamp-file GOLD 9A82-4D32-5442-1CD6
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
// uses-cert: stamp GOLD F56A-F45B-BCF7-008F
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
// uses-cert: stamp GOLD DC81-C9B0-F919-8E2E
std::vector<BusBlock> transfersOf(const SigmaWrite& write)
{
    const AdauAddress first{write.address};
    const ByteCount size{write.data.size()};
    return write.mode == SigmaWriteMode::Safeload
        ? safeloadGroupsOf(first, size)
        : blocksOf(first, size);
}

}  // namespace

// uses-cert: stamp GOLD 6A08-B526-9B65-7FC9
std::expected<void, DspError> SigmaBridgeCore::execute(
    const SigmaRequest& request, BridgeScope scope)
{
    const auto* read = std::get_if<SigmaRead>(&request);
    response_ = read ? encodeReadFailure(read->address, read->length)
                     : std::vector<std::uint8_t>{};
    return policy_.admits(request, scope).and_then([this, &request] {
        return std::visit(
            [this](const auto& asked) { return carryOut(asked); }, request);
    });
}

// uses-cert: stamp GOLD 719A-8F44-543F-2712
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

/// The origin is marked before the bus is used: a failed write may have
/// changed the program. The wait follows even a failed write.
// uses-cert: stamp GOLD 8FDA-8A5A-D91D-1267
std::expected<void, DspError> SigmaBridgeCore::carryOut(
    const SigmaWrite& write)
{
    if (SigmaPolicy::bringsForeignProgram(write)) {
        origin_.markForeign();
    }
    const auto done = send(write);
    if (std::ranges::contains(kSigmaSlowRegisters, write.address)) {
        delay_.waitMs(kSigmaSlowRegisterMs);
    }
    return done;
}

// uses-cert: stamp GOLD C579-380C-1CAD-8404
std::expected<void, DspError> SigmaBridgeCore::send(const SigmaWrite& write)
{
    for (const BusBlock& block : transfersOf(write)) {
        if (const auto done = sendBlock(write, block); !done) {
            return done;
        }
    }
    return {};
}

// uses-cert: stamp GOLD 7E8B-CD92-5B9F-7C2F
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

// uses-cert: stamp GOLD 2790-C9EB-1538-BDF9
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
