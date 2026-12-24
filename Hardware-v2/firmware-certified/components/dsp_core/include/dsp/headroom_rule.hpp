// uses-cert: stamp-file GOLD 516F-0459-420B-2E5A
/// @file
/// The room kept ahead of the sum of the inputs, and when to write it. Pure
/// functions.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "dsp/headroom_constants.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mix_strips.hpp"

namespace dsp::mixer {

/// The largest boost of the active equalizer curve.
using EqBoost = core::Bounded<core::Level<core::ddB>, EqBoostRange>;

/// When the headroom is written, with respect to the strips.
enum class HeadroomOrder : std::uint8_t {
    /// The next one keeps more room: write it first.
    BeforeStrips,
    /// The next one keeps less room: write it last.
    AfterStrips,
    /// Nothing to write.
    Unchanged,
};

/// The headroom for those open inputs and that boost; the two causes add,
/// and the result stops at the lowest headroom.
[[nodiscard]] Headroom headroomFor(OpenInputCount open, EqBoost boost);

/// When to write `next` in place of `current`.
[[nodiscard]] HeadroomOrder headroomOrder(Headroom current, Headroom next);

}  // namespace dsp::mixer
