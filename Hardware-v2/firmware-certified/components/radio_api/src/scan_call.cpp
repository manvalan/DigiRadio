// uses-cert: stamp-file GOLD 50BA-9DDB-665C-EFB1
/// @file
/// The wait for a scan.

#include "radio_api/scan_call.hpp"

#include "radio_api/port_failure_map.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 7C5E-DF36-A0FA-E092
ScanCall::ScanCall(const ScanCallPorts& ports) noexcept : ports_(ports)
{
}

// uses-cert: stamp GOLD 3A1C-123F-F2A1-EDE9
std::expected<radio::ScanReport, api::PortFailure> ScanCall::run(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    const core::Instant<core::ms> until = ports_.clock.now() + limit;
    return send(radio::command::StartScan{request}, until).and_then([&] {
        return await(until);
    });
}

// uses-cert: stamp GOLD BCEC-FFF2-B6D7-666B
std::expected<radio::ScanReport, api::PortFailure> ScanCall::runKeepingPartial(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    const core::Instant<core::ms> until = ports_.clock.now() + limit;
    return send(radio::command::StartScan{request}, until).transform([&] {
        const auto ended = await(until);
        if (ended) {
            return *ended;
        }
        radio::ScanReport partial = ports_.source.report();
        partial.state = radio::ScanState::Done;
        partial.completeness = radio::ScanCompleteness::Incomplete;
        return partial;
    });
}

// uses-cert: stamp GOLD 8CDC-521F-0003-0595
std::expected<void, api::PortFailure> ScanCall::launch(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    return send(radio::command::StartScan{request},
                ports_.clock.now() + limit);
}

// uses-cert: stamp GOLD 9191-47B0-2D13-0947
const radio::IScanSource& ScanCall::source() const noexcept
{
    return ports_.source;
}

// uses-cert: stamp GOLD 8A5E-FF08-BA39-41F4
std::expected<void, api::PortFailure> ScanCall::send(
    const radio::RadioCommand& command, core::Instant<core::ms> until)
{
    const auto answer = ports_.queue.submit(command, until);
    if (!answer) {
        return std::unexpected(portFailureOf(answer.error()));
    }
    return answer->outcome.transform_error(
        [](radio::RadioError error) { return portFailureOf(error); });
}

// uses-cert: stamp GOLD E6A1-6314-78E7-FF01
std::expected<radio::ScanReport, api::PortFailure> ScanCall::await(
    core::Instant<core::ms> until)
{
    radio::ScanReport report = ports_.source.report();
    while (report.state == radio::ScanState::Running) {
        if (ports_.clock.now() >= until) {
            const core::Instant<core::ms> grace =
                until + radio::kScanPollPeriod;
            static_cast<void>(send(radio::command::CancelScan{}, grace));
            return std::unexpected(api::PortFailure::Timeout);
        }
        ports_.delay.wait(radio::kScanPollPeriod);
        report = ports_.source.report();
    }
    return report;
}

}  // namespace radio_api
