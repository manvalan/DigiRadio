// uses-cert: stamp-file GOLD D0C5-850C-340D-13BE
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
// uses-cert: stamp GOLD 9ECB-80D5-B376-EAB4
const PasswordRecord* recordOf(const std::optional<PasswordRecord>& stored)
{
    return stored ? &*stored : nullptr;
}

/// The current password of the request, or null when it gave none.
// uses-cert: stamp GOLD A2F8-39A5-E873-15BC
const MaintenancePassword* currentOf(const PasswordRequest& request)
{
    return request.current ? &*request.current : nullptr;
}

/// True when the stored bytes are not a valid record (not a storage failure).
// uses-cert: stamp GOLD 8283-C230-4722-79FB
bool isCorrupt(const std::expected<std::optional<PasswordRecord>,
                                   StoreError>& loaded)
{
    return !loaded && loaded.error() == StoreError::Corrupt;
}

}  // namespace

// uses-cert: stamp GOLD 9ECA-063C-F789-5EB5
BlePasswordEndpoint::BlePasswordEndpoint(const PasswordEndpointParts& parts)
    : parts_(parts), policy_(parts.check)
{
}

// uses-cert: stamp GOLD 9AB1-5920-4B46-93B0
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

// uses-cert: stamp GOLD 88B5-62FE-27CF-9197
boot::HttpResponse BlePasswordEndpoint::change(const PasswordRequest& request)
{
    const auto loaded = parts_.store.load();
    if (!loaded && !isCorrupt(loaded)) {
        return answerResponse(PasswordAnswer::StoreReadFailed);
    }
    const bool present = parts_.presence.isPresent(parts_.clock.now());
    if (isCorrupt(loaded) && !present) {
        return answerResponse(PasswordAnswer::RecordCorrupt);
    }
    const std::optional<PasswordRecord> stored =
        loaded ? *loaded : std::nullopt;
    return decide(request, stored);
}

// uses-cert: stamp GOLD 2799-F194-1D4A-1AD0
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

// uses-cert: stamp GOLD 973A-72AD-059C-FDBC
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

// uses-cert: stamp GOLD DE6A-7344-7DBE-13B8
boot::HttpResponse BlePasswordEndpoint::storePassword(
    const MaintenancePassword& password)
{
    const auto record = parts_.factory.create(password);
    if (!record) {
        return answerResponse(PasswordAnswer::RecordFailed);
    }
    if (!parts_.store.save(*record)) {
        return answerResponse(PasswordAnswer::StoreWriteFailed);
    }
    parts_.guard.recordSuccess();
    return answerResponse(PasswordAnswer::Stored);
}

}  // namespace ble_maint
