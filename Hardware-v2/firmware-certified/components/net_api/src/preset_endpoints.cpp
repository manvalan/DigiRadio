// uses-cert: stamp-file GOLD 04BA-F47D-C140-CC89
/// @file
/// The preset routes: gate, body, one call of the port, the new list.
#include "api/preset_endpoints.hpp"

#include "api/dsp_answers.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/preset_codec.hpp"
#include "api/status_answers.hpp"

namespace api {
namespace {

/// What the list serves.
constexpr Route kListRoute{boot::HttpMethod::Get,
                           commands::CommandId::AudioRead};

/// What the four writes serve.
constexpr Route kWriteRoute{boot::HttpMethod::Post,
                            commands::CommandId::AudioWrite};

/// The answer to a failed call of the bank.
// uses-cert: stamp GOLD 142B-BF68-73B4-59C1
boot::HttpResponse bankFailure(PortFailure failure)
{
    if (failure == PortFailure::NotFound) {
        return {boot::HttpStatus::NotFound,
                errorAnswer(tokens::kEmptySlot)};
    }
    return dspFailureResponse(failure);
}

/// The list as it is now.
// uses-cert: stamp GOLD 61B7-8C59-35FB-10BF
boot::HttpResponse listOf(const ISoundPresets& port)
{
    const auto bank = port.bank();
    if (!bank) {
        return bankFailure(bank.error());
    }
    return okResponse(serializePresetBank(*bank));
}

/// The answer to a write.
// uses-cert: stamp GOLD 60A6-BB0F-6B3C-79D4
boot::HttpResponse written(const ISoundPresets& port,
                           const std::expected<void, PortFailure>& done)
{
    if (!done) {
        return bankFailure(done.error());
    }
    return listOf(port);
}

/// 400 as the legacy preset parsers answered.
// uses-cert: stamp GOLD 8E7C-0A5B-C9A1-CBDE
boot::HttpResponse badBody(ApiError error)
{
    return requestErrorResponse(BodyRule::AlwaysMissingField, error);
}

}  // namespace

// uses-cert: stamp GOLD FCA7-68E1-69AA-6B2D
boot::HttpResponse PresetListEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kListRoute, gate_)) {
        return *refusal;
    }
    return listOf(port_);
}

// uses-cert: stamp GOLD 1423-BA98-C639-4898
boot::HttpResponse PresetApplyEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto id = parsePresetId(request.body);
    if (!id) {
        return badBody(id.error());
    }
    return written(port_, port_.apply(*id));
}

// uses-cert: stamp GOLD 3611-3E0D-BAF4-945E
boot::HttpResponse PresetSaveEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto wanted = parsePresetSave(request.body);
    if (!wanted) {
        return badBody(wanted.error());
    }
    return written(port_, port_.save(wanted->slot, wanted->name));
}

// uses-cert: stamp GOLD 737C-33AB-78E8-E0F9
boot::HttpResponse PresetEraseEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto slot = parsePresetSlot(request.body);
    if (!slot) {
        return badBody(slot.error());
    }
    return written(port_, port_.erase(*slot));
}

// uses-cert: stamp GOLD A3BA-04DA-B73B-A303
boot::HttpResponse PresetDefaultsEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto defaults = parsePresetDefaults(request.body);
    if (!defaults) {
        return badBody(defaults.error());
    }
    return written(port_, port_.setDefaults(*defaults));
}

}  // namespace api
