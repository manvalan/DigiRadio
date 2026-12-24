// uses-cert: stamp-file GOLD 5832-1BE9-6E5B-55BC
/// @file
/// Verdict on the image store.

#include "diag_radio/si4684_store_check.hpp"

#include <algorithm>
#include <utility>

#include "diag/reading_stamp.hpp"
#include "diag_radio/diag_radio_constants.hpp"
#include "radio_health/store_member_constants.hpp"

namespace diag {
namespace {

/// The state as the verdict sees it: a valid header with an image that is
/// not good counts as a bad CRC.
// uses-cert: stamp GOLD 3020-EA7F-E746-8C3C
radio::StoreState judgedState(const radio::StoreReport& store)
{
    const bool allGood = std::ranges::all_of(store.images, [](const auto& i) {
        return i.verdict == radio::ImageVerdict::Good;
    });
    if (store.state == radio::StoreState::Valid && !allGood) {
        return radio::StoreState::CrcBad;
    }
    return store.state;
}

/// Passed for a valid store, otherwise Failed with the state.
// uses-cert: stamp GOLD 8BB0-AFDD-E218-E375
Reading storeVerdict(const radio::StoreReport& store)
{
    const radio::StoreState state = judgedState(store);
    return makeReading(
        state == radio::StoreState::Valid ? Outcome::Passed : Outcome::Failed,
        radio_health::kStoreStateNames[std::to_underlying(state)]);
}

}  // namespace

// uses-cert: stamp GOLD 4C4C-377B-5AF7-EF23
Si4684StoreCheck::Si4684StoreCheck(
    const LateRadioHealth& health,
    const core::IMonotonicClock& clock) noexcept
    : health_(health), clock_(clock)
{
}

// uses-cert: stamp GOLD DEE5-B70C-C775-87F4
Reading Si4684StoreCheck::read() const
{
    const auto health = health_.health();
    if (!health) {
        return makeReading(Outcome::NotRun, kRadioNotBuiltDetail);
    }
    if (!health->images) {
        return makeReading(Outcome::NotRun, kStoreNotInspectedDetail);
    }
    Reading reading = storeVerdict(health->images->store);
    reading.takenAtMs = stampOf(clock_.now());
    return reading;
}

}  // namespace diag
