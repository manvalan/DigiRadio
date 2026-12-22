// uses-cert: stamp-file GOLD 836A-20F7-4E78-1F02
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
// uses-cert: stamp GOLD 48ED-7B94-4EB9-082F
std::size_t endOf(const SigmaWrite& write)
{
    const AdauAddress first{write.address};
    return write.address + write.data.size() / first.wordBytes().value();
}

// uses-cert: stamp GOLD CFB5-A86A-35A7-93F5
bool reachesMasterPins(const SigmaWrite& write)
{
    return write.address < kSigmaMasterPinsEnd
        && endOf(write) > kSigmaMasterPinsFirst;
}

/// A safeload moves words to data memory only, which lies below the
/// program; so does every write of BridgeScope::Parameters.
// uses-cert: stamp GOLD B14A-D315-5A51-3E9B
bool fitsScope(const SigmaWrite& write, BridgeScope scope)
{
    const bool anywhere = scope == BridgeScope::Program
        && write.mode == SigmaWriteMode::Block;
    return anywhere || endOf(write) <= kProgramFirst;
}

// uses-cert: stamp GOLD 8300-F773-2FBA-B13C
bool isAllowed(const SigmaRead& read, BridgeScope /*scope*/)
{
    return read.chip == kChipAddress
        && insideImageZone(read.address, read.length);
}

// uses-cert: stamp GOLD CEF7-FE0E-BF9C-5342
bool isAllowed(const SigmaWrite& write, BridgeScope scope)
{
    return write.chip == kChipAddress
        && insideImageZone(write.address, write.data.size())
        && !reachesMasterPins(write) && fitsScope(write, scope);
}

}  // namespace

// uses-cert: stamp GOLD A45A-042E-E6A2-AD9B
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

// uses-cert: stamp GOLD F5F6-192F-67C2-5A4D
bool SigmaPolicy::bringsForeignProgram(const SigmaWrite& write)
{
    const bool program = write.address >= kProgramFirst
        && write.address < kProgramEnd;
    return program
        || registerOffset(write.address, write.data, kRegSoftReset)
               .has_value();
}

}  // namespace dsp
