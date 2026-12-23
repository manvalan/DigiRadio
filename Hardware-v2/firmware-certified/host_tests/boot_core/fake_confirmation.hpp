// uses-cert: stamp-file GOLD 4B31-7274-BA50-FD19
/// @file
/// Fakes of what the confirmation waits for and of the guard, shared by the
/// host tests of the confirm cycle and of the start order.
#pragma once

#include <array>
#include <expected>
#include <vector>

#include "boot/analog_view.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/image_approval.hpp"
#include "boot/running_image.hpp"
#include "boot/site_consent_hook.hpp"
#include "fake_boot_state_query.hpp"
#include "fakes.hpp"
#include "test_constants.hpp"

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
// uses-cert: stamp GOLD 2E91-4782-8B30-733C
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

    /// Who gave the consent in force.
    // uses-cert: stamp GOLD EDE6-36D3-B0C2-BD59
    [[nodiscard]] boot::ConsentSource source() const override
    {
        return source_;
    }

    /// Changes asked so far, stored or not.
    // uses-cert: stamp GOLD 4685-0200-F79D-1279
    [[nodiscard]] std::size_t writes() const noexcept { return writes_; }

    /// Takes the consent back, reporting the failure when set to fail.
    // uses-cert: stamp GOLD E708-4901-8164-BE62
    std::expected<void, boot::ConsentError> withdraw() override
    {
        ++writes_;
        consent_ = boot::ConfirmConsent::Withheld;
        source_ = boot::ConsentSource::None;
        if (failing_) {
            return std::unexpected(boot::ConsentError::StoreFailed);
        }
        return {};
    }

    /// Gives the consent, unless set to fail.
    // uses-cert: stamp GOLD 9353-5184-57E9-D41F
    std::expected<void, boot::ConsentError> grant() override
    {
        return keep(boot::ConsentSource::Owner);
    }

    /// Gives the consent of the site, unless set to fail.
    // uses-cert: stamp GOLD 775F-7DF6-B98B-853F
    std::expected<void, boot::ConsentError> grantFromSite() override
    {
        return keep(boot::ConsentSource::Site);
    }

private:
    // uses-cert: stamp GOLD 730D-56C9-24FB-9E9E
    std::expected<void, boot::ConsentError> keep(boot::ConsentSource source)
    {
        ++writes_;
        if (failing_) {
            return std::unexpected(boot::ConsentError::StoreFailed);
        }
        consent_ = boot::ConfirmConsent::Granted;
        source_ = source;
        return {};
    }

    boot::ConfirmConsent consent_ = boot::ConfirmConsent::Withheld;
    boot::ConsentSource source_ = boot::ConsentSource::None;
    bool failing_ = false;
    std::size_t writes_ = 0;
};

/// Digest of the image the fake board runs.
// uses-cert: stamp GOLD A029-E28E-1165-C3AB
[[nodiscard]] inline core::Sha256Digest runningImage()
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    raw.fill(boot_test::kRunningImageByte);
    return core::Sha256Digest{raw};
}

/// Running image whose appended digest is runningImage(), unless unreadable.
// uses-cert: stamp GOLD 13F6-E9C0-9C90-BE89
class FakeRunningImage final : public boot::IRunningImage {
public:
    /// Makes every later read fail.
    // uses-cert: stamp GOLD 008A-CF30-DC1F-3B6F
    void failRead() noexcept { failing_ = true; }

    /// Makes every later read succeed again.
    // uses-cert: stamp GOLD 8889-824A-450B-9080
    void healRead() noexcept { failing_ = false; }

    /// Reads made so far.
    // uses-cert: stamp GOLD FA7B-AA74-D23B-78DC
    [[nodiscard]] std::size_t reads() const noexcept
    {
        return answered_.size();
    }

    /// The digest, or the failure.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD 2CF4-D6A5-AFB4-A199
    appendedDigest() const override
    {
        answered_.push_back(failing_);
        if (failing_) {
            return std::unexpected(boot::BootError::SlotReadFailed);
        }
        return runningImage();
    }

private:
    bool failing_ = false;
    /// One entry per read: whether it failed.
    mutable std::vector<bool> answered_;
};

/// Approval source that answers what the test sets, and counts the reads.
// uses-cert: stamp GOLD 8EC7-B4F5-DED3-EEDB
class FakeImageApproval final : public boot::IImageApproval {
public:
    /// Makes every later read answer Approved.
    // uses-cert: stamp GOLD B4C5-793A-1967-FCBA
    void approve() noexcept { verdict_ = boot::ApprovalVerdict::Approved; }

    /// Reads made so far.
    // uses-cert: stamp GOLD DFA9-AD58-AF00-42DB
    [[nodiscard]] std::size_t reads() const noexcept
    {
        return asked_.size();
    }

    /// Whether the last read asked about the running image.
    // uses-cert: stamp GOLD AC94-72D6-5C5F-DC04
    [[nodiscard]] bool askedTheRunningImage() const noexcept
    {
        return !asked_.empty() && asked_.back() == runningImage();
    }

    /// The verdict last set, noting the read.
    // uses-cert: stamp GOLD 1665-BE7A-BEF2-EFF2
    [[nodiscard]] boot::ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const override
    {
        asked_.push_back(image);
        return verdict_;
    }

private:
    boot::ApprovalVerdict verdict_ = boot::ApprovalVerdict::Withheld;
    mutable std::vector<core::Sha256Digest> asked_;
};

/// The site of one board: its fake approval and the real hook over it.
// uses-cert: stamp GOLD 24F5-3DFB-E6C7-FC57
struct FakeSite {
    /// Hook over the consent and the progress of the board.
    // uses-cert: stamp GOLD 9D26-2847-70C5-1B69
    FakeSite(boot::IConfirmConsent& consent, boot::ConfirmProgress& progress)
        : hook(boot::SiteConsentParts{approval, consent, progress, image})
    {
    }

    /// Fake approval source.
    FakeImageApproval approval;
    /// Fake running image.
    FakeRunningImage image;
    /// Real hook over it.
    boot::SiteConsentHook hook;
};

/// The analog view, the window and the consent of one board.
// uses-cert: stamp GOLD 4103-D603-B677-34D3
struct FakeConfirmation {
    /// Conditions as the confirm cycle takes them.
    // uses-cert: stamp GOLD 17C2-CA51-AEFC-E9ED
    [[nodiscard]] boot::ConfirmConditions conditions() noexcept
    {
        return boot::ConfirmConditions{analog, window, consent, progress,
                                       stability, site.hook};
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
    /// Site, which approves nothing until told to.
    FakeSite site{consent, progress};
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
