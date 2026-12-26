// uses-cert: stamp-file GOLD ABE2-D288-89C2-9833
/// @file
/// Fakes of what the confirmation waits for and of the guard, shared by the
/// host tests of the confirm cycle and of the start order.
#pragma once

#include <array>
#include <expected>
#include <vector>

#include "fake_safe_switch_note.hpp"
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
// uses-cert: stamp GOLD 6779-30B4-BE8B-7F45
class FakeAnalogView : public boot::IAnalogView {
public:
    /// Switches the domain on, counting the power-on.
    // uses-cert: stamp GOLD 4F57-9366-730D-F34B
    void powerOn() noexcept
    {
        epoch_ = on_ ? epoch_ : epoch_.next();
        on_ = true;
    }

    /// Switches the domain off.
    // uses-cert: stamp GOLD F9A1-AA03-04C8-ED61
    void powerOff() noexcept { on_ = false; }

    /// The state last set.
    // uses-cert: stamp GOLD D168-89CB-BB6F-FEB8
    [[nodiscard]] bool analogOn() const override { return on_; }

    /// Epoch of the latest power-on.
    // uses-cert: stamp GOLD 4F43-6E27-22A9-51C4
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch_;
    }

private:
    bool on_ = false;
    core::PowerEpoch epoch_{core::PowerEpoch::first()};
};

/// Consent kept in memory, which can refuse to store it.
// uses-cert: stamp GOLD D4FE-9FEB-6698-305E
class FakeConfirmConsent : public boot::IConfirmConsent {
public:
    /// Makes every later change fail.
    // uses-cert: stamp GOLD 6847-C1AB-60EE-8876
    void failGrant() noexcept { failing_ = true; }

    /// Consent as last given.
    // uses-cert: stamp GOLD 78C5-554F-E33A-25AB
    [[nodiscard]] boot::ConfirmConsent consent() const override
    {
        return consent_;
    }

    /// Who gave the consent in force.
    // uses-cert: stamp GOLD 67E0-6090-BC63-B704
    [[nodiscard]] boot::ConsentSource source() const override
    {
        return source_;
    }

    /// Scope of the consent in force.
    // uses-cert: stamp GOLD A950-BF39-4D57-4FEF
    [[nodiscard]] boot::ConsentScope scope() const override
    {
        return scope_;
    }

    /// Changes asked so far, stored or not.
    // uses-cert: stamp GOLD CD15-C45C-EC40-579F
    [[nodiscard]] std::size_t writes() const noexcept { return writes_; }

    /// Takes the consent back, reporting the failure when set to fail.
    // uses-cert: stamp GOLD B638-5A89-480D-AB95
    std::expected<void, boot::ConsentError> withdraw() override
    {
        refused_ = true;
        return clear();
    }

    /// Gives the consent, unless set to fail.
    // uses-cert: stamp GOLD 352E-2967-FB3D-E939
    std::expected<void, boot::ConsentError> grant() override
    {
        refused_ = false;
        return keep(boot::ConsentSource::Owner, boot::ConsentScope::Trial);
    }

    /// Follows the site: gives the consent with its scope, or takes it back
    /// when there is none, unless set to fail. A yes of the owner stays, as
    /// in the real consent.
    // uses-cert: stamp GOLD F9AA-95EA-2C0F-B6C5
    std::expected<void, boot::ConsentError> followSite(
        std::optional<boot::ConsentScope> scope) override
    {
        if (source_ == boot::ConsentSource::Owner) {
            return {};
        }
        if (scope) {
            return keep(boot::ConsentSource::Site, *scope);
        }
        return clear();
    }

    /// Whether the owner took the consent back and has not given it since.
    // uses-cert: stamp GOLD 03C2-7E85-379E-0A49
    [[nodiscard]] bool refusedByOwner() const override { return refused_; }

private:
    /// Takes the consent back, reporting the failure when set to fail.
    // uses-cert: stamp GOLD 49B2-158F-F0A7-BBD3
    std::expected<void, boot::ConsentError> clear()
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

    // uses-cert: stamp GOLD 900C-7F6E-9CB1-03F0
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
    bool refused_ = false;
    std::size_t writes_ = 0;
};

/// Digest of the image the fake board runs.
// uses-cert: stamp GOLD 70DF-3444-17B7-9086
[[nodiscard]] inline core::Sha256Digest runningImage()
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    raw.fill(boot_test::kRunningImageByte);
    return core::Sha256Digest{raw};
}

/// Running image whose appended digest is runningImage(), unless unreadable.
// uses-cert: stamp GOLD BD65-5C95-DE7B-C352
class FakeRunningImage final : public boot::IRunningImage {
public:
    /// Makes every later read fail.
    // uses-cert: stamp GOLD 9133-CDA6-B973-78CD
    void failRead() noexcept { failing_ = true; }

    /// Makes every later read succeed again.
    // uses-cert: stamp GOLD D62D-0F81-BC80-2F72
    void healRead() noexcept { failing_ = false; }

    /// Reads made so far.
    // uses-cert: stamp GOLD E817-7F0A-D5EF-654F
    [[nodiscard]] std::size_t reads() const noexcept
    {
        return answered_.size();
    }

    /// The digest, or the failure.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD B717-1F6D-73BB-4703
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
// uses-cert: stamp GOLD 9D33-3A1E-2344-DBBB
class FakeImageApproval final : public boot::IImageApproval {
public:
    /// Makes every later read answer Approved.
    // uses-cert: stamp GOLD B59A-2CF2-0CC0-8747
    void approve() noexcept { verdict_ = boot::ApprovalVerdict::Approved; }

