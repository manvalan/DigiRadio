// uses-cert: stamp-file GOLD 3209-6B9A-E016-3F79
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
// uses-cert: stamp GOLD 5EEA-834C-F1A2-5AD3
boot::HttpResponse bankFailure(PortFailure failure)
{
    if (failure == PortFailure::NotFound) {
        return {boot::HttpStatus::NotFound,
                errorAnswer(tokens::kEmptySlot)};
    }
    return dspFailureResponse(failure);
}

/// The list as it is now.
// uses-cert: stamp GOLD 3E30-CF60-E77C-6086
boot::HttpResponse listOf(const ISoundPresets& port)
{
    const auto bank = port.bank();
    if (!bank) {
        return bankFailure(bank.error());
    }
    return okResponse(serializePresetBank(*bank));
}

/// The answer to a write.
// uses-cert: stamp GOLD C203-E560-EC4C-E83D
boot::HttpResponse written(const ISoundPresets& port,
                           const std::expected<void, PortFailure>& done)
{
    if (!done) {
        return bankFailure(done.error());
    }
    return listOf(port);
}

/// 400 as the legacy preset parsers answered.
// uses-cert: stamp GOLD 0E0A-50B6-7A3B-E054
boot::HttpResponse badBody(ApiError error)
{
    return requestErrorResponse(BodyRule::AlwaysMissingField, error);
}

}  // namespace

// uses-cert: stamp GOLD 4F97-CAD0-A11E-50FA
boot::HttpResponse PresetListEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kListRoute, gate_)) {
        return *refusal;
    }
    return listOf(port_);
}

// uses-cert: stamp GOLD 9E87-F8E2-367A-261E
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

// uses-cert: stamp GOLD D8D5-7A87-145C-0F2B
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

// uses-cert: stamp GOLD 07C3-B756-D37C-05B9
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

// uses-cert: stamp GOLD 0EB4-5C30-4BC0-C6E4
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
