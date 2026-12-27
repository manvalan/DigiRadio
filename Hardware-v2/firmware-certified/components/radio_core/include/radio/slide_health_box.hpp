// uses-cert: stamp-file GOLD 291A-F88A-AAA8-9C88
/// @file
/// The health of the slideshow published by the radio task for the others.
#pragma once

#include <mutex>

#include "radio/slide_health.hpp"

namespace radio {

/// One writer, the radio task, which owns the counters of the collector
/// and copies them here; any task may read. No memory and no data until
/// the first publish.
// uses-cert: stamp GOLD EF6E-264E-C29F-3A91
class SlideHealthBox final : public ISlideHealthSource {
public:
    /// Replaces the published copy.
    void publish(const SlideHealth& health);

    /// The copy as last published.
    [[nodiscard]] SlideHealth slides() const override;

private:
    mutable std::mutex mutex_;
    SlideHealth published_{};
};

}  // namespace radio
