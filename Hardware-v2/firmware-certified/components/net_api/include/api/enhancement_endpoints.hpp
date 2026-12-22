// uses-cert: stamp-file GOLD 7E99-E49B-237E-408F
/// @file
/// POST /api/audio/stereo-enhance, bass-enhance, beep and reset.
#pragma once

#include "api/command_gate.hpp"
#include "api/enhancement_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Sets the level of one effect and answers {"status":"saved"}. A body
/// without a level of 0 to 100 is 400 missing_field.
// uses-cert: stamp GOLD 4C11-0353-CECB-5189
class EnhanceEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one effect over the port, which, with the gate,
    /// must outlive the endpoint.
    // uses-cert: stamp GOLD 5B68-3688-DEF3-8F07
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
// uses-cert: stamp GOLD 607B-35F6-8D0A-AC56
class BeepEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 5228-2EC7-096E-BC82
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
// uses-cert: stamp GOLD 1A97-1C26-24BD-BCF4
class AudioResetEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD E4D9-1011-76AC-441F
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
