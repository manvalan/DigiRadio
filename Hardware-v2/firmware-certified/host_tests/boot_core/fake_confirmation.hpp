// uses-cert: stamp-file GOLD B7DA-235F-BF0F-A6BA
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
#include "boot/reject_restart.hpp"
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
// uses-cert: stamp GOLD 3D74-9F03-3425-34BF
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

    /// Scope of the consent in force.
    // uses-cert: stamp GOLD C712-188C-A2EB-E4AF
    [[nodiscard]] boot::ConsentScope scope() const override
    {
        return scope_;
    }

    /// Changes asked so far, stored or not.
    // uses-cert: stamp GOLD 4685-0200-F79D-1279
    [[nodiscard]] std::size_t writes() const noexcept { return writes_; }

    /// Takes the consent back, reporting the failure when set to fail.
    // uses-cert: stamp GOLD F48A-C6F8-AF7C-F11B
    std::expected<void, boot::ConsentError> withdraw() override
    {
        ++writes_;
        consent_ = boot::ConfirmConsent::Withheld;
        source_ = boot::ConsentSource::None;
        scope_ = boot::ConsentScope::Trial;
        if (failing_) {
            return std::unexpected(boot::ConsentError::StoreFailed);
        }
        return {};
    }

    /// Gives the consent, unless set to fail.
    // uses-cert: stamp GOLD 8725-CCAF-4068-BFE9
    std::expected<void, boot::ConsentError> grant() override
    {
        return keep(boot::ConsentSource::Owner, boot::ConsentScope::Trial);
    }

    /// Gives the consent of the site, unless set to fail.
    // uses-cert: stamp GOLD 46CF-53A7-AD62-E5D8
    std::expected<void, boot::ConsentError> grantFromSite(
        boot::ConsentScope scope) override
    {
        return keep(boot::ConsentSource::Site, scope);
    }

private:
    // uses-cert: stamp GOLD D569-A52D-1962-83C9
    std::expected<void, boot::ConsentError> keep(boot::ConsentSource source,
                                                 boot::ConsentScope scope)
    {
        ++writes_;
        if (failing_) {
            return std::unexpected(boot::ConsentError::StoreFailed);
        }
        consent_ = boot::ConfirmConsent::Granted;
        source_ = source;
        scope_ = scope;
        return {};
    }

    boot::ConfirmConsent consent_ = boot::ConfirmConsent::Withheld;
    boot::ConsentSource source_ = boot::ConsentSource::None;
    boot::ConsentScope scope_ = boot::ConsentScope::Trial;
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
// uses-cert: stamp GOLD 5AC3-8B47-AD4D-2F6B
class FakeImageApproval final : public boot::IImageApproval {
public:
    /// Makes every later read answer Approved.
    // uses-cert: stamp GOLD B4C5-793A-1967-FCBA
    void approve() noexcept { verdict_ = boot::ApprovalVerdict::Approved; }

    /// Makes every later read answer Released: Michele tried it himself.
    // uses-cert: stamp GOLD ED44-4A59-EDF8-25A2
    void release() noexcept { verdict_ = boot::ApprovalVerdict::Released; }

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
// uses-cert: stamp GOLD F08A-48BE-D711-7B18
struct FakeSite {
    /// Hook over the consent and the progress of the board.
    // uses-cert: stamp GOLD 8355-B1B7-184B-2E02
    FakeSite(boot::IConfirmConsent& consent, boot::ConfirmProgress& progress)
        : hook(boot::SiteConsentParts{
              approval, consent, progress, image,
              boot::ReleaseVersion::of(boot_test::kCleanVersionText)})
    {
    }

    /// Fake approval source.
    FakeImageApproval approval;
    /// Fake running image.
    FakeRunningImage image;
    /// Real hook over it.
    boot::SiteConsentHook hook;
};

/// Mute and analog off, written to the log the test gives.
// uses-cert: stamp GOLD BEAD-91F1-66ED-34FD
class FakeRestartQuiet final : public boot::IRestartQuiet {
public:
    /// Writes every later call to the log, which must outlive this.
    // uses-cert: stamp GOLD F769-3A40-DF9A-7152
    void logTo(CallLog& log) noexcept { log_ = &log; }

