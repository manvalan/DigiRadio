// uses-cert: stamp-file GOLD 71B6-C680-9B65-C87F
/// @file
/// The wait for a scan.

#include "radio_api/scan_call.hpp"

#include "radio_api/port_failure_map.hpp"

namespace radio_api {

// uses-cert: stamp GOLD CF03-D9ED-BDBE-34AD
ScanCall::ScanCall(const ScanCallPorts& ports) noexcept : ports_(ports)
{
}

// uses-cert: stamp GOLD 3B17-0758-CBA1-DFD9
std::expected<radio::ScanReport, api::PortFailure> ScanCall::run(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    const core::Instant<core::ms> until = ports_.clock.now() + limit;
    return send(radio::command::StartScan{request}, until).and_then([&] {
        return await(until);
    });
}

// uses-cert: stamp GOLD 6C34-8C95-852D-0757
const radio::IScanSource& ScanCall::source() const noexcept
{
    return ports_.source;
}

// uses-cert: stamp GOLD E3BE-7C57-04BF-92E1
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

// uses-cert: stamp GOLD 66ED-C79E-182D-91B0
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
