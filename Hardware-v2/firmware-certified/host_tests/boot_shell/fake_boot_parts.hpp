// uses-cert: stamp-file GOLD 50D6-BF02-FD4C-5689
/// @file
/// Fake endpoint and fake boot control of the boot-shell tests. The endpoint
/// answers a fixed status and body; the boot control counts every command it
/// receives, so a test can prove which commands were reached.
#pragma once

#include <cstdint>
#include <expected>
#include <string>

#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"

namespace boot_shell_test {

/// Endpoint that answers with a fixed status and body.
// uses-cert: stamp GOLD A530-F8C3-861F-404B
class FakeEndpoint final : public boot::IEndpoint {
public:
    /// Status the endpoint answers with.
    boot::HttpStatus status = boot::HttpStatus::Ok;

    /// Body the endpoint answers with.
    std::string body = "{}";

    /// Answers with the fixed status and body, whatever the request.
    // uses-cert: stamp GOLD B85B-EC0F-4F04-02D5
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override
    {
        static_cast<void>(request);
        return boot::HttpResponse{status, body};
    }
};

/// Boot control that counts every command it receives.
// uses-cert: stamp GOLD 600D-F1A7-D623-C36B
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
    // uses-cert: stamp GOLD 871D-590B-B58D-AF7A
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        std::uint8_t index) override
    {
        static_cast<void>(index);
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
};

}  // namespace boot_shell_test
