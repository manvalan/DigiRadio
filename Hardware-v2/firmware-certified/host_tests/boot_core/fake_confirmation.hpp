// uses-cert: stamp-file GOLD 792A-751F-D46C-5E3A
/// @file
/// Fakes of what the confirmation waits for and of the guard, shared by the
/// host tests of the confirm cycle and of the start order.
#pragma once

#include <expected>

#include "boot/analog_view.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/confirm_progress.hpp"
#include "fake_boot_state_query.hpp"
#include "fakes.hpp"

namespace fakes {

/// Analog view that the test switches on and off.
// uses-cert: stamp GOLD C970-DE6D-5E4F-8E69
class FakeAnalogView : public boot::IAnalogView {
public:
    /// Switches the domain on, counting the power-on.
    // uses-cert: stamp GOLD 55A9-A50E-3590-8166
    void powerOn() noexcept
    {
        epoch_ = on_ ? epoch_ : epoch_.next();
        on_ = true;
    }

    /// Switches the domain off.
    // uses-cert: stamp GOLD 1B4D-1439-733D-DA3A
    void powerOff() noexcept { on_ = false; }

    /// The state last set.
    // uses-cert: stamp GOLD 2957-186A-1A4A-8C90
    [[nodiscard]] bool analogOn() const override { return on_; }

    /// Epoch of the latest power-on.
    // uses-cert: stamp GOLD D644-1805-5ABA-7625
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch_;
    }

private:
    bool on_ = false;
    core::PowerEpoch epoch_{core::PowerEpoch::first()};
};

/// Consent kept in memory, which can refuse to store it.
// uses-cert: stamp GOLD 79D1-E1B5-E4A9-C5E5
class FakeConfirmConsent : public boot::IConfirmConsent {
public:
    /// Makes every later change fail.
    // uses-cert: stamp GOLD C0C1-3A6B-C8B2-80D5
    void failGrant() noexcept { failing_ = true; }

    /// Consent as last given.
    // uses-cert: stamp GOLD 90FF-D155-5F69-C3C0
    [[nodiscard]] boot::ConfirmConsent consent() const override
    {
        return consent_;
    }

    /// Changes asked so far, stored or not.
    // uses-cert: stamp GOLD 4685-0200-F79D-1279
    [[nodiscard]] std::size_t writes() const noexcept { return writes_; }

    /// Takes the consent back, reporting the failure when set to fail.
    // uses-cert: stamp GOLD E5F0-448E-31AF-9059
    std::expected<void, boot::ConsentError> withdraw() override
    {
        ++writes_;
        consent_ = boot::ConfirmConsent::Withheld;
        if (failing_) {
            return std::unexpected(boot::ConsentError::StoreFailed);
        }
        return {};
    }

    /// Gives the consent, unless set to fail.
    // uses-cert: stamp GOLD 7E67-4132-6A15-1BB3
    std::expected<void, boot::ConsentError> grant() override
    {
        ++writes_;
        if (failing_) {
            return std::unexpected(boot::ConsentError::StoreFailed);
        }
        consent_ = boot::ConfirmConsent::Granted;
        return {};
    }

private:
    boot::ConfirmConsent consent_ = boot::ConfirmConsent::Withheld;
    bool failing_ = false;
    std::size_t writes_ = 0;
};

/// The analog view, the window and the consent of one board.
// uses-cert: stamp GOLD 3B67-15E9-F987-238A
struct FakeConfirmation {
    /// Conditions as the confirm cycle takes them.
    // uses-cert: stamp GOLD 3523-D451-5F33-6019
    [[nodiscard]] boot::ConfirmConditions conditions() noexcept
    {
        return boot::ConfirmConditions{analog, window, consent, progress,
                                       stability};
    }

    /// Powers the domain on at the instant and gives the consent.
    // uses-cert: stamp GOLD 8209-B3CB-3C3E-5BB1
    void arrange(core::Instant<core::ms> now)
    {
        analog.powerOn();
        static_cast<void>(consent.grant());
        window.observe(boot::sampleOf(analog), now);
    }

    /// Switchable view of the analog domain.
    FakeAnalogView analog;
    /// Real window that counts the analog-on time.
    boot::AnalogOnWindow window;
    /// Consent in memory.
    FakeConfirmConsent consent;
    /// State of the running image, as the board reports it.
    FakeBootStateQuery image;
    /// Real progress over that state.
    boot::ConfirmProgress progress{image};
    /// Stable boot write, not tried until something records it.
    boot::StabilityRecord stability;
};

/// Reset history in memory and the real guard over it.
// uses-cert: stamp GOLD 86D4-19DE-6EBA-75A2
struct FakeGuarding {
    /// Guard over a history that writes to the log.
    // uses-cert: stamp GOLD A21B-8C3F-232F-803A
    explicit FakeGuarding(CallLog& log) : history(log) {}

    /// Fake reset history.
    FakeResetHistory history;
    /// Real guard over it.
    boot::BootLoopGuard guard{history, boot::kMaxAbnormalResets};
};

}  // namespace fakes
