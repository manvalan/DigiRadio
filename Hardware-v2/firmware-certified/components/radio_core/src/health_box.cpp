// uses-cert: stamp-file GOLD 5FFD-7A3D-C8F2-CC00
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 1628-156A-367F-1622
HealthBox::HealthBox(const StoreReport& store) : store_(store)
{
    published_.store = store;
}

// uses-cert: stamp GOLD 3D1A-41B3-AE44-3E8A
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD 6B8C-FA05-8D3F-869B
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD C8B5-26BC-B746-455E
void HealthBox::publish(RadioHealth readings)
{
    readings.store = store_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
}

// uses-cert: stamp GOLD 5CC1-7A1D-CF0A-65A6
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 0425-6670-B5CA-4A5B
StoreState HealthBox::storeState() const noexcept
{
    return store_.state;
}

}  // namespace radio
