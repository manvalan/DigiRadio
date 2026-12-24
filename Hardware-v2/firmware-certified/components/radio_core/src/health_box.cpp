// uses-cert: stamp-file GOLD 2E03-EFFC-E9E5-832C
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 8785-E257-36B8-BDE5
HealthBox::HealthBox(const ImagesReport& images) : images_(images)
{
    published_.images = images;
}

// uses-cert: stamp GOLD 7681-7346-1B39-3F4F
void HealthBox::noteImages(const ImagesReport& images)
{
    images_ = images;
}

// uses-cert: stamp GOLD 369E-23B8-E625-B099
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD EDDC-02D2-24A0-8E61
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD B1BE-B340-A134-49F6
void HealthBox::publish(RadioHealth readings)
{
    readings.images = images_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
    activity_ = BootActivity::Idle;
}

// uses-cert: stamp GOLD 7702-1D4B-591F-DE6B
void HealthBox::noteBooting()
{
    const std::lock_guard lock(mutex_);
    activity_ = BootActivity::Booting;
}

// uses-cert: stamp GOLD 4AA5-1413-D100-55CB
RadioBrief HealthBox::brief() const
{
    const std::lock_guard lock(mutex_);
    return activity_ == BootActivity::Booting ? RadioBrief::Booting
                                             : briefOf(published_);
}

// uses-cert: stamp GOLD 99A7-159D-7667-C042
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD F397-270D-11D9-7090
const StoreReport& HealthBox::storeReport() const noexcept
{
    return images_.store;
}

}  // namespace radio
