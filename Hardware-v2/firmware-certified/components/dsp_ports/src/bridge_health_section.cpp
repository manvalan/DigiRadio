// uses-cert: stamp-file GOLD 32A7-C142-A04D-B0F8
/// @file
/// Health member of the SigmaStudio+ bridge.

#include "dsp_ports/bridge_health_section.hpp"

#include <cstddef>
#include <utility>

#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 3F9A-065A-20E1-482B
boot::SectionName BridgeHealthSection::name() const
{
    return boot::SectionName::fixed(kBridgeSectionName);
}

// uses-cert: stamp GOLD B407-80A4-863F-0C38
std::optional<boot::SectionValue> BridgeHealthSection::renderValue()
    const
{
    const dsp::BridgeStatusView status = control_.status();
    std::string json{R"({"bridge":")"};
    json += kBridgeStateTokens[static_cast<std::size_t>(status.state)];
    json += R"(","program":")";
    json += kProgramOriginTokens[static_cast<std::size_t>(status.program)];
    json += R"(","closed":")";
    json += kBridgeCloseTokens[static_cast<std::size_t>(status.closed)];
    json += R"("})";
    return boot::sectionValueOrNone(std::move(json));
}

}  // namespace dsp_ports
