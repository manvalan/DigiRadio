// uses-cert: stamp-file GOLD 0AE4-ECDB-F7B8-FA9A
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 0F5B-15B8-936E-D8D9
HealthBox::HealthBox(const StoreReport& store) : store_(store)
{
    published_.store = store;
}

// uses-cert: stamp GOLD 3ED7-8E15-F2B1-9A7C
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD 3D5F-F8C8-3BB8-EE1F
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD 5851-9C92-8BFB-2AE1
void HealthBox::publish(RadioHealth readings)
{
    readings.store = store_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
}

// uses-cert: stamp GOLD FD6B-31CB-0973-DD5C
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 5FFB-9FF8-552B-5595
const StoreReport& HealthBox::storeReport() const noexcept
{
    return store_;
}

}  // namespace radio
