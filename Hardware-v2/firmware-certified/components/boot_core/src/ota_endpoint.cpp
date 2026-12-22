// uses-cert: stamp-file GOLD 6D16-EF09-E119-CE7C
/// @file
/// Upload of a firmware image: slot choice, streaming, commit and answers.

#include "boot/ota_endpoint.hpp"

#include <array>

#include "boot/ota_target_selector.hpp"
#include "boot/partition_constants.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

namespace {

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

/// Length of a body that declares no image.
constexpr std::size_t kNoLength = 0;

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

// uses-cert: stamp GOLD 87D1-1F15-3AD7-9059
OtaEndpoint::OtaEndpoint(ISlotTable& slots, IOtaSink& sink,
                         IBootControl& control) noexcept
    : slots_(slots), sink_(sink), control_(control)
{
}

// uses-cert: stamp GOLD 375D-1DBB-1251-3BB3
HttpResponse OtaEndpoint::upload(IBodyReader& body)
{
    if (control_.restartState() != RestartState::Idle) {
        return failureResponse(EndpointFailure::RestartPending);
    }
    const std::size_t length = body.contentLength();
    if (length == kNoLength) {
        return failureResponse(EndpointFailure::SizeMissing);
    }
    const auto result = transfer(body, length);
    if (!result) {
        return failureResponse(result.error());
    }
    return restartingResponse();
}

// uses-cert: stamp GOLD BDEE-8B83-313B-D4CE
std::expected<void, EndpointFailure> OtaEndpoint::transfer(IBodyReader& body,
                                                           std::size_t length)
{
    const auto target = chooseTarget();
    if (!target) {
        return std::unexpected(target.error());
    }
    OtaSession session(sink_, kOtaSlotCapacityBytes);
    const auto started = session.start(*target, length);
    if (!started) {
        return std::unexpected(failureOf(started.error()));
    }
    const auto streamed = streamBody(body, session);
    if (!streamed) {
        return streamed;
    }
    return commit(session, *target);
}

// uses-cert: stamp GOLD C19E-79BF-C265-B5CC
std::expected<std::uint8_t, EndpointFailure> OtaEndpoint::chooseTarget()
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

// uses-cert: stamp GOLD 030E-859A-A587-B365
std::expected<std::uint8_t, EndpointFailure> OtaEndpoint::confirmTarget(
    std::uint8_t target)
{
    const auto again = describeSlot(target);
    if (!again) {
        return std::unexpected(again.error());
    }
    if (!isWritable(*again)) {
        return std::unexpected(EndpointFailure::TargetChanged);
    }
    return target;
}

// uses-cert: stamp GOLD D17E-712F-ADF8-7311
std::expected<SlotInfo, EndpointFailure> OtaEndpoint::describeSlot(
    std::uint8_t index)
{
    const auto described = slots_.describe(index);
    if (!described) {
        return std::unexpected(EndpointFailure::SlotTableFailed);
    }
    return *described;
}

// uses-cert: stamp GOLD D620-253A-ECBA-45DC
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

// uses-cert: stamp GOLD E5E7-23F8-F42A-89B7
std::expected<void, EndpointFailure> OtaEndpoint::commit(OtaSession& session,
                                                         std::uint8_t target)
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
