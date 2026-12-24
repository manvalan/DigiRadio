// uses-cert: stamp-file GOLD 681B-5DB8-22AB-B4D7
/// @file
/// Which SigmaStudio+ requests may reach the chip.

#include "dsp/sigma_policy.hpp"

#include "dsp/adau_address.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/register_span.hpp"
#include "dsp/sigma_constants.hpp"
#include "dsp/zone_fit.hpp"

namespace dsp {

namespace {

/// First address after the words of the write.
// uses-cert: stamp GOLD 40F4-5802-25A3-3891
std::size_t endOf(const SigmaWrite& write)
{
    const AdauAddress first{write.address};
    return write.address + write.data.size() / first.wordBytes().value();
}

// uses-cert: stamp GOLD 7B69-0D8D-1822-FDAF
bool reachesMasterPins(const SigmaWrite& write)
{
    return write.address < kSigmaMasterPinsEnd
        && endOf(write) > kSigmaMasterPinsFirst;
}

/// A safeload moves words to data memory only, which lies below the
/// program; so does every write of BridgeScope::Parameters.
// uses-cert: stamp GOLD 568F-877D-5DD6-98DB
bool fitsScope(const SigmaWrite& write, BridgeScope scope)
{
    const bool anywhere = scope == BridgeScope::Program
        && write.mode == SigmaWriteMode::Block;
    return anywhere || endOf(write) <= kProgramFirst;
}

// uses-cert: stamp GOLD F801-1935-091D-CE2A
bool isAllowed(const SigmaRead& read, BridgeScope /*scope*/)
{
    return read.chip == kChipAddress
        && insideImageZone(read.address, read.length);
}

// uses-cert: stamp GOLD 4A58-EEBC-4EDD-7802
bool isAllowed(const SigmaWrite& write, BridgeScope scope)
{
    return write.chip == kChipAddress
        && insideImageZone(write.address, write.data.size())
        && !reachesMasterPins(write) && fitsScope(write, scope);
}

}  // namespace

// uses-cert: stamp GOLD 817D-4962-50E7-EC98
std::expected<void, DspError> SigmaPolicy::admits(
    const SigmaRequest& request, BridgeScope scope) const
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    const bool allowed = std::visit(
        [scope](const auto& asked) { return isAllowed(asked, scope); },
        request);
    if (!allowed) {
        return std::unexpected(DspError::BadArgument);
    }
    return {};
}

// uses-cert: stamp GOLD 9506-1D96-F9B0-2FD2
bool SigmaPolicy::bringsForeignProgram(const SigmaWrite& write)
{
    const bool program = write.address >= kProgramFirst
        && write.address < kProgramEnd;
    return program
        || registerOffset(write.address, write.data, kRegSoftReset)
               .has_value();
}

}  // namespace dsp
