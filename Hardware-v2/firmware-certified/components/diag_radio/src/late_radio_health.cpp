// uses-cert: stamp-file GOLD 783D-D59B-EBB8-2F6F
/// @file
/// The health of a radio that the start may or may not build.

#include "diag_radio/late_radio_health.hpp"

namespace diag {

// uses-cert: stamp GOLD F79F-9F12-F126-2C12
void LateRadioHealth::bind(const radio::IRadioHealthSource& source) noexcept
{
    source_.store(&source);
}

// uses-cert: stamp GOLD 5E22-7C3C-603E-EE4B
std::optional<radio::RadioHealth> LateRadioHealth::health() const
{
    const radio::IRadioHealthSource* source = source_.load();
    if (source == nullptr) {
        return std::nullopt;
    }
    return source->health();
}

}  // namespace diag
