// uses-cert: stamp-file GOLD A4B2-9FEE-3400-B445
/// @file
/// How the output is treated around a change of source.

#include "svc/switch_policy.hpp"

#include "svc/source_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 41D6-E165-8D37-7AC1
std::expected<void, SourceError> MuteAround::before(OutputGate& gate)
{
    if (!gate.close()) {
        return std::unexpected(SourceError::MuteFailed);
    }
    wait_.wait(kSourceMuteSettle);
    return {};
}

// uses-cert: stamp GOLD 13EA-D04A-6EE0-EF70
std::expected<void, SourceError> MuteAround::after(OutputGate& gate)
{
    return gate.open();
}

}  // namespace svc
