// uses-cert: stamp-file GOLD 4C2C-83BC-9CDD-DE49
/// @file
/// GET /api/audio/presets and the four writes of the bank. Every write that
/// succeeds is answered with the new list; an empty slot is 404 empty_slot.
#pragma once

#include "api/command_gate.hpp"
#include "api/sound_presets.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/audio/presets.
// uses-cert: stamp GOLD 7E25-5EF4-E44F-3C85
class PresetListEndpoint final : public boot::IEndpoint {
public:
    /// Lists the bank of the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 13E8-95AF-1E07-473D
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
// uses-cert: stamp GOLD 0205-C66A-0302-987A
class PresetApplyEndpoint final : public boot::IEndpoint {
public:
    /// Recalls through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 259D-4525-8B0B-365F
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
// uses-cert: stamp GOLD 318E-B1C0-E957-1AA6
class PresetSaveEndpoint final : public boot::IEndpoint {
public:
    /// Saves through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 8C5F-AC46-363D-52EB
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
// uses-cert: stamp GOLD 3048-696E-11CF-49D5
class PresetEraseEndpoint final : public boot::IEndpoint {
public:
    /// Empties through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD 0326-F215-B4BA-621E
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
// uses-cert: stamp GOLD C8C9-8A82-9276-64B2
class PresetDefaultsEndpoint final : public boot::IEndpoint {
public:
    /// Sets through the port, which, with the gate, must outlive it.
    // uses-cert: stamp GOLD B479-5829-6A88-C692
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