    /// Records the mute.
    // uses-cert: stamp GOLD B0C6-6073-1E87-66AF
    void mute() override { note("quiet.mute"); }

    /// Records the analog off.
    // uses-cert: stamp GOLD 58D4-2F19-B59D-8AB1
    void analogOff() override { note("quiet.analogOff"); }

private:
    // uses-cert: stamp GOLD 85F0-4E7A-1529-34F9
    void note(const char* call)
    {
        if (log_ != nullptr) {
            log_->record(call);
        }
    }

    CallLog* log_ = nullptr;
};

/// Note of the restart kept in memory, which outlives a cycle as the board's
/// storage outlives a boot.
// uses-cert: stamp GOLD E949-38AA-DA33-14B5
class FakeRejectNote final : public boot::IRejectRestartNote {
public:
    /// Writes every later record to the log, which must outlive this.
    // uses-cert: stamp GOLD 92F4-4F7E-31F0-D02B
    void logTo(CallLog& log) noexcept { log_ = &log; }

    /// Makes every later read fail.
    // uses-cert: stamp GOLD A428-EF14-1F38-7C21
    void failRead() noexcept { readFails_ = true; }

    /// Makes every later record fail.
    // uses-cert: stamp GOLD 645E-3301-C27A-5A55
    void failWrite() noexcept { writeFails_ = true; }

    /// What was recorded.
    [[nodiscard]] std::expected<boot::RejectRestartMade, boot::HistoryError>
    // uses-cert: stamp GOLD 1579-6045-CE6B-4367
    read() const noexcept override
    {
        if (readFails_) {
            return std::unexpected(boot::HistoryError::ReadFailed);
        }
        return made_;
    }

    /// Records the restart, unless set to fail.
    // uses-cert: stamp GOLD 1EDC-C36B-0BCC-B627
    [[nodiscard]] std::expected<void, boot::HistoryError> record() noexcept
        override
    {
        if (log_ != nullptr) {
            log_->record("note.record");
        }
        if (writeFails_) {
            return std::unexpected(boot::HistoryError::WriteFailed);
        }
        made_ = boot::RejectRestartMade::Yes;
        return {};
    }

private:
    CallLog* log_ = nullptr;
    boot::RejectRestartMade made_ = boot::RejectRestartMade::No;
    bool readFails_ = false;
    bool writeFails_ = false;
};

/// The restart after a failed rejection of one board: fakes and the real
/// decision over them.
// uses-cert: stamp GOLD 5AE6-7689-58A4-837D
struct FakeRejectRestart {
    /// Decides over the state of the given image.
    // uses-cert: stamp GOLD 56B8-BABD-4F36-0FE9
    explicit FakeRejectRestart(const boot::IBootStateQuery& image)
        : restart(boot::RejectRestartParts{image, quiet, note})
    {
    }

    /// Writes mute, analog off and note to the log, which must outlive this.
    // uses-cert: stamp GOLD 51AE-3683-50F2-BA06
    void logTo(CallLog& log) noexcept
    {
        quiet.logTo(log);
        note.logTo(log);
    }

    /// Fake mute and analog supply.
    FakeRestartQuiet quiet;
    /// Fake persistent note.
    FakeRejectNote note;
    /// Real decision over them.
    boot::RejectRestart restart;
};

/// The running image of one board and the restart its failed rejection asks.
// uses-cert: stamp GOLD 7654-0DB6-D119-7DC4
struct FakeTrialImage {
    /// State of the running image, as the board reports it.
    FakeBootStateQuery image;
    /// Restart after a failed rejection.
    FakeRejectRestart rejection{image};
};

/// The analog view, the window and the consent of one board.
// uses-cert: stamp GOLD 7F27-31DD-C0D6-4A2E
struct FakeConfirmation : FakeTrialImage {
    /// Conditions as the confirm cycle takes them.
    // uses-cert: stamp GOLD CD03-2502-2387-0FF8
    [[nodiscard]] boot::ConfirmConditions conditions() noexcept
    {
        return boot::ConfirmConditions{analog, window, consent, progress,
                                       stability, site.hook,
                                       rejection.restart};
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