    /// Makes every later read answer Released: Michele tried it himself.
    // uses-cert: stamp GOLD 379F-6D78-54E6-068A
    void release() noexcept { verdict_ = boot::ApprovalVerdict::Released; }

    /// Makes every later read answer Withheld: the image was withdrawn.
    // uses-cert: stamp GOLD C5E7-4EA6-2F58-1988
    void withhold() noexcept { verdict_ = boot::ApprovalVerdict::Withheld; }

    /// Reads made so far.
    // uses-cert: stamp GOLD 723F-FE71-EB12-A4AF
    [[nodiscard]] std::size_t reads() const noexcept
    {
        return asked_.size();
    }

    /// Whether the last read asked about the running image.
    // uses-cert: stamp GOLD 4E87-8877-FED9-7EDD
    [[nodiscard]] bool askedTheRunningImage() const noexcept
    {
        return !asked_.empty() && asked_.back() == runningImage();
    }

    /// The verdict last set, noting the read.
    // uses-cert: stamp GOLD 9B81-45DC-0B8D-C9FD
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
// uses-cert: stamp GOLD EAA2-51A6-D36E-2D12
struct FakeSite {
    /// Hook over the consent and the progress of the board.
    // uses-cert: stamp GOLD 6AB2-57AC-8190-4370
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
// uses-cert: stamp GOLD F5E4-D3E4-4B62-7FF0
class FakeRestartQuiet final : public boot::IRestartQuiet {
public:
    /// Writes every later call to the log, which must outlive this.
    // uses-cert: stamp GOLD DDF5-16D7-82DF-E4D6
    void logTo(CallLog& log) noexcept { log_ = &log; }

    /// Records the mute.
    // uses-cert: stamp GOLD BD8D-90EC-A153-FF3B
    void mute() override { note("quiet.mute"); }

    /// Records the analog off.
    // uses-cert: stamp GOLD 6174-E470-FE6E-D0D5
    void analogOff() override { note("quiet.analogOff"); }

private:
    // uses-cert: stamp GOLD 108B-D842-F194-B25F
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
// uses-cert: stamp GOLD 2D12-D0AA-8EC5-787E
class FakeRejectNote final : public boot::IRejectRestartNote {
public:
    /// Writes every later record to the log, which must outlive this.
    // uses-cert: stamp GOLD 8359-600B-41DD-A2E3
    void logTo(CallLog& log) noexcept { log_ = &log; }

    /// Makes every later read fail.
    // uses-cert: stamp GOLD 69F1-AC28-81ED-2E5E
    void failRead() noexcept { readFails_ = true; }

    /// Makes every later record fail.
    // uses-cert: stamp GOLD 8837-B44C-B7B7-0BF5
    void failWrite() noexcept { writeFails_ = true; }

    /// What was recorded.
    [[nodiscard]] std::expected<boot::RejectRestartMade, boot::HistoryError>
    // uses-cert: stamp GOLD E7EB-CE7C-9917-7030
    read() const noexcept override
    {
        if (readFails_) {
            return std::unexpected(boot::HistoryError::ReadFailed);
        }
        return made_;
    }

    /// Records the restart, unless set to fail.
    // uses-cert: stamp GOLD 119B-3416-F0A5-DAD1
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
// uses-cert: stamp GOLD FD8C-CDA4-55D0-21D4
struct FakeRejectRestart {
    /// Decides over the state of the given image.
    // uses-cert: stamp GOLD 8C84-4CCC-7F7B-847A
    explicit FakeRejectRestart(const boot::IBootStateQuery& image)
        : restart(boot::RejectRestartParts{image, quiet, note})
    {
    }

    /// Writes mute, analog off and note to the log, which must outlive this.
    // uses-cert: stamp GOLD 49BA-0919-85A5-4DF4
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
// uses-cert: stamp GOLD 91AC-6CC2-42F4-DE68
struct FakeTrialImage {
    /// State of the running image, as the board reports it.
    FakeBootStateQuery image;
    /// Restart after a failed rejection.
    FakeRejectRestart rejection{image};
};

/// The analog view, the window and the consent of one board.
// uses-cert: stamp GOLD 49E7-4771-3E06-DC2F
struct FakeConfirmation : FakeTrialImage {
    /// Conditions as the confirm cycle takes them.
    // uses-cert: stamp GOLD 0DB9-C533-4BFD-1546
    [[nodiscard]] boot::ConfirmConditions conditions() noexcept
    {
        return boot::ConfirmConditions{analog, window, consent, progress,
                                       stability, site.hook,
                                       rejection.restart};
    }

    /// Powers the domain on at the instant and gives the consent.
    // uses-cert: stamp GOLD 9105-1E65-AA87-5E95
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
    /// Note of the switches, where a rejection is told.
    OwnSwitchNote switchNote;
};

/// Reset history in memory and the real guard over it.
// uses-cert: stamp GOLD AEB6-C445-7EC6-13F2
struct FakeGuarding {
    /// Guard over a history that writes to the log.
    // uses-cert: stamp GOLD 6C4F-127D-8912-C71E
    explicit FakeGuarding(CallLog& log) : history(log) {}

    /// Fake reset history.
    FakeResetHistory history;
    /// Real guard over it.
    boot::BootLoopGuard guard{history, boot::kMaxAbnormalResets};
};

}  // namespace fakes
