// uses-cert: stamp-file GOLD D047-7A5E-A054-1789
/// @file
/// Health member of the SigmaStudio+ bridge.

#include "dsp_ports/bridge_health_section.hpp"

#include <cstddef>

#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD BD23-4FAE-5F22-505E
std::string_view BridgeHealthSection::name() const
{
    return kBridgeSectionName;
}

// uses-cert: stamp GOLD F6AF-1432-A77E-4F3A
std::optional<std::string> BridgeHealthSection::renderValue() const
{
    const dsp::BridgeStatusView status = control_.status();
    std::string json{R"({"bridge":")"};
    json += kBridgeStateTokens[static_cast<std::size_t>(status.state)];
    json += R"(","program":")";
    json += kProgramOriginTokens[static_cast<std::size_t>(status.program)];
    json += R"(","closed":")";
    json += kBridgeCloseTokens[static_cast<std::size_t>(status.closed)];
    json += R"("})";
    return json;
}

}  // namespace dsp_ports
