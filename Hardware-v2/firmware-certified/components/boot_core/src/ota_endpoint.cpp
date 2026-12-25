// uses-cert: stamp-file GOLD B05E-5502-4F4E-25CC
/// @file
/// Upload of a firmware image: slot choice, streaming, commit and answers.

#include "boot/ota_endpoint.hpp"

#include <array>

#include "boot/ota_target_selector.hpp"
#include "boot/partition_constants.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

namespace {

/// Number of the first OTA slot.
constexpr SlotNumber kFirstSlot{0};

/// Number of the second OTA slot.
constexpr SlotNumber kSecondSlot{1};

/// Length of a body that declares no image.
constexpr core::Size<core::bytes> kNoLength{0};

/// True when a slot may receive a new image: it is neither the safe image nor
/// the one running now.
// uses-cert: stamp GOLD CB3B-0CD1-47A0-6777
bool isWritable(const SlotInfo& slot) noexcept
{
    return slot.content() != SlotContent::Safe && !slot.isRunning();
}

/// Endpoint answer for each session error, in the order of OtaSessionError.
constexpr auto kSessionFailures = std::to_array<EndpointFailure>({
    EndpointFailure::WriteFailed,
    EndpointFailure::SizeMissing,
    EndpointFailure::SizeTooLarge,
    EndpointFailure::BodyOverrun,
    EndpointFailure::WriteFailed,
    EndpointFailure::BodyIncomplete,
    EndpointFailure::RecoveryInstalling,
});

/// Endpoint answer for each refusal of the slot choice, in the order of
/// RefusalReason.
constexpr auto kRefusalFailures = std::to_array<EndpointFailure>({
    EndpointFailure::RebootIntoSafeFirst,
    EndpointFailure::RebootIntoSafeFirst,
    EndpointFailure::InvalidTable,
});

/// Endpoint answer for a session error.
// uses-cert: stamp GOLD EE7B-3B9A-97F4-7719
EndpointFailure failureOf(OtaSessionError error) noexcept
{
    return kSessionFailures[static_cast<std::size_t>(error)];
}

/// Endpoint answer for a slot choice that is refused.
// uses-cert: stamp GOLD 0663-5EA8-4508-EFAE
EndpointFailure failureOf(RefusalReason reason) noexcept
{
    return kRefusalFailures[static_cast<std::size_t>(reason)];
}

}  // namespace

// uses-cert: stamp GOLD 05F5-8BD4-52B1-5483
OtaEndpoint::OtaEndpoint(ISlotTable& slots, IOtaSink& sink,
                         IBootControl& control,
                         const IUpdatePower& power) noexcept
    : slots_(slots), sink_(sink), control_(control), power_(power)
{
}

// uses-cert: stamp GOLD 8D2F-2303-FAC6-CE61
HttpResponse OtaEndpoint::upload(IBodyReader& body)
{
    if (control_.restartState() != RestartState::Idle) {
        return failureResponse(EndpointFailure::RestartPending);
    }
    if (power_.now() == UpdatePower::TooLow) {
        return failureResponse(EndpointFailure::BatteryLow);
    }
    if (!sink_.ready()) {
        return otaFailureResponse(EndpointFailure::RecoveryInstalling);
    }
    const core::Size<core::bytes> length = body.contentLength();
    if (length == kNoLength) {
        return otaFailureResponse(EndpointFailure::SizeMissing);
    }
    const auto result = transfer(body, length);
    if (!result) {
        return otaFailureResponse(result.error());
    }
    return otaStoredResponse(kOtaReportedRebootDelay);
}

// uses-cert: stamp GOLD FB92-DA5B-DC47-C17C
std::expected<void, EndpointFailure> OtaEndpoint::transfer(
    IBodyReader& body, core::Size<core::bytes> length)
{
    const auto target = chooseTarget();
    if (!target) {
        return std::unexpected(target.error());
    }
    OtaSession session(sink_, kOtaSlotCapacityBytes);
    const auto started = session.start(target->value(), length);
    if (!started) {
        return std::unexpected(failureOf(started.error()));
    }
    const auto streamed = streamBody(body, session);
    if (!streamed) {
        return streamed;
    }
    return commit(session, *target);
}

// uses-cert: stamp GOLD 9A42-8A4D-D716-1D6B
std::expected<core::SlotIndex, EndpointFailure> OtaEndpoint::chooseTarget()
{
    const auto first = describeSlot(kFirstSlot);
    const auto second = describeSlot(kSecondSlot);
    if (!first) {
        return std::unexpected(first.error());
    }
    if (!second) {
        return std::unexpected(second.error());
    }
    const auto selected = OtaTargetSelector::select(*first, *second);
    if (!selected) {
        return std::unexpected(failureOf(selected.error()));
    }
    return confirmTarget(*selected);
}

// uses-cert: stamp GOLD BDCC-C196-2B0D-77ED
std::expected<core::SlotIndex, EndpointFailure> OtaEndpoint::confirmTarget(
    core::SlotIndex target)
{
    const auto again = describeSlot(target.value());
    if (!again) {
        return std::unexpected(again.error());
    }
    if (!isWritable(*again)) {
        return std::unexpected(EndpointFailure::TargetChanged);
    }
    return target;
}

// uses-cert: stamp GOLD 826D-9AE0-E092-2299
std::expected<SlotInfo, EndpointFailure> OtaEndpoint::describeSlot(
    SlotNumber number)
{
    const auto described = slots_.describe(number);
    if (!described) {
        return std::unexpected(EndpointFailure::SlotTableFailed);
    }
    return *described;
}

// uses-cert: stamp GOLD 9B26-4C8D-EE16-23BB
std::expected<void, EndpointFailure> OtaEndpoint::streamBody(
    IBodyReader& body, OtaSession& session)
{
    while (!body.atEnd()) {
        if (!body.readChunk()) {
            session.cancel();
            return std::unexpected(EndpointFailure::BodyIncomplete);
        }
        const auto pushed = session.push(body.chunk());
        if (!pushed) {
            return std::unexpected(failureOf(pushed.error()));
        }
    }
    return {};
}

// uses-cert: stamp GOLD D310-C6A4-062A-1334
std::expected<void, EndpointFailure> OtaEndpoint::commit(OtaSession& session,
                                                         core::SlotIndex target)
{
    const auto finished = session.finish();
    if (!finished) {
        return std::unexpected(failureOf(finished.error()));
    }
    const auto booted = bootIntoSlot(control_, target);
    if (!booted) {
        return std::unexpected(EndpointFailure::ActivationFailed);
    }
    return {};
}

}  // namespace boot
