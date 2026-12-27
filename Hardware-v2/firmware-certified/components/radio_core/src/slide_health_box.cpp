// uses-cert: stamp-file GOLD F2D0-1551-404A-D6F7
/// @file
/// The published health of the slideshow.

#include "radio/slide_health_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 70BB-997F-694E-7CB6
void SlideHealthBox::publish(const SlideHealth& health)
{
    const std::scoped_lock lock(mutex_);
    published_ = health;
}

// uses-cert: stamp GOLD 6F90-6784-7BA9-A4FC
SlideHealth SlideHealthBox::slides() const
{
    const std::scoped_lock lock(mutex_);
    return published_;
}

}  // namespace radio
