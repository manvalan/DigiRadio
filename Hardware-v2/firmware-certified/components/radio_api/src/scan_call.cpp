// uses-cert: stamp-file GOLD 73D1-18D6-95D8-B6BC
/// @file
/// The wait for a scan.

#include "radio_api/scan_call.hpp"

#include "radio_api/port_failure_map.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 6020-498A-26DE-698E
ScanCall::ScanCall(const ScanCallPorts& ports) noexcept : ports_(ports)
{
}

// uses-cert: stamp GOLD 3514-752C-C4E3-56D2
std::expected<radio::ScanReport, api::PortFailure> ScanCall::run(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    const core::Instant<core::ms> until = ports_.clock.now() + limit;
    return send(radio::command::StartScan{request}, until).and_then([&] {
        return await(until);
    });
}

// uses-cert: stamp GOLD B11A-F870-5DA8-9C7B
std::expected<void, api::PortFailure> ScanCall::launch(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    return send(radio::command::StartScan{request},
                ports_.clock.now() + limit);
}

// uses-cert: stamp GOLD 2D84-7145-DB22-25CB
const radio::IScanSource& ScanCall::source() const noexcept
{
    return ports_.source;
}

// uses-cert: stamp GOLD 0183-C28E-CEDF-6E9E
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

// uses-cert: stamp GOLD 5E7E-9C74-B5C0-A3AD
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
