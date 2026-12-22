// uses-cert: stamp-file GOLD AFAF-C7F8-0BEA-8BAA
/// @file
/// In-memory fakes of the sinks, readers, controls and sources of the boot
/// path, shared by the host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "boot/analog_view.hpp"
#include "boot/byte_size.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/network_stack.hpp"
#include "boot/body_reader.hpp"
#include "boot/boot_control.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/boot_error.hpp"
#include "boot/health_report.hpp"
#include "boot/health_source.hpp"
#include "boot/http_listener.hpp"
#include "boot/ota_sink.hpp"
#include "boot/self_test_report.hpp"
#include "boot/self_test_source.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_credentials.hpp"
#include "fake_boot_state_query.hpp"
#include "fakes.hpp"

namespace fakes {

/// Firmware image sink that stores nothing and can fail at a chosen step.
// uses-cert: stamp GOLD F765-9AC3-0E64-0147
class FakeOtaSink : public boot::IOtaSink {
public:
    /// Steps of a transfer at which the sink can be made to fail.
    enum class FailAt { Never, Begin, Write, Finish };

    /// Binds the sink to the shared call log.
    // uses-cert: stamp GOLD 8939-3001-6199-57BA
    explicit FakeOtaSink(CallLog& log) noexcept : log_(log) {}

    /// Makes the sink fail at the given step.
    // uses-cert: stamp GOLD 5AC1-2238-64F3-0FC5
    void failAt(FailAt step) noexcept { failAt_ = step; }

    /// Slot the sink was asked to begin, when it was.
    // uses-cert: stamp GOLD E8BC-ADC6-AD85-2D00
    [[nodiscard]] std::optional<std::uint8_t> beganSlot() const noexcept
    {
        return begunSlot_;
    }

    /// Bytes stored so far.
    // uses-cert: stamp GOLD A134-06D6-367D-8C6C
    [[nodiscard]] std::size_t storedBytes() const noexcept
    {
        return stored_;
    }

    /// True once finish() has succeeded.
    // uses-cert: stamp GOLD 17FB-8219-8F63-EEDF
    [[nodiscard]] bool finished() const noexcept { return finished_; }

    /// True once abort() has been called.
    // uses-cert: stamp GOLD 21C3-8AAF-8F84-E8EE
    [[nodiscard]] bool aborted() const noexcept { return aborted_; }

    /// Prepares the slot; fails when the sink is set to fail at begin.
    // uses-cert: stamp GOLD B447-3EE1-4F91-6256
    std::expected<void, boot::SinkError> begin(
        boot::SlotNumber slot, core::Size<core::bytes> size) override
    {
        static_cast<void>(size);
        log_.record("sink.begin");
        if (failAt_ == FailAt::Begin) {
            return std::unexpected(boot::SinkError::StorageFailed);
        }
        begunSlot_ = slot.value();
        return {};
    }

    /// Stores one block; fails when the sink is set to fail at write.
    // uses-cert: stamp GOLD EA3C-247F-D16E-341C
    std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t> block) override
    {
        log_.record("sink.write");
        if (failAt_ == FailAt::Write) {
            return std::unexpected(boot::SinkError::StorageFailed);
        }
        stored_ += block.size();
        return {};
    }

    /// Completes the image; fails when the sink is set to fail at finish.
    // uses-cert: stamp GOLD D2BD-E437-F657-3652
    std::expected<void, boot::SinkError> finish() override
    {
        log_.record("sink.finish");
        if (failAt_ == FailAt::Finish) {
            return std::unexpected(boot::SinkError::StorageFailed);
        }
        finished_ = true;
        return {};
    }

    /// Gives up the image.
    // uses-cert: stamp GOLD E450-6501-2A7A-C4C0
    void abort() noexcept override
    {
        log_.record("sink.abort");
        aborted_ = true;
    }

private:
    CallLog& log_;
    FailAt failAt_ = FailAt::Never;
    std::optional<std::uint8_t> begunSlot_;
    std::size_t stored_ = 0;
    bool finished_ = false;
    bool aborted_ = false;
};

/// Request body with a declared length, served in fixed-size blocks.
// uses-cert: stamp GOLD BE94-CF62-4F61-F555
class FakeBodyReader : public boot::IBodyReader {
public:
    /// Declares a body of the given length, carrying the given bytes.
    // uses-cert: stamp GOLD 445C-4A24-1E8F-D18E
    FakeBodyReader(std::size_t declared, std::size_t available,
                   std::size_t blockBytes)
        : declared_(declared),
          body_(available, 0),
          blockBytes_(blockBytes) {}

