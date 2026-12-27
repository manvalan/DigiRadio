// uses-cert: stamp-file GOLD B43B-306A-340F-C716
/// @file
/// The routes of the trial image of the Si4684. Never composed in a
/// release.
#pragma once

#include "api/command_gate.hpp"
#include "api/trial_boot_control.hpp"
#include "api/trial_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// The port and the gate every trial route goes through.
// uses-cert: stamp GOLD 2EC0-DC8E-17CE-7697
struct TrialPorts {
    /// The trial operations.
    ITrialControl& trial;
    /// POWER_UP and the injection of the trial.
    ITrialBoot& boot;
    /// The command gate of the HTTP channel.
    const ICommandGate& gate;
};

/// GET /api/trial/property?addr=a reads; PUT with {"addr","value"} writes
/// and keeps the value for the running band.
// uses-cert: stamp GOLD F631-9C15-3309-9D40
class TrialPropertyEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialPropertyEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);

    TrialPorts ports_;
};

/// GET /api/trial/test-rssi.
// uses-cert: stamp GOLD D313-2361-122E-7988
class TrialTestRssiEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialTestRssiEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    TrialPorts ports_;
};

/// GET /api/trial/state.
// uses-cert: stamp GOLD 1CA1-7CCE-5741-D166
class TrialStateEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialStateEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    TrialPorts ports_;
};

/// POST /api/trial/factory: forgets every write, the trial of POWER_UP
/// and the chosen injection.
// uses-cert: stamp GOLD 668F-0DD6-58D9-F3F2
class TrialFactoryEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialFactoryEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    TrialPorts ports_;
};

/// GET /api/trial/signal: reads the signal again, every field.
// uses-cert: stamp GOLD 27F7-FF15-38F7-2BD4
class TrialSignalEndpoint final : public boot::IEndpoint {
public:
    /// The ports must outlive the endpoint.
    explicit TrialSignalEndpoint(const TrialPorts& ports) noexcept;

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    TrialPorts ports_;
};

}  // namespace api
