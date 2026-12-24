// uses-cert: stamp-file GOLD 5F83-6639-B6EE-353C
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
// uses-cert: stamp GOLD 7561-4287-8401-CCDC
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
});

/// Endpoint answer for each refusal of the slot choice, in the order of
/// RefusalReason.
constexpr auto kRefusalFailures = std::to_array<EndpointFailure>({
    EndpointFailure::RebootIntoSafeFirst,
    EndpointFailure::RebootIntoSafeFirst,
    EndpointFailure::InvalidTable,
});

/// Endpoint answer for a session error.
// uses-cert: stamp GOLD 964D-2AB1-0657-E4E4
EndpointFailure failureOf(OtaSessionError error) noexcept
{
    return kSessionFailures[static_cast<std::size_t>(error)];
}

/// Endpoint answer for a slot choice that is refused.
// uses-cert: stamp GOLD 1BCA-A817-1C56-C255
EndpointFailure failureOf(RefusalReason reason) noexcept
{
    return kRefusalFailures[static_cast<std::size_t>(reason)];
}

}  // namespace

// uses-cert: stamp GOLD 6B51-5F0C-69B5-D202
OtaEndpoint::OtaEndpoint(ISlotTable& slots, IOtaSink& sink,
                         IBootControl& control,
                         const IUpdatePower& power) noexcept
    : slots_(slots), sink_(sink), control_(control), power_(power)
{
}

// uses-cert: stamp GOLD 7A82-FA45-8442-B05C
HttpResponse OtaEndpoint::upload(IBodyReader& body)
{
    if (control_.restartState() != RestartState::Idle) {
        return failureResponse(EndpointFailure::RestartPending);
    }
    if (power_.now() == UpdatePower::TooLow) {
        return failureResponse(EndpointFailure::BatteryLow);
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

// uses-cert: stamp GOLD 3452-4E71-67FF-52C4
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

// uses-cert: stamp GOLD F00E-5A5D-00D6-D2AE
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

// uses-cert: stamp GOLD 2387-73FF-DDF7-AF45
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

// uses-cert: stamp GOLD 8069-DCD0-56E2-BC56
std::expected<SlotInfo, EndpointFailure> OtaEndpoint::describeSlot(
    SlotNumber number)
{
    const auto described = slots_.describe(number);
    if (!described) {
        return std::unexpected(EndpointFailure::SlotTableFailed);
    }
    return *described;
}

// uses-cert: stamp GOLD 91DA-D684-F79C-39E7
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

// uses-cert: stamp GOLD 434F-8D9A-069F-0C7A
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