    /// Makes every read fail once this many bytes have been served.
    // uses-cert: stamp GOLD A7FC-3203-0D2B-7850
    void failAfter(std::size_t bytes) noexcept { failAfter_ = bytes; }

    /// Declared length of the body in bytes.
    // uses-cert: stamp GOLD 4656-2D64-BDAB-2EF3
    [[nodiscard]] core::Size<core::bytes> contentLength() const override
    {
        return boot::byteSize(declared_);
    }

    /// Reads the next block of the body.
    // uses-cert: stamp GOLD 0C33-AA47-8AC7-78F0
    [[nodiscard]] std::expected<void, boot::BootError> readChunk() override
    {
        if (failAfter_ && offset_ >= *failAfter_) {
            return std::unexpected(boot::BootError::BodyReadFailed);
        }
        const std::size_t left = body_.size() - offset_;
        const std::size_t size = left < blockBytes_ ? left : blockBytes_;
        block_.assign(body_.begin() + static_cast<std::ptrdiff_t>(offset_),
                      body_.begin() +
                          static_cast<std::ptrdiff_t>(offset_ + size));
        offset_ += size;
        return {};
    }

    /// Block read by the last readChunk().
    // uses-cert: stamp GOLD 76FD-ED53-7244-71D8
    [[nodiscard]] std::span<const std::uint8_t> chunk() const override
    {
        return block_;
    }

    /// True once every byte the body carries has been read.
    // uses-cert: stamp GOLD 65DE-9EA8-399A-2B05
    [[nodiscard]] bool atEnd() const override
    {
        return offset_ >= body_.size();
    }

private:
    std::size_t declared_;
    std::vector<std::uint8_t> body_;
    std::size_t blockBytes_;
    std::size_t offset_ = 0;
    std::vector<std::uint8_t> block_;
    std::optional<std::size_t> failAfter_;
};

/// Boot control that records each command and can refuse some of them.
// uses-cert: stamp GOLD 4EE5-FBAA-249A-FE9A
class FakeBootControl : public boot::IBootControl {
public:
    /// Binds the control to the shared call log.
    // uses-cert: stamp GOLD BCC8-27DC-EF13-9A80
    explicit FakeBootControl(CallLog& log) noexcept : log_(log) {}

    /// Makes selectSlot() fail.
    // uses-cert: stamp GOLD 17E8-C670-E13D-F62F
    void failSelect() noexcept { selectFails_ = true; }

    /// Makes confirmRunning() fail.
    // uses-cert: stamp GOLD 115E-CBD1-F356-29A2
    void failConfirm() noexcept { confirmFails_ = true; }

    /// Makes rejectRunning() fail.
    // uses-cert: stamp GOLD 6436-59F8-0F0F-CA78
    void failReject() noexcept { rejectFails_ = true; }

    /// Makes the slot with the given index the one booted next.
    // uses-cert: stamp GOLD 3BA0-25F5-1804-EB40
    std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber number) override
    {
        log_.record("control.selectSlot." + std::to_string(number.value()));
        if (selectFails_) {
            return std::unexpected(boot::BootError::ActivationFailed);
        }
        return {};
    }

    /// Confirms the running image.
    // uses-cert: stamp GOLD 3EC0-39E1-5DB6-91F1
    std::expected<void, boot::BootError> confirmRunning() override
    {
        log_.record("control.confirm");
        if (confirmFails_) {
            return std::unexpected(boot::BootError::ConfirmFailed);
        }
        return {};
    }

    /// Rejects the running image.
    // uses-cert: stamp GOLD 2309-31D3-443A-5F8F
    std::expected<void, boot::BootError> rejectRunning() override
    {
        log_.record("control.reject");
        if (rejectFails_) {
            return std::unexpected(boot::BootError::RejectFailed);
        }
        return {};
    }

    /// Reboots the board.
    // uses-cert: stamp GOLD AFFF-8C25-5C55-82EF
    void restart() override { log_.record("control.restart"); }

private:
    CallLog& log_;
    bool selectFails_ = false;
    bool confirmFails_ = false;
    bool rejectFails_ = false;
};

