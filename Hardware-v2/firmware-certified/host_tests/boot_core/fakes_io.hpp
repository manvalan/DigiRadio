// uses-cert: stamp-file GOLD 2AD8-7D62-EA73-5FF8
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

#include "boot/no_access_path_policy.hpp"
#include "boot/analog_view.hpp"
#include "boot/byte_size.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/network_stack.hpp"
#include "boot/network_up_start.hpp"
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
#include "fake_confirmation.hpp"
#include "fakes.hpp"

namespace fakes {

/// Firmware image sink that stores nothing and can fail at a chosen step.
// uses-cert: stamp GOLD E508-1074-A58F-6CC4
class FakeOtaSink : public boot::IOtaSink {
public:
    /// Steps of a transfer at which the sink can be made to fail.
    enum class FailAt { Never, Begin, Claim, Write, Finish };

    /// Binds the sink to the shared call log.
    // uses-cert: stamp GOLD 5508-3321-BB9E-73D0
    explicit FakeOtaSink(CallLog& log) noexcept : log_(log) {}

    /// Has the recovery installer at work from now on.
    // uses-cert: stamp GOLD D6B1-8EE8-81C7-0FE6
    void installRecovery() noexcept { installing_ = true; }

    /// Refused while the recovery installer is at work.
    // uses-cert: stamp GOLD E4CB-0894-2C4E-CE1C
    std::expected<void, boot::SinkError> ready() const override
    {
        if (installing_) {
            return std::unexpected(boot::SinkError::RecoveryInstalling);
        }
        return {};
    }

    /// Makes the sink fail at the given step.
    // uses-cert: stamp GOLD F466-86AF-CF48-A45E
    void failAt(FailAt step) noexcept { failAt_ = step; }

    /// Slot the sink was asked to begin, when it was.
    // uses-cert: stamp GOLD 0196-8F11-61FA-65DF
    [[nodiscard]] std::optional<std::uint8_t> beganSlot() const noexcept
    {
        return begunSlot_;
    }

    /// Bytes stored so far.
    // uses-cert: stamp GOLD 7CA3-A610-6D5F-7DBB
    [[nodiscard]] std::size_t storedBytes() const noexcept
    {
        return stored_;
    }

    /// True once finish() has succeeded.
    // uses-cert: stamp GOLD 80DD-3ABD-BDC5-2FEC
    [[nodiscard]] bool finished() const noexcept { return finished_; }

    /// True once abort() has been called.
    // uses-cert: stamp GOLD 6F59-01E7-941F-2DB3
    [[nodiscard]] bool aborted() const noexcept { return aborted_; }

    /// Prepares the slot; fails when the sink is set to fail at begin.
    // uses-cert: stamp GOLD F31C-0B61-F317-ECBB
    std::expected<void, boot::SinkError> begin(
        boot::SlotNumber slot, core::Size<core::bytes> size) override
    {
        static_cast<void>(size);
        log_.record("sink.begin");
        if (failAt_ == FailAt::Begin) {
            return std::unexpected(boot::SinkError::StorageFailed);
        }
        if (failAt_ == FailAt::Claim) {
            return std::unexpected(boot::SinkError::RecoveryInstalling);
        }
        begunSlot_ = slot.value();
        return {};
    }

    /// Stores one block; fails when the sink is set to fail at write.
    // uses-cert: stamp GOLD CF17-2A24-FDD1-90A5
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
    // uses-cert: stamp GOLD F77F-53D8-1957-A70A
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
    // uses-cert: stamp GOLD 051A-102B-96B0-FB14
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
    bool installing_ = false;
};

/// Request body with a declared length, served in fixed-size blocks.
// uses-cert: stamp GOLD EE71-6E4D-C29B-AB17
class FakeBodyReader : public boot::IBodyReader {
public:
    /// Declares a body of the given length, carrying the given bytes.
    // uses-cert: stamp GOLD 8553-0115-719B-35FC
    FakeBodyReader(std::size_t declared, std::size_t available,
                   std::size_t blockBytes)
        : declared_(declared),
          body_(available, 0),
          blockBytes_(blockBytes) {}

    /// Makes every read fail once this many bytes have been served.
    // uses-cert: stamp GOLD 28EC-A115-B125-874F
    void failAfter(std::size_t bytes) noexcept { failAfter_ = bytes; }

    /// Declared length of the body in bytes.
    // uses-cert: stamp GOLD 5CAF-60C7-6342-F797
    [[nodiscard]] core::Size<core::bytes> contentLength() const override
    {
        return boot::byteSize(declared_);
    }

    /// Reads the next block of the body.
    // uses-cert: stamp GOLD E53A-23F9-40FC-43CB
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
    // uses-cert: stamp GOLD F11E-6F04-45F1-8E32
    [[nodiscard]] std::span<const std::uint8_t> chunk() const override
    {
        return block_;
    }

    /// True once every byte the body carries has been read.
    // uses-cert: stamp GOLD 86FC-A62D-0427-E6BB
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
// uses-cert: stamp GOLD 3D16-46E2-2A8A-4AFA
class FakeBootControl : public boot::IBootControl {
public:
    /// Binds the control to the shared call log.
    // uses-cert: stamp GOLD 15E8-F268-EEA5-0900
    explicit FakeBootControl(CallLog& log) noexcept : log_(log) {}

