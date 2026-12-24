// uses-cert: stamp-file GOLD E0CD-9464-B5E7-8C6D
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
// uses-cert: stamp GOLD 3221-A188-2CC3-0AD7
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
// uses-cert: stamp GOLD C300-6DA1-CBCB-5920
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