/// Health source that returns a fixed report, set by the test.
// uses-cert: stamp GOLD 95E9-E7A6-4479-A571
class FakeHealthSource : public boot::IHealthSource {
public:
    /// Sets the report the source returns from now on.
    // uses-cert: stamp GOLD 82F1-5F9E-16E8-8200
    void setReport(const boot::HealthReport& report) noexcept
    {
        report_ = report;
    }

    /// Current health report.
    // uses-cert: stamp GOLD 8881-ED72-A3DC-A65D
    [[nodiscard]] boot::HealthReport report() const override
    {
        return report_;
    }

private:
    boot::HealthReport report_{};
};

/// Analog view that the test switches on and off.
// uses-cert: stamp GOLD DE0B-9ECF-1E39-6557
class FakeAnalogView : public boot::IAnalogView {
public:
    /// Switches the domain on, counting the power-on.
    // uses-cert: stamp GOLD 331B-16F7-3B84-09C3
    void powerOn() noexcept
    {
        cycles_ += on_ ? 0 : 1;
        on_ = true;
    }

    /// Switches the domain off.
    // uses-cert: stamp GOLD 26D2-D8D6-5CC3-260B
    void powerOff() noexcept { on_ = false; }

    /// The state last set.
    // uses-cert: stamp GOLD 163A-E7DB-1E8B-1128
    [[nodiscard]] bool analogOn() const override { return on_; }

    /// Power-ons so far.
    // uses-cert: stamp GOLD 005D-3C6E-E262-37FE
    [[nodiscard]] std::uint32_t powerCycles() const override
    {
        return cycles_;
    }

private:
    bool on_ = false;
    std::uint32_t cycles_ = 0;
};

/// Consent kept in memory, which can refuse to store it.
// uses-cert: stamp GOLD 9A66-A0FF-2CB0-0F69
class FakeConfirmConsent : public boot::IConfirmConsent {
public:
    /// Makes every later change fail.
    // uses-cert: stamp GOLD 270A-C80C-86EB-051E
    void failGrant() noexcept { failing_ = true; }

    /// Consent as last given.
    // uses-cert: stamp GOLD 06B6-570D-2C2A-2EB3
    [[nodiscard]] boot::ConfirmConsent consent() const override
    {
        return consent_;
    }

    /// Changes asked so far, stored or not.
    // uses-cert: stamp GOLD FE5A-E0D6-C539-780E
    [[nodiscard]] std::size_t writes() const noexcept { return writes_; }

    /// Takes the consent back, reporting the failure when set to fail.
    // uses-cert: stamp GOLD B9FF-CAE3-7E71-8462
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
    // uses-cert: stamp GOLD B1D1-59D4-33B5-DB52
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
// uses-cert: stamp GOLD C4B3-F17C-D5E3-1835
struct FakeConfirmation {
    /// Conditions as the confirm cycle takes them.
    // uses-cert: stamp GOLD E971-456B-D470-061A
    [[nodiscard]] boot::ConfirmConditions conditions() noexcept
    {
        return boot::ConfirmConditions{analog, window, consent, progress};
    }

    /// Powers the domain on at the instant and gives the consent.
    // uses-cert: stamp GOLD 1BD1-2061-C342-23AC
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
};

/// Reset history in memory and the real guard over it.
// uses-cert: stamp GOLD A3AB-CD19-37AD-287E
struct FakeGuarding {
    /// Guard over a history that writes to the log.
    // uses-cert: stamp GOLD C4E5-84B1-3903-0515
    explicit FakeGuarding(CallLog& log) : history(log) {}

    /// Fake reset history.
    FakeResetHistory history;
    /// Real guard over it.
    boot::BootLoopGuard guard{history, boot::kMaxAbnormalResets};
};

/// Self-test source that returns a fixed report, set by the test.
// uses-cert: stamp GOLD E8BF-4251-EAA2-68BF
class FakeSelfTestSource : public boot::ISelfTestSource {
public:
    /// Sets the report the source returns from now on.
    // uses-cert: stamp GOLD FF97-77AC-3594-0962
    void setReport(const boot::SelfTestReport& report) noexcept
    {
        report_ = report;
    }

    /// Current self-test report.
    // uses-cert: stamp GOLD EB7A-6C4E-D5AF-E588
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return report_;
    }

    /// Counts one recheck asked by the confirm cycle or the confirm task.
    // uses-cert: stamp GOLD D4AB-6042-6831-186E
    void recheck() noexcept { ++rechecks_; }

