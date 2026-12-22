// uses-cert: stamp-file GOLD C310-A723-772D-3EA0
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 54FC-DDAE-29DE-3CE3
HealthBox::HealthBox(const StoreReport& store) : store_(store)
{
    published_.store = store;
}

// uses-cert: stamp GOLD 615B-0B00-DC36-3CA6
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD 246A-D7EE-0B30-5294
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD 1823-8158-32F3-3981
void HealthBox::publish(RadioHealth readings)
{
    readings.store = store_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
    activity_ = BootActivity::Idle;
}

// uses-cert: stamp GOLD 3A99-6DDE-F34B-CB00
void HealthBox::noteBooting()
{
    const std::lock_guard lock(mutex_);
    activity_ = BootActivity::Booting;
}

// uses-cert: stamp GOLD 4D83-4BD4-459D-CCF4
RadioBrief HealthBox::brief() const
{
    const std::lock_guard lock(mutex_);
    return activity_ == BootActivity::Booting ? RadioBrief::Booting
                                             : briefOf(published_);
}

// uses-cert: stamp GOLD 2A6F-2B9E-B7BC-2429
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 7276-7CC5-1ED9-CFFB
const StoreReport& HealthBox::storeReport() const noexcept
{
    return store_;
}

}  // namespace radio
