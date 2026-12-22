// uses-cert: stamp-file GOLD 526E-FD47-DC88-0472
/// @file
/// Fake endpoint and fake boot control of the boot-shell tests. The endpoint
/// answers a fixed status and body; the boot control counts every command it
/// receives, so a test can prove which commands were reached.
#pragma once

#include <cstdint>
#include <expected>
#include <memory>
#include <string>

#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"

namespace boot_shell_test {

/// Requests received by a fake endpoint: how many and the last body.
// uses-cert: stamp GOLD 6A7E-9E7F-E317-2072
struct RequestLog {
    /// Body of the last request.
    std::string lastBody;

    /// Number of requests.
    int count = 0;

    /// Keeps the body of one more request.
    // uses-cert: stamp GOLD 2B82-4A3F-3953-A312
    void record(const std::string& body)
    {
        lastBody = body;
        ++count;
    }
};

/// Endpoint that answers with a fixed status and body.
// uses-cert: stamp GOLD A05D-A9E0-22A2-B1AC
class FakeEndpoint final : public boot::IEndpoint {
public:
    /// Status the endpoint answers with.
    boot::HttpStatus status = boot::HttpStatus::Ok;

    /// Body the endpoint answers with.
    std::string body = "{}";

    /// What the endpoint received; kept outside the endpoint, as the tests
    /// read it and the endpoint only answers.
    std::shared_ptr<RequestLog> log = std::make_shared<RequestLog>();

    /// Answers with the fixed status and body, whatever the request.
    // uses-cert: stamp GOLD CCA6-C8F4-11B1-459F
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override
    {
        log->record(request.body);
        return boot::HttpResponse{status, body};
    }
};

/// Boot control that counts every command it receives.
// uses-cert: stamp GOLD 0367-AF3A-1D63-81A4
class FakeBootControl final : public boot::IBootControl {
public:
    /// Number of selectSlot calls.
    int selects = 0;

    /// Number of confirmRunning calls.
    int confirms = 0;

    /// Number of rejectRunning calls.
    int rejects = 0;

    /// Number of restart calls.
    int restarts = 0;

    /// Counts the selection; always succeeds.
    // uses-cert: stamp GOLD 8424-4E54-98B6-BBCE
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber number) override
    {
        static_cast<void>(number);
        ++selects;
        return {};
    }

    /// Counts the confirmation; always succeeds.
    // uses-cert: stamp GOLD 93B3-ADF7-7E02-4DC7
    [[nodiscard]] std::expected<void, boot::BootError> confirmRunning()
        override
    {
        ++confirms;
        return {};
    }

    /// Counts the rejection; always succeeds.
    // uses-cert: stamp GOLD 4CF8-93CB-5DA8-AF0B
    [[nodiscard]] std::expected<void, boot::BootError> rejectRunning()
        override
    {
        ++rejects;
        return {};
    }

    /// Counts the restart.
    // uses-cert: stamp GOLD A251-50C7-B591-F2F2
    void restart() override { ++restarts; }

    /// Scheduled once a restart has been counted.
    // uses-cert: stamp GOLD A7BF-9E45-573E-D71C
    [[nodiscard]] boot::RestartState restartState() const noexcept override
    {
        return restarts == 0 ? boot::RestartState::Idle
                             : boot::RestartState::Scheduled;
    }
};

}  // namespace boot_shell_test
