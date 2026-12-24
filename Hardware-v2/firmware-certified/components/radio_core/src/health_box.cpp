// uses-cert: stamp-file GOLD EBD5-3FF1-B895-9985
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD C9D4-12E6-A62B-E9B7
HealthBox::HealthBox(const StoreReport& store) : store_(store)
{
    published_.store = store;
}

// uses-cert: stamp GOLD 72E7-93E3-E5E2-8CEC
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD 655E-D95D-9C85-6647
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD FA45-62E2-5B61-A5E6
void HealthBox::publish(RadioHealth readings)
{
    readings.store = store_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
    activity_ = BootActivity::Idle;
}

// uses-cert: stamp GOLD 3387-64F0-9B97-C10B
void HealthBox::noteBooting()
{
    const std::lock_guard lock(mutex_);
    activity_ = BootActivity::Booting;
}

// uses-cert: stamp GOLD 6532-D9E5-D501-CA8F
RadioBrief HealthBox::brief() const
{
    const std::lock_guard lock(mutex_);
    return activity_ == BootActivity::Booting ? RadioBrief::Booting
                                             : briefOf(published_);
}

// uses-cert: stamp GOLD 48DD-05F6-7189-ED25
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD B824-AF11-43B4-8123
const StoreReport& HealthBox::storeReport() const noexcept
{
    return store_;
}

}  // namespace radio
