// uses-cert: stamp-file GOLD 1C88-0269-1E3B-B5DB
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

// uses-cert: stamp GOLD 6532-630B-4517-EFF0
std::expected<void, SourceError> Crossfade::before(OutputGate& /*gate*/)
{
    return {};
}

// uses-cert: stamp GOLD 22F9-594C-F609-F4AB
std::expected<void, SourceError> Crossfade::after(OutputGate& gate)
{
    return gate.openIfLeftMuted();
}

}  // namespace svc
