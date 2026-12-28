// uses-cert: stamp-file GOLD BDC4-EA57-196F-1A60
/// @file
/// The wait for a scan.

#include "radio_api/scan_call.hpp"

#include "radio_api/port_failure_map.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 4F1F-1A61-E3F1-EE93
ScanCall::ScanCall(const ScanCallPorts& ports) noexcept : ports_(ports)
{
}

// uses-cert: stamp GOLD 9F43-850D-759B-AEA6
std::expected<radio::ScanReport, api::PortFailure> ScanCall::run(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    const core::Instant<core::ms> until = ports_.clock.now() + limit;
    return send(radio::command::StartScan{request}, until).and_then([&] {
        return await(until);
    });
}

// uses-cert: stamp GOLD 1A2B-5E98-A962-2905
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

// uses-cert: stamp GOLD AA2D-1080-4108-F8FC
std::expected<void, api::PortFailure> ScanCall::launch(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    return send(radio::command::StartScan{request},
                ports_.clock.now() + limit);
}

// uses-cert: stamp GOLD 3C93-29E9-DB9B-F7F7
std::expected<void, api::PortFailure> ScanCall::cancel(
    core::Delay<core::ms> limit)
{
    return send(radio::command::CancelScan{}, ports_.clock.now() + limit);
}

// uses-cert: stamp GOLD 93A3-C4E1-C26C-088A
const radio::IScanSource& ScanCall::source() const noexcept
{
    return ports_.source;
}

// uses-cert: stamp GOLD B869-7DD0-9C65-5578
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

// uses-cert: stamp GOLD FAA6-5285-E6EB-73E1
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
