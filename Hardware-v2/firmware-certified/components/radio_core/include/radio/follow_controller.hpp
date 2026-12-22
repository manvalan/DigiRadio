// uses-cert: stamp-file GOLD 5031-7EA2-DCB5-BA5E
/// @file
/// The periodic job of service following.
#pragma once

#include "core/monotonic_clock.hpp"
#include "radio/af_control_box.hpp"
#include "radio/dab_following.hpp"
#include "radio/fm_following.hpp"
#include "radio/following_work.hpp"
#include "radio/radio_use.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// What the controller works with. All must outlive it.
// uses-cert: stamp GOLD A5A3-2C77-CA62-92CB
struct FollowParts {
    FmFollowing& fm;
    DabFollowing& dab;
    const AfControlBox& control;
    const IRadioUse& use;
    IDelay& delay;
    const core::IMonotonicClock& clock;
};

/// Who follows now, and when it must let go: it never uses the chip while
/// disabled or while the radio is not listened to, and a user command comes
/// first. Only for the radio task.
// uses-cert: stamp GOLD 14A1-F4D0-F11F-A1E2
class FollowController final : public IFollowingWork {
public:
    explicit FollowController(const FollowParts& parts) noexcept;

    /// One turn, or the hand-back asked by prepareFor().
    [[nodiscard]] RadioStatus run(RadioHardware& radio) override;

    /// With nothing playing, the searches are forgotten.
    void follow(const Listening& now) override;

    [[nodiscard]] core::Delay<core::ms> period(
        core::Delay<core::ms> usual) const override;

    void prepareFor(const RadioCommand& command) override;

    [[nodiscard]] bool isBusy() const override;

private:
    /// How a search is to be ended.
    enum class HandBack : std::uint8_t { None, Restore, Drop };

    /// Ends the search as asked.
    [[nodiscard]] RadioStatus handBack(FollowDesk& desk, HandBack how);

    /// Gives the turn to whoever follows the band that plays.
    [[nodiscard]] RadioStatus advance(FollowDesk& desk);

    /// Whether following may act now.
    [[nodiscard]] bool isAllowed() const;

    FollowParts parts_;
    HandBack asked_ = HandBack::None;
};

}  // namespace radio
