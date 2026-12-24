// uses-cert: stamp-file GOLD 221E-F8DD-5872-DA2D
/// @file
/// GET /api/audio/presets and the four writes of the bank. Every write that
/// succeeds is answered with the new list; an empty slot is 404 empty_slot.
#pragma once

#include "api/command_gate.hpp"
#include "api/sound_presets.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/audio/presets.
// uses-cert: stamp GOLD 933F-3865-0971-3A9E
class PresetListEndpoint final : public boot::IEndpoint {
public:
    /// Lists the bank of the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 48DC-AC47-F548-FA66
    PresetListEndpoint(const ISoundPresets& port,
                       const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const ISoundPresets& port_;
    const ICommandGate& gate_;
};

/// POST /api/audio/presets/apply.
// uses-cert: stamp GOLD C06C-8A3B-216C-FAA8
class PresetApplyEndpoint final : public boot::IEndpoint {
public:
    /// Recalls through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 498C-EE9E-6276-24FE
    PresetApplyEndpoint(ISoundPresets& port,
                        const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    ISoundPresets& port_;
    const ICommandGate& gate_;
};

/// POST /api/audio/presets/save.
// uses-cert: stamp GOLD 3777-3D5B-16C7-DC93
class PresetSaveEndpoint final : public boot::IEndpoint {
public:
    /// Saves through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 3EFD-4B63-300D-1BB3
    PresetSaveEndpoint(ISoundPresets& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    ISoundPresets& port_;
    const ICommandGate& gate_;
};

/// POST /api/audio/presets/delete.
// uses-cert: stamp GOLD 278D-80AA-3EED-CE22
class PresetEraseEndpoint final : public boot::IEndpoint {
public:
    /// Empties through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD F0B6-06C8-A6E6-ECDD
    PresetEraseEndpoint(ISoundPresets& port,
                        const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    ISoundPresets& port_;
    const ICommandGate& gate_;
};

/// POST /api/audio/presets/defaults.
// uses-cert: stamp GOLD FA83-7033-DA5F-B574
class PresetDefaultsEndpoint final : public boot::IEndpoint {
public:
    /// Sets through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 995E-CD57-AE40-DB6A
    PresetDefaultsEndpoint(ISoundPresets& port,
                           const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    ISoundPresets& port_;
    const ICommandGate& gate_;
};

}  // namespace api