    /// Makes selectSlot() fail.
    // uses-cert: stamp GOLD F5F0-D570-6808-437B
    void failSelect() noexcept { selectFails_ = true; }

    /// Makes confirmRunning() fail.
    // uses-cert: stamp GOLD 0F99-FC38-A5CB-9841
    void failConfirm() noexcept { confirmFails_ = true; }

    /// Makes rejectRunning() fail.
    // uses-cert: stamp GOLD 2660-AA91-8F08-99AE
    void failReject() noexcept { rejectFails_ = true; }

    /// Makes the slot with the given index the one booted next.
    // uses-cert: stamp GOLD 41C2-3F7B-4FFD-E7AE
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
    // uses-cert: stamp GOLD EC4D-E5F9-0A52-041F
    std::expected<void, boot::BootError> confirmRunning() override
    {
        log_.record("control.confirm");
        if (confirmFails_) {
            return std::unexpected(boot::BootError::ConfirmFailed);
        }
        return {};
    }

    /// Rejects the running image.
    // uses-cert: stamp GOLD CBD7-B539-5B87-7CAD
    std::expected<void, boot::BootError> rejectRunning() override
    {
        log_.record("control.reject");
        if (rejectFails_) {
            return std::unexpected(boot::BootError::RejectFailed);
        }
        return {};
    }

    /// Reboots the board.
    // uses-cert: stamp GOLD F96D-B1B0-D81B-43E8
    void restart() override
    {
        log_.record("control.restart");
        restartState_ = boot::RestartState::Scheduled;
    }

    /// Sets what has been done about a restart.
    // uses-cert: stamp GOLD FC08-B41C-E796-EBDA
    void setRestartState(boot::RestartState state) noexcept
    {
        restartState_ = state;
    }

    /// Scheduled once restart() has been asked, or what the test set.
    // uses-cert: stamp GOLD 75E8-CDC0-3A7D-CBCC
    [[nodiscard]] boot::RestartState restartState() const noexcept override
    {
        return restartState_;
    }

private:
    CallLog& log_;
    bool selectFails_ = false;
    bool confirmFails_ = false;
    bool rejectFails_ = false;
    boot::RestartState restartState_ = boot::RestartState::Idle;
};

/// Health source that returns a fixed report, set by the test.
// uses-cert: stamp GOLD 5873-11DE-5335-5AF2
class FakeHealthSource : public boot::IHealthSource {
public:
    /// Sets the report the source returns from now on.
    // uses-cert: stamp GOLD B541-B055-54E2-958D
    void setReport(const boot::HealthReport& report) noexcept
    {
        report_ = report;
    }

    /// Current health report.
    // uses-cert: stamp GOLD 3037-E2E3-A9A9-29AD
    [[nodiscard]] boot::HealthReport report() const override
    {
        return report_;
    }

private:
    boot::HealthReport report_{};
};

/// Self-test source that returns a fixed report, set by the test.
// uses-cert: stamp GOLD 6E12-A43C-070F-6209
class FakeSelfTestSource : public boot::ISelfTestSource {
public:
    /// Sets the report the source returns from now on.
    // uses-cert: stamp GOLD 2379-48DB-0EFF-F7C1
    void setReport(const boot::SelfTestReport& report) noexcept
    {
        report_ = report;
    }

    /// Current self-test report.
    // uses-cert: stamp GOLD BF68-3DC1-C5BF-8CC2
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return report_;
    }

    /// Counts one recheck asked by the confirm cycle or the confirm task.
    // uses-cert: stamp GOLD 1D30-2844-1153-731A
    void recheck() noexcept { ++rechecks_; }

    /// Number of rechecks asked so far.
    // uses-cert: stamp GOLD D51C-AD47-4D30-6E0A
    [[nodiscard]] std::size_t rechecks() const noexcept { return rechecks_; }

private:
    boot::SelfTestReport report_{};
    std::size_t rechecks_ = 0;
};

/// Wi-Fi station that records each connect request.
// uses-cert: stamp GOLD 9349-4865-A1FA-CA2E
class FakeWifi : public boot::IWifi {
public:
    /// Binds the station to the shared call log.
    // uses-cert: stamp GOLD D703-CEAA-A176-8A2B
    explicit FakeWifi(CallLog& log) noexcept : log_(log) {}

    /// Records the request to join the network.
    // uses-cert: stamp GOLD AF47-2BA2-DF5E-131C
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        static_cast<void>(credentials);
        log_.record("wifi.connect");
        return {};
    }

    /// Gives the station an address.
    // uses-cert: stamp GOLD FD1B-5B38-D82D-3439
    void joinNetwork() noexcept { link_ = boot::NetworkReach::Online; }

    /// Takes the address away.
    // uses-cert: stamp GOLD DCEB-76CC-9ABC-901E
    void loseNetwork() noexcept { link_ = boot::NetworkReach::Offline; }