    /// Number of rechecks asked so far.
    // uses-cert: stamp GOLD 088C-B5BA-87C6-411C
    [[nodiscard]] std::size_t rechecks() const noexcept { return rechecks_; }

private:
    boot::SelfTestReport report_{};
    std::size_t rechecks_ = 0;
};

/// Wi-Fi station that records each connect request.
// uses-cert: stamp GOLD 34D5-E98B-33A8-BB21
class FakeWifi : public boot::IWifi {
public:
    /// Binds the station to the shared call log.
    // uses-cert: stamp GOLD 169A-8EC3-C915-B2F3
    explicit FakeWifi(CallLog& log) noexcept : log_(log) {}

    /// Records the request to join the network.
    // uses-cert: stamp GOLD F694-5694-966D-A43B
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        static_cast<void>(credentials);
        log_.record("wifi.connect");
        return {};
    }

    /// Never connected: the fake does not model the link.
    // uses-cert: stamp GOLD 40C4-B2D7-9DCE-0A35
    [[nodiscard]] bool isConnected() const override { return false; }

    /// No address: the fake does not model the link.
    // uses-cert: stamp GOLD 316E-17A6-3BFC-1EC1
    [[nodiscard]] std::string ipAddress() const override { return {}; }

private:
    CallLog& log_;
};

/// Network stack that records each start.
// uses-cert: stamp GOLD 8630-3921-6397-445D
class FakeNetworkStack : public boot::INetworkStack {
public:
    /// Binds the stack to the shared call log.
    // uses-cert: stamp GOLD 61A1-E671-A352-70A5
    explicit FakeNetworkStack(CallLog& log) noexcept : log_(log) {}

    /// Makes every later start fail.
    // uses-cert: stamp GOLD C822-C5E0-AB9D-7250
    void failStart() noexcept { failing_ = true; }

    /// Records the start.
    // uses-cert: stamp GOLD B679-5332-B8BB-8D5A
    std::expected<void, boot::BootError> start() override
    {
        log_.record("stack.start");
        if (failing_) {
            return std::unexpected(boot::BootError::NetworkStackFailed);
        }
        return {};
    }

private:
    CallLog& log_;
    bool failing_ = false;
};

/// Source of the safe Wi-Fi credentials that records each read.
// uses-cert: stamp GOLD E2FB-EFE7-5C43-33BA
class FakeCredentialSource : public boot::IWifiCredentialSource {
public:
    /// Binds the source to the shared call log.
    // uses-cert: stamp GOLD 12C3-B34D-7C27-CC51
    explicit FakeCredentialSource(CallLog& log) noexcept : log_(log) {}

    /// Makes the source report that no credentials are stored.
    // uses-cert: stamp GOLD 80B6-0483-5465-6AB8
    void setMissing() noexcept { failure_ = boot::CredError::SsidEmpty; }

    /// Makes every read fail with the given error.
    // uses-cert: stamp GOLD 8904-69B3-DE9B-13C1
    void failWith(boot::CredError error) noexcept { failure_ = error; }

    /// Reads the stored credentials, which are logged.
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError>
    // uses-cert: stamp GOLD 3CCE-0D94-1E41-3698
    read() const override
    {
        log_.record("credentials.read");
        if (failure_) {
            return std::unexpected(*failure_);
        }
        return boot::WifiCredentials::create("test-ssid",
                                             "fake-pass-for-tests");
    }

private:
    CallLog& log_;
    std::optional<boot::CredError> failure_;
};

/// HTTP listener that records when it starts.
// uses-cert: stamp GOLD C737-C4F9-E3E6-D127
class FakeHttpListener : public boot::IHttpListener {
public:
    /// Binds the listener to the shared call log.
    // uses-cert: stamp GOLD E64A-555B-8921-A819
    explicit FakeHttpListener(CallLog& log) noexcept : log_(log) {}

    /// Makes every later start fail with ListenFailed.
    // uses-cert: stamp GOLD C178-6DBC-B241-6AAE
    void failStart() noexcept { failing_ = true; }

    /// Starts listening; the start is logged.
    // uses-cert: stamp GOLD 0DE0-6062-0B57-563A
    std::expected<void, boot::BootError> start() override
    {
        log_.record("http.start");
        if (failing_) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
        return {};
    }

private:
    CallLog& log_;
    bool failing_ = false;
};

}  // namespace fakes
