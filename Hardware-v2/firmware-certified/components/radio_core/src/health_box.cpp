// uses-cert: stamp-file GOLD 8F29-6AFA-6234-F532
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 2FBA-FB7A-CDD2-9A79
HealthBox::HealthBox(const StoreReport& store) : store_(store)
{
    published_.store = store;
}

// uses-cert: stamp GOLD 8067-C1F3-09A0-69C7
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD D89D-0F74-4E94-9337
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD E46F-EB4B-A692-23A5
void HealthBox::publish(RadioHealth readings)
{
    readings.store = store_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
    booting_ = false;
}

// uses-cert: stamp GOLD B59E-622A-2092-E8CC
void HealthBox::noteBooting()
{
    const std::lock_guard lock(mutex_);
    booting_ = true;
}

// uses-cert: stamp GOLD C150-4BE2-5D2D-99C3
RadioBrief HealthBox::brief() const
{
    const std::lock_guard lock(mutex_);
    return booting_ ? RadioBrief::Booting : briefOf(published_);
}

// uses-cert: stamp GOLD B946-5A7F-D468-6678
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 63C2-7053-E528-2BC1
const StoreReport& HealthBox::storeReport() const noexcept
{
    return store_;
}

}  // namespace radio
