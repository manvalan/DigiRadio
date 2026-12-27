// uses-cert: stamp-file GOLD CD43-6025-4524-0A55
/// @file
/// The health of the slideshow, from the radio task to the box.

#include "radio/slide_health_feed.hpp"

namespace radio {

// uses-cert: stamp GOLD F4C1-A7DC-FF28-EEAA
SlideHealthFeed::SlideHealthFeed(const SlideCounters& counters,
                                 SlideMemoryState memory,
                                 SlideHealthBox& box) noexcept
    : counters_(counters), memory_(memory), box_(box)
{
}

// uses-cert: stamp GOLD AF3D-7AC1-E86B-6A55
void SlideHealthFeed::publish()
{
    box_.publish(SlideHealth{memory_, counters_});
}

}  // namespace radio