    /// Connected only after joinNetwork().
    // uses-cert: stamp GOLD 4E9B-24DF-9D62-6042
    [[nodiscard]] bool isConnected() const override
    {
        return link_ == boot::NetworkReach::Online;
    }

    /// No address: the fake does not model the link.
    // uses-cert: stamp GOLD DAF0-8BE9-6EBD-2649
    [[nodiscard]] std::string ipAddress() const override { return {}; }

private:
    CallLog& log_;
    boot::NetworkReach link_ = boot::NetworkReach::Offline;
};

/// Stored ways into the board: what the test says, and how often it was
/// asked.
// uses-cert: stamp GOLD D7DD-6B3A-A269-7B1A
class FakeWaysIn : public boot::IStoredWaysIn {
public:
    /// What look() answers.
    boot::WaysIn held = boot::WaysIn::Some;

    /// Records the question.
    // uses-cert: stamp GOLD AEF5-476E-D574-0631
    explicit FakeWaysIn(CallLog& log) noexcept : log_(log) {}

    /// The held answer.
    // uses-cert: stamp GOLD B850-0902-5C1F-0331
    [[nodiscard]] boot::WaysIn look() const override
    {
        log_.record("waysIn.look");
        return held;
    }

private:
    CallLog& log_;
};

/// Network stack that records each start.
// uses-cert: stamp GOLD 88C6-5F4F-1B72-8F3D
class FakeNetworkStack : public boot::INetworkStack {
public:
    /// Binds the stack to the shared call log.
    // uses-cert: stamp GOLD 93CA-85E1-640A-B0ED
    explicit FakeNetworkStack(CallLog& log) noexcept : log_(log) {}

    /// Makes every later start fail.
    // uses-cert: stamp GOLD C4A1-9B4A-729B-ECAE
    void failStart() noexcept { failing_ = true; }

    /// Makes every later start fail, with no event loop.
    // uses-cert: stamp GOLD 5939-046A-B66B-562A
    void failLoop() noexcept
    {
        failing_ = true;
        loopless_ = true;
    }

    /// Makes every later start succeed again.
    // uses-cert: stamp GOLD E348-83EF-B92C-CC0D
    void healStart() noexcept { failing_ = false; }

    /// The loop exists unless the test lost it.
    // uses-cert: stamp GOLD E014-2374-7A95-9EF8
    bool eventLoopReady() const noexcept override { return !loopless_; }

    /// Records the start.
    // uses-cert: stamp GOLD C5DA-A931-6004-D98A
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
    bool loopless_ = false;
};

/// Port of what starts with the network, that records each call.
// uses-cert: stamp GOLD 7F7F-E1E9-4FFD-5BD6
class FakeNetworkUpStart : public boot::INetworkUpStart {
public:
    /// Binds the starter to the shared call log.
    // uses-cert: stamp GOLD 5FEE-07BD-0DD2-70D7
    explicit FakeNetworkUpStart(CallLog& log) noexcept : log_(log) {}

    /// Records the call, and whether the access point stays dormant.
    // uses-cert: stamp GOLD D563-B644-5830-3DC7
    void start(boot::SetupAccess access) override
    {
        log_.record(access == boot::SetupAccess::Dormant
                        ? "wifiTask.start.dormant"
                        : "wifiTask.start");
    }

private:
    CallLog& log_;
};

/// Source of the safe Wi-Fi credentials that records each read.
// uses-cert: stamp GOLD 4197-C61F-606E-7032
class FakeCredentialSource : public boot::IWifiCredentialSource {
public:
    /// Binds the source to the shared call log.
    // uses-cert: stamp GOLD FEAC-258C-7650-4A37
    explicit FakeCredentialSource(CallLog& log) noexcept : log_(log) {}

    /// Makes the source report that no credentials are stored.
    // uses-cert: stamp GOLD F5E9-03F7-19C0-AC41
    void setMissing() noexcept { failure_ = boot::CredError::SsidEmpty; }

    /// Makes every read fail with the given error.
    // uses-cert: stamp GOLD 4150-CE90-20EA-2B49
    void failWith(boot::CredError error) noexcept { failure_ = error; }

    /// Reads the stored credentials, which are logged.
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError>
    // uses-cert: stamp GOLD 581F-4B5E-6937-581C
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
// uses-cert: stamp GOLD 6A32-075B-E2C7-C4E3
class FakeHttpListener : public boot::IHttpListener {
public:
    /// Binds the listener to the shared call log.
    // uses-cert: stamp GOLD 5E72-2E44-F502-7CF7
    explicit FakeHttpListener(CallLog& log) noexcept : log_(log) {}

    /// Makes every later start fail with ListenFailed.
    // uses-cert: stamp GOLD 05C2-AFF5-238B-9040
    void failStart() noexcept { failing_ = true; }

    /// Makes every later start succeed again.
    // uses-cert: stamp GOLD 8489-B265-53F9-3376
    void healStart() noexcept { failing_ = false; }

    /// Starts listening; the start is logged.
    // uses-cert: stamp GOLD 8E29-F6B4-9BF5-A92A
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
