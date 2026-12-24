// uses-cert: stamp-file GOLD 4856-7431-8A49-5F66
/// @file
/// The wait for a scan.

#include "radio_api/scan_call.hpp"

#include "radio_api/port_failure_map.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 5AC0-B408-0AA1-FA07
ScanCall::ScanCall(const ScanCallPorts& ports) noexcept : ports_(ports)
{
}

// uses-cert: stamp GOLD A702-1E54-1913-1763
std::expected<radio::ScanReport, api::PortFailure> ScanCall::run(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    const core::Instant<core::ms> until = ports_.clock.now() + limit;
    return send(radio::command::StartScan{request}, until).and_then([&] {
        return await(until);
    });
}

// uses-cert: stamp GOLD 6D77-28E0-9E1D-9F39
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

// uses-cert: stamp GOLD 9592-EF42-CE2A-426A
std::expected<void, api::PortFailure> ScanCall::launch(
    const radio::ScanRequest& request, core::Delay<core::ms> limit)
{
    return send(radio::command::StartScan{request},
                ports_.clock.now() + limit);
}

// uses-cert: stamp GOLD D262-025A-E6E5-602D
const radio::IScanSource& ScanCall::source() const noexcept
{
    return ports_.source;
}

// uses-cert: stamp GOLD 8AAC-8F33-E044-4366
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

// uses-cert: stamp GOLD 37AF-A1F6-B884-1AEE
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
