// uses-cert: stamp-file GOLD A862-F396-7087-4959
/// @file
/// Which SigmaStudio+ requests may reach the chip.

#include "dsp/sigma_policy.hpp"

#include "dsp/dsp_constants.hpp"
#include "dsp/register_span.hpp"
#include "dsp/zone_fit.hpp"

namespace dsp {

namespace {

// uses-cert: stamp GOLD B58C-A976-E0B3-0BF4
bool isAllowed(const SigmaRead& read)
{
    return read.chip == kChipAddress
        && insideImageZone(read.address, read.length);
}

/// A safeload moves words to data memory only, which lies below the program.
// uses-cert: stamp GOLD 96D7-B2E0-CD03-D798
bool isAllowed(const SigmaWrite& write)
{
    const std::size_t size = write.data.size();
    const bool inData = write.address + size / kCellBytes <= kProgramFirst;
    return write.chip == kChipAddress
        && insideImageZone(write.address, size)
        && (write.mode == SigmaWriteMode::Block || inData);
}

}  // namespace

// uses-cert: stamp GOLD 47E6-24F7-8D7C-F7D1
std::expected<void, DspError> SigmaPolicy::admits(
    const SigmaRequest& request) const
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    const bool allowed = std::visit(
        [](const auto& asked) { return isAllowed(asked); }, request);
    if (!allowed) {
        return std::unexpected(DspError::BadArgument);
    }
    return {};
}

// uses-cert: stamp GOLD 1C4D-619C-8E55-8312
bool SigmaPolicy::bringsForeignProgram(const SigmaWrite& write)
{
    const bool program = write.address >= kProgramFirst
        && write.address < kProgramEnd;
    return program
        || registerOffset(write.address, write.data, kRegSoftReset)
               .has_value();
}

}  // namespace dsp
