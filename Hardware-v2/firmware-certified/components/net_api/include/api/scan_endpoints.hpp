// uses-cert: stamp-file GOLD FD87-E187-C988-3358
/// @file
/// The scan routes of the tuner: a station search and a band scan.
#pragma once

#include <expected>
#include <optional>

#include "api/command_gate.hpp"
#include "api/long_endpoint.hpp"
#include "api/radio_scan.hpp"

namespace api {

/// POST /api/tuner/scan, a long route: searches one station within
/// kStationScanDeadline. Failures answer as the tuner commands.
// uses-cert: stamp GOLD 4AB1-44E3-E4D1-EC46
class StationScanEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD BD8F-4920-581B-67E8
    StationScanEndpoint(IRadioScan& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// 404 to another method, 403 to a refused command, 400 to a refused
    /// body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Searches and answers the outcome.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] std::expected<ScanRequest, boot::HttpResponse> requestOf(
        const boot::HttpRequest& request) const;

    IRadioScan& port_;
    const ICommandGate& gate_;
};

/// POST /api/tuner/scan/full, a long route: lists a band within
/// kBandScanDeadline; a scan cut short answers 200 with "complete":false.
/// Another band is 400 invalid_band.
// uses-cert: stamp GOLD 0812-CDAE-A0E2-72C1
class BandScanEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 1EB1-BB47-FE8C-CF9B
    BandScanEndpoint(IRadioScan& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// 404 to another method, 403 to a refused command, 400 to a refused
    /// body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Scans and answers the stations.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] std::expected<TunerBand, boot::HttpResponse> bandOf(
        const boot::HttpRequest& request) const;

    IRadioScan& port_;
    const ICommandGate& gate_;
};

}  // namespace api
