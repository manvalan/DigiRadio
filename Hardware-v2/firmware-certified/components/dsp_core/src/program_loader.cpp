// uses-cert: stamp-file GOLD 3320-9A2A-61C1-C451
/// @file
/// Download of the DSP program image.

#include "dsp/program_loader.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"
#include "dsp/register_span.hpp"

namespace dsp {

namespace {

using Block = std::vector<std::uint8_t>;

/// True for the register space, which has its own word size.
// uses-cert: stamp GOLD 0286-7E8F-2DCF-F0DB
bool isRegister(std::uint16_t address)
{
    return address >= kRegisterSpaceFirst;
}

/// Bytes held by one address at this place.
// uses-cert: stamp GOLD 1AF3-B0F5-EE9B-3DE0
std::size_t wordBytesAt(std::uint16_t address)
{
    return isRegister(address) ? kRegisterBytes : kMemoryWordBytes;
}

/// Puts the board value into the block if the block writes that register.
// uses-cert: stamp GOLD 8BC2-74E4-9C13-2A2B
void applyOverride(Block& block, std::uint16_t address,
    const std::optional<RegisterOverride>& replacement)
{
    if (!replacement) {
        return;
    }
    const auto offset =
        registerOffset(address, block, replacement->address);
    if (offset) {
        block[*offset] =
            static_cast<std::uint8_t>(replacement->value >> kByteBits);
        block[*offset + 1] =
            static_cast<std::uint8_t>(replacement->value & kByteMask);
    }
}

/// The first block of the bytes left to write at the address, as this board
/// sends it.
// uses-cert: stamp GOLD 8EE9-D6E1-6C5C-1CF5
Block boardBlock(std::span<const std::uint8_t> rest, std::uint16_t address,
    const ImagePatch& patch)
{
    const auto part = rest.first(std::min(kBlockMaxBytes, rest.size()));
    Block block{part.begin(), part.end()};
    applyOverride(block, address, patch.registerValue);
    if (patch.cells) {
        applyCellOverride(block, address, *patch.cells);
    }
    return block;
}

/// True when the chip answered and its core is not running yet: a silent or
/// idle word may still change, a bus error will not be waited out.
// uses-cert: stamp GOLD 7CA1-D5FF-F2DB-2AEC
bool isCorePending(const RegisterRead& status)
{
    return status && !isRunningState(CoreStatusWord{*status});
}

}  // namespace

// uses-cert: stamp GOLD 976D-AC0B-19B9-6E29
std::expected<void, DspError> ProgramLoader::load(
    const ProgramImage& image, const ImagePatch& patch)
{
    startWords_ = {};
    for (const ImageRecord& record : image.records()) {
        const auto done = runStep(record, patch);
        if (!done) {
            return done;
        }
    }
    return verifyStarted();
}

/// A delay record waits a fixed time: the delay count of the export has no
/// documented unit, so it is not used. The wait covers the PLL lock.
// uses-cert: stamp GOLD 2D67-E521-F37D-75FE
std::expected<void, DspError> ProgramLoader::runStep(
    const ImageRecord& record, const ImagePatch& patch)
{
    if (record.kind == RecordKind::Delay) {
        delay_.waitMs(kExportDelayWaitMs);
        return {};
    }
    return writeRecord(record, patch).transform(
        [this, &record] { settle(record.address); });
}

/// Gives the chip its time after a write that starts or stops the core.
// uses-cert: stamp GOLD BEFB-30BE-1A22-8F6A
void ProgramLoader::settle(std::uint16_t address)
{
    if (address == kRegHibernate || address == kRegStartCore) {
        delay_.waitMs(kCoreRegisterSettleMs);
    }
}

/// Writes one record in blocks the bus accepts, each at its own address.
// uses-cert: stamp GOLD A7E5-703C-D18B-09C7
std::expected<void, DspError> ProgramLoader::writeRecord(
    const ImageRecord& record, const ImagePatch& patch)
{
    const std::size_t word = wordBytesAt(record.address);
    for (std::size_t done = 0; done < record.data.size();
         done += kBlockMaxBytes) {
        const auto address =
            static_cast<std::uint16_t>(record.address + done / word);
        const auto written = writeBlock(address,
            boardBlock(record.data.subspan(done), address, patch));
        if (!written) {
            return written;
        }
    }
    return {};
}

/// Writes one block and, in memory, checks it right away.
// uses-cert: stamp GOLD DAEA-0CAE-8F31-9B0E
std::expected<void, DspError> ProgramLoader::writeBlock(
    std::uint16_t address, std::span<const std::uint8_t> block)
{
    return bus_.write(address, block).and_then([this, address, block] {
        return isRegister(address) ? std::expected<void, DspError>{}
                                   : verifyBlock(address, block);
    });
}

/// Passes only when the chip holds exactly the bytes sent.
// uses-cert: stamp GOLD B4F9-FD17-FD36-D43E
std::expected<void, DspError> ProgramLoader::verifyBlock(
    std::uint16_t address, std::span<const std::uint8_t> block)
{
    Block held(block.size());
    const auto read = bus_.read(address, held);
    if (!read) {
        return read;
    }
    if (!std::ranges::equal(held, block)) {
        return std::unexpected(DspError::Download);
    }
    return {};
}

/// Passes only when the chip itself reports a locked PLL and a running core.
// uses-cert: stamp GOLD 773C-E507-8A34-6ADB
std::expected<void, DspError> ProgramLoader::verifyStarted()
{
    const AdauRegisters registers{bus_};
    const RegisterRead pll = registers.read16(kRegPllLock);
    startWords_.pll = wordOf<PllLockWord>(pll);
    return verifyPllLocked(pll).and_then([this, &registers] {
        const RegisterRead status = awaitCore(registers);
        startWords_.status = wordOf<CoreStatusWord>(status);
        return verifyCoreRunning(status);
    });
}

/// Reads CORE_STATUS until the core runs, the bus fails or the window has
/// had its reads; the last read is the answer.
// uses-cert: stamp GOLD 81FC-96F9-5303-DA1B
RegisterRead ProgramLoader::awaitCore(const AdauRegisters& registers)
{
    constexpr auto reads = kCoreStatusWindowMs / kCoreStatusPollMs;
    RegisterRead status = registers.read16(kRegCoreStatus);
    for (std::uint32_t done = 1; done < reads && isCorePending(status);
         ++done) {
        delay_.waitMs(kCoreStatusPollMs);
        status = registers.read16(kRegCoreStatus);
    }
    return status;
}

}  // namespace dsp
