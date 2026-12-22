// uses-cert: stamp-file GOLD 45F5-B7F5-A5C6-7AB7
/// @file
/// The U14 service as the port of the HTTP layer.

#include "dsp_ports/u14_control_adapter.hpp"

#include <array>
#include <cstddef>
#include <variant>

namespace dsp_ports {

namespace {

using Reason = api::U14Reason;

/// The verdicts, in the order of dsp::U14State.
constexpr std::array kVerdicts{api::U14Verdict::NotVerified,
    api::U14Verdict::Same, api::U14Verdict::Different,
    api::U14Verdict::Blank, api::U14Verdict::Unreadable};

/// The works, in the order of dsp::U14Phase.
constexpr std::array kWorks{
    api::U14Work::Idle, api::U14Work::Preparing, api::U14Work::Reading};

/// The reasons of the errors, in the order of dsp::U14Error.
constexpr std::array kErrorReasons{Reason::Bus, Reason::WrongSignature,
    Reason::BadStatus, Reason::BadImage, Reason::BadAddress,
    Reason::WriterStart};

/// The reasons of the refusals, in the order of dsp::U14Refusal.
constexpr std::array kRefusalReasons{Reason::AnalogOff,
    Reason::UpdateRunning, Reason::BridgeActive, Reason::Busy,
    Reason::WrongSource};

/// The reason of a failure.
// uses-cert: stamp GOLD 60EE-BE31-3CF6-C4C7
Reason reasonOf(const dsp::U14Failure& failure)
{
    if (const auto* error = std::get_if<dsp::U14Error>(&failure)) {
        return kErrorReasons[static_cast<std::size_t>(*error)];
    }
    const auto refusal = std::get<dsp::U14Refusal>(failure);
    return kRefusalReasons[static_cast<std::size_t>(refusal)];
}

/// The port failure of a refusal.
// uses-cert: stamp GOLD 9432-DCD7-A52E-9B80
api::PortFailure failureOf(dsp::U14Refusal refusal)
{
    return refusal == dsp::U14Refusal::AnalogOff
        ? api::PortFailure::AnalogOff
        : api::PortFailure::Rejected;
}

/// The report as the HTTP layer sees it.
// uses-cert: stamp GOLD 49CE-93C8-97DE-33F2
api::U14View viewOf(const dsp::U14Report& report)
{
    api::U14View view{
        .state = kVerdicts[static_cast<std::size_t>(report.state)],
        .phase = kWorks[static_cast<std::size_t>(report.phase)],
        .observed = report.observed,
        .done = report.done,
        .checkedAt = report.checkedAt};
    if (report.failure) {
        view.reason = reasonOf(*report.failure);
    }
    if (report.signature) {
        view.signature = report.signature->value();
    }
    return view;
}

}  // namespace

// uses-cert: stamp GOLD D577-0F51-3A96-3E03
std::expected<api::U14View, api::PortFailure> U14ControlAdapter::status() const
{
    return viewOf(service_.report());
}

// uses-cert: stamp GOLD 2746-097F-E519-FCED
std::expected<void, api::PortFailure> U14ControlAdapter::read(
    const platform::ExplicitCommand& command)
{
    return dsp::U14Check::make(command)
        .and_then([this](dsp::U14Check check) {
            return service_.request(check);
        })
        .transform_error(failureOf);
}

}  // namespace dsp_ports
