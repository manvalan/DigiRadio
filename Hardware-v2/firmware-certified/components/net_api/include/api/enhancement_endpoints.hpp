// uses-cert: stamp-file GOLD 6BE8-AD94-C226-7B91
/// @file
/// POST /api/audio/stereo-enhance, bass-enhance, beep and reset.
#pragma once

#include "api/command_gate.hpp"
#include "api/enhancement_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Sets the level of one effect and answers {"status":"saved"}. A body
/// without a level of 0 to 100 is 400 missing_field.
// uses-cert: stamp GOLD 4944-54D7-67AF-AD81
class EnhanceEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one effect over the port, which, with the gate,
    /// must outlive the endpoint.
    // uses-cert: stamp GOLD 1C67-BF3D-75AE-849B
    EnhanceEndpoint(IEnhancementControl& port, const ICommandGate& gate,
                    EnhanceKind kind) noexcept
        : port_(port), gate_(gate), kind_(kind)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IEnhancementControl& port_;
    const ICommandGate& gate_;
    EnhanceKind kind_;
};

/// Switches the test tone and answers {"status":"saved"}, as the legacy
/// firmware, although nothing is stored.
// uses-cert: stamp GOLD DF2B-0316-8A81-3A4B
class BeepEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 87B1-9BE0-0BCA-1184
    BeepEndpoint(IEnhancementControl& port,
                 const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IEnhancementControl& port_;
    const ICommandGate& gate_;
};

/// Puts the factory profile back; the body is not read.
// uses-cert: stamp GOLD 2AC8-CFFD-ED87-77FE
class AudioResetEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 87EC-0D8C-F95B-2FA3
    AudioResetEndpoint(IEnhancementControl& port,
                       const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IEnhancementControl& port_;
    const ICommandGate& gate_;
};

}  // namespace api
