// uses-cert: stamp-file GOLD A043-4973-E141-7DA2
/// @file
/// Download of the DSP program image.

#include "dsp/program_loader.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "dsp/adau_registers.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

namespace {

using Block = std::vector<std::uint8_t>;

/// True for the register space, which has its own word size.
// uses-cert: stamp GOLD D87A-8C47-55BD-C627
bool isRegister(std::uint16_t address)
{
    return address >= kRegisterSpaceFirst;
}

/// Bytes held by one address at this place.
// uses-cert: stamp GOLD 6318-CCB8-6225-F24D
std::size_t wordBytesAt(std::uint16_t address)
{
    return isRegister(address) ? kRegisterBytes : kMemoryWordBytes;
}

/// Puts the board value into the block if the block writes that register.
// uses-cert: stamp GOLD 6908-F183-53E7-8F90
void applyOverride(Block& block, std::uint16_t address,
    const std::optional<RegisterOverride>& replacement)
{
    if (!isRegister(address) || !replacement
        || replacement->address < address) {
        return;
    }
    const std::size_t offset =
        (replacement->address - address) * kRegisterBytes;
    if (offset < block.size()) {
        block[offset] =
            static_cast<std::uint8_t>(replacement->value >> kByteBits);
        block[offset + 1] =
            static_cast<std::uint8_t>(replacement->value & kByteMask);
    }
}

/// The first block of the bytes left to write at the address, as this board
/// sends it.
// uses-cert: stamp GOLD 3452-696A-E645-1F07
Block boardBlock(std::span<const std::uint8_t> rest, std::uint16_t address,
    const std::optional<RegisterOverride>& replacement)
{
    const auto part = rest.first(std::min(kBlockMaxBytes, rest.size()));
    Block block{part.begin(), part.end()};
    applyOverride(block, address, replacement);
    return block;
}

}  // namespace

// uses-cert: stamp GOLD 24AE-9E3D-D6A2-DBCA
std::expected<void, DspError> ProgramLoader::load(const ProgramImage& image,
    std::optional<RegisterOverride> replacement)
{
    for (const ImageRecord& record : image.records()) {
        const auto done = runStep(record, replacement);
        if (!done) {
            return done;
        }
    }
    return verifyStarted();
}

/// A delay record waits a fixed time: the delay count of the export has no
/// documented unit, so it is not used. The wait covers the PLL lock.
// uses-cert: stamp GOLD 9970-E55B-6039-4495
std::expected<void, DspError> ProgramLoader::runStep(
    const ImageRecord& record,
    const std::optional<RegisterOverride>& replacement)
{
    if (record.kind == RecordKind::Delay) {
        delay_.waitMs(kExportDelayWaitMs);
        return {};
    }
    return writeRecord(record, replacement);
}

/// Writes one record in blocks the bus accepts, each at its own address.
// uses-cert: stamp GOLD EA92-EC10-01DE-74D8
std::expected<void, DspError> ProgramLoader::writeRecord(
    const ImageRecord& record,
    const std::optional<RegisterOverride>& replacement)
{
    const std::size_t word = wordBytesAt(record.address);
    for (std::size_t done = 0; done < record.data.size();
         done += kBlockMaxBytes) {
        const auto address =
            static_cast<std::uint16_t>(record.address + done / word);
        const auto written = writeBlock(address,
            boardBlock(record.data.subspan(done), address, replacement));
        if (!written) {
            return written;
        }
    }
    return {};
}

/// Writes one block and, in memory, checks it right away.
// uses-cert: stamp GOLD 6632-CD5A-FA22-F711
std::expected<void, DspError> ProgramLoader::writeBlock(
    std::uint16_t address, std::span<const std::uint8_t> block)
{
    return bus_.write(address, block).and_then([this, address, block] {
        return isRegister(address) ? std::expected<void, DspError>{}
                                   : verifyBlock(address, block);
    });
}

/// Passes only when the chip holds exactly the bytes sent.
// uses-cert: stamp GOLD 2264-FD2D-4760-20E0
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
// uses-cert: stamp GOLD D0D0-3EE0-B50A-5923
std::expected<void, DspError> ProgramLoader::verifyStarted()
{
    const AdauRegisters registers{bus_};
    return verifyPllLocked(registers.read16(kRegPllCtrl0))
        .and_then([&registers] {
            return verifyCoreRunning(registers.read16(kRegCoreStatus));
        });
}

}  // namespace dsp
