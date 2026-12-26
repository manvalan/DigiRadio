// uses-cert: stamp-file GOLD D73E-DA89-69A2-AFAF
/// @file
/// Password endpoint: parse, ask the policy, build the record, save it.

#include "ble_maint/ble_password_endpoint.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include "boot/endpoint_response.hpp"

namespace ble_maint {

namespace {

/// Answers of the errors of the request, in the order of
/// PasswordRequestError.
constexpr auto kRequestAnswers = std::to_array<PasswordAnswer>({
    PasswordAnswer::BadRequest,
    PasswordAnswer::PasswordMissing,
    PasswordAnswer::PasswordInvalid,
    PasswordAnswer::CurrentInvalid,
});

/// Number of errors of the request: the last one, counted from zero, plus one.
constexpr std::size_t kRequestErrors =
    static_cast<std::size_t>(PasswordRequestError::InvalidCurrent) + 1;

static_assert(kRequestAnswers.size() == kRequestErrors,
              "one answer for each error of the request");

/// The stored record, or null when there is none.
// uses-cert: stamp GOLD A2E6-D171-3788-F151
const PasswordRecord* recordOf(const std::optional<PasswordRecord>& stored)
{
    return stored ? &*stored : nullptr;
}

/// The current password of the request, or null when it gave none.
// uses-cert: stamp GOLD CFFE-6CB2-E073-E6E0
const MaintenancePassword* currentOf(const PasswordRequest& request)
{
    return request.current ? &*request.current : nullptr;
}

/// The refusal of stored bytes this firmware cannot use, when nobody is at
/// the board to replace them.
// uses-cert: stamp GOLD B197-853D-6EA9-F7B9
PasswordAnswer refusalOf(StoreError error)
{
    return error == StoreError::NewerVersion ? PasswordAnswer::RecordNewer
                                             : PasswordAnswer::RecordCorrupt;
}

}  // namespace

// uses-cert: stamp GOLD 63AA-3860-B6B0-B685
BlePasswordEndpoint::BlePasswordEndpoint(const PasswordEndpointParts& parts,
                                         const boot::IOtaState& busy)
    : parts_(parts), policy_(parts.check), busy_(busy)
{
}

// uses-cert: stamp GOLD 6CE2-06CF-F69E-8719
boot::HttpResponse BlePasswordEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Post) {
        return boot::notServedResponse();
    }
    const auto parsed = parsePasswordRequest(request.body);
    if (!parsed) {
        const auto index = static_cast<std::size_t>(parsed.error());
        return answerResponse(kRequestAnswers[index]);
    }
    return change(*parsed);
}

// uses-cert: stamp GOLD 40ED-E599-F70F-1314
boot::HttpResponse BlePasswordEndpoint::change(const PasswordRequest& request)
{
    const auto loaded = parts_.store.load();
    if (!loaded && loaded.error() == StoreError::ReadFailed) {
        return answerResponse(PasswordAnswer::StoreReadFailed);
    }
    if (!loaded && !parts_.presence.isPresent(parts_.clock.now())) {
        return answerResponse(refusalOf(loaded.error()));
    }
    const std::optional<PasswordRecord> stored =
        loaded ? *loaded : std::nullopt;
    return decide(request, stored);
}

// uses-cert: stamp GOLD E9AD-1ACE-EC27-330C
boot::HttpResponse BlePasswordEndpoint::decide(
    const PasswordRequest& request, const std::optional<PasswordRecord>& stored)
{
    const bool compares = stored && request.current;
    const core::Delay<core::ms> wait =
        compares ? parts_.guard.remainingWait(parts_.clock.now())
                 : core::Delay<core::ms>{0};
    if (wait > core::Delay<core::ms>{0}) {
        return waitResponse(wait);
    }
    return verdict(request, stored);
}

// uses-cert: stamp GOLD DF02-C488-25A8-BA20
boot::HttpResponse BlePasswordEndpoint::verdict(
    const PasswordRequest& request, const std::optional<PasswordRecord>& stored)
{
    const SetRequest set{recordOf(stored), currentOf(request)};
    switch (policy_.decide(set)) {
    case SetDecision::Allowed:
        return storePassword(request.password);
    case SetDecision::RefusedAlreadySet:
        return answerResponse(PasswordAnswer::AlreadySet);
    case SetDecision::RefusedWrongCurrent:
        break;
    }
    parts_.guard.recordFailure(parts_.clock.now());
    return answerResponse(PasswordAnswer::WrongCurrent);
}

// uses-cert: stamp GOLD 5B9C-451C-0BF5-AA74
boot::HttpResponse BlePasswordEndpoint::storePassword(
    const MaintenancePassword& password)
{
    // The access point takes less than the maintenance link does.
    const auto passphrase = boot::parseBoardApPassphrase(password.reveal());
    if (!passphrase) {
        return answerResponse(PasswordAnswer::PasswordInvalid);
    }
    // Asked after the request is judged, and before the costly record.
    if (busy_.inProgress()) {
        return answerResponse(PasswordAnswer::Busy);
    }
    const auto record = parts_.factory.create(password);
    if (!record) {
        return answerResponse(PasswordAnswer::RecordFailed);
    }
    if (!parts_.writer.save(*record, *passphrase)) {
        return answerResponse(PasswordAnswer::StoreWriteFailed);
    }
    parts_.guard.recordSuccess();
    return answerResponse(PasswordAnswer::Stored);
}

}  // namespace ble_maint
