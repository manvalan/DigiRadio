// uses-cert: stamp-file GOLD 4E49-2490-49DC-3E48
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
// uses-cert: stamp GOLD B96E-6D89-2F93-FF37
struct RequestLog {
    /// Body of the last request.
    std::string lastBody;

    /// Number of requests.
    int count = 0;

    /// Keeps the body of one more request.
    // uses-cert: stamp GOLD 077E-871A-AC8E-4968
    void record(const std::string& body)
    {
        lastBody = body;
        ++count;
    }
};

/// Endpoint that answers with a fixed status and body.
// uses-cert: stamp GOLD 0CFC-A930-05D8-4F23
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
    // uses-cert: stamp GOLD F23B-3BE5-927C-2D9C
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override
    {
        log->record(request.body);
        return boot::HttpResponse{status, body};
    }
};

/// Boot control that counts every command it receives.
// uses-cert: stamp GOLD B84C-58DB-B555-CF13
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
    // uses-cert: stamp GOLD 80AF-8763-79A3-AE6E
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber number) override
    {
        static_cast<void>(number);
        ++selects;
        return {};
    }

    /// Counts the confirmation; always succeeds.
    // uses-cert: stamp GOLD F3E8-4A13-3C33-62A7
    [[nodiscard]] std::expected<void, boot::BootError> confirmRunning()
        override
    {
        ++confirms;
        return {};
    }

    /// Counts the rejection; always succeeds.
    // uses-cert: stamp GOLD B18F-4F9C-234D-B229
    [[nodiscard]] std::expected<void, boot::BootError> rejectRunning()
        override
    {
        ++rejects;
        return {};
    }

    /// Counts the restart.
    // uses-cert: stamp GOLD 7B15-BF9C-BEB6-08B2
    void restart() override { ++restarts; }

    /// Scheduled once a restart has been counted.
    // uses-cert: stamp GOLD 9142-9BA5-A2FA-6BEF
    [[nodiscard]] boot::RestartState restartState() const noexcept override
    {
        return restarts == 0 ? boot::RestartState::Idle
                             : boot::RestartState::Scheduled;
    }
};

}  // namespace boot_shell_test
