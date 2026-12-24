// uses-cert: stamp-file GOLD F55B-3FD4-8256-44F9
/// @file
/// The health of a radio that the start may or may not build.

#include "diag_radio/late_radio_health.hpp"

namespace diag {

// uses-cert: stamp GOLD E424-B4FC-D30D-877E
void LateRadioHealth::bind(const radio::IRadioHealthSource& source) noexcept
{
    source_.store(&source);
}

// uses-cert: stamp GOLD E116-1C78-D1BB-7470
std::optional<radio::RadioHealth> LateRadioHealth::health() const
{
    const radio::IRadioHealthSource* source = source_.load();
    if (source == nullptr) {
        return std::nullopt;
    }
    return source->health();
}

}  // namespace diag
