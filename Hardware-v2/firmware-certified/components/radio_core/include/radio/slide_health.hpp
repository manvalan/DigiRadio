// uses-cert: stamp-file GOLD C03F-05A2-8EE0-842C
/// @file
/// The health of the slideshow, as the radio task publishes it.
#pragma once

#include <cstdint>

#include "radio/slide_collector.hpp"

namespace radio {

/// Where the pictures of the slideshow are kept.
enum class SlideMemoryState : std::uint8_t {
    /// In the buffers taken from the PSRAM at the start.
    Psram,
    /// Nowhere: no buffer was taken, so no slideshow.
    None,
};

/// The memory of the slideshow and what became of its data, as one copy.
// uses-cert: stamp GOLD 5796-7A31-FA7E-27B6
struct SlideHealth {
    /// Where the pictures are kept.
    SlideMemoryState memory = SlideMemoryState::None;
    /// The counters of the collector at the publish.
    SlideCounters counters{};
};

/// The health of the slideshow as last published; reading it asks nothing
/// of the radio task.
// uses-cert: stamp GOLD 7198-3750-8D37-6489
class ISlideHealthSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ISlideHealthSource() = default;

    /// A copy of the last publish; safe from any task.
    [[nodiscard]] virtual SlideHealth slides() const = 0;
};

}  // namespace radio
