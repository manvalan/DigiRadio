// uses-cert: stamp-file GOLD E4B0-5FD8-FDDB-A74F
/// @file
/// The published health.

#include "radio/health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 8D31-AE0E-60DA-CFD5
HealthBox::HealthBox(const ImagesReport& images) : images_(images)
{
    published_.images = images;
}

// uses-cert: stamp GOLD ECD2-1688-3D51-5164
void HealthBox::noteImages(const ImagesReport& images)
{
    images_ = images;
}

// uses-cert: stamp GOLD 00F5-9DD2-1380-5BA4
void HealthBox::record(const RadioStatus& outcome) noexcept
{
    lastError_.reset();
    if (!outcome && outcome.error() != RadioError::AnalogOff) {
        lastError_ = outcome.error();
    }
}

// uses-cert: stamp GOLD 8EB6-8ED2-A4E0-28F0
void HealthBox::noteFailure(const RadioStatus& outcome) noexcept
{
    if (!outcome) {
        record(outcome);
    }
}

// uses-cert: stamp GOLD 2B9C-FAE4-D460-FD5C
void HealthBox::publish(RadioHealth readings)
{
    readings.images = images_;
    readings.lastError = lastError_;
    const std::lock_guard lock(mutex_);
    published_ = readings;
    activity_ = BootActivity::Idle;
}

// uses-cert: stamp GOLD 9FA2-B1F3-7382-24C7
void HealthBox::noteBooting()
{
    const std::lock_guard lock(mutex_);
    activity_ = BootActivity::Booting;
}

// uses-cert: stamp GOLD DE03-2037-E270-3D9F
RadioBrief HealthBox::brief() const
{
    const std::lock_guard lock(mutex_);
    return activity_ == BootActivity::Booting ? RadioBrief::Booting
                                             : briefOf(published_);
}

// uses-cert: stamp GOLD 76CF-8473-2CE6-92E5
RadioHealth HealthBox::health() const
{
    const std::lock_guard lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD FEF7-8883-CCE7-2D88
const StoreReport& HealthBox::storeReport() const noexcept
{
    return images_.store;
}

}  // namespace radio
