// uses-cert: stamp-file GOLD 5187-0E2F-F970-5C07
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

}  // namespace

// uses-cert: stamp GOLD 3E42-7575-69EF-0AB7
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

// uses-cert: stamp GOLD 5A36-9D35-4AD6-49E7
std::expected<void, DspError> SigmaBridgeCore::carryOut(
    const SigmaRead& read)
{
    std::vector<std::uint8_t> data(read.length);
    const auto done = bus_.read(read.address, data);
    if (done) {
        response_ = encodeReadResponse(read.address, data);
    }
    return done;
}

/// The session is marked before the bus is used: a failed write may have
/// changed the program. The wait follows even a failed write.
// uses-cert: stamp GOLD 1F22-B338-21E5-BA89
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

// uses-cert: stamp GOLD A069-9ED0-678B-4EA0
std::expected<void, DspError> SigmaBridgeCore::send(const SigmaWrite& write)
{
    if (write.mode == SigmaWriteMode::Safeload) {
        return safeload(write);
    }
    return bus_.write(write.address, write.data);
}

// uses-cert: stamp GOLD 83CD-22F3-6530-816E
std::expected<void, DspError> SigmaBridgeCore::safeload(
    const SigmaWrite& write)
{
    return planSafeload(write.address, wordsIn(write.data))
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        });
}

}  // namespace dsp
