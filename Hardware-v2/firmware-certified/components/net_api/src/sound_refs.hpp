// uses-cert: stamp-file GOLD 873D-A8A7-FF24-071B
/// @file
/// How a scene or a preset is named in a body: {"kind":"factory","id":..},
/// {"kind":"user","slot":n} or {"kind":"custom"}; both are a factory value
/// or a slot of the user.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <variant>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_value.hpp"
#include "api/sound_refusals.hpp"
#include "api/sound_v6_keys.hpp"
#include "core/bounded.hpp"
#include "sound_json.hpp"

namespace api {

/// A slot of the user.
template <typename Range>
using Slot = core::Bounded<std::uint8_t, Range>;

/// The words of the factory values and the refusal of what is not there.
// uses-cert: stamp GOLD F902-6273-0385-7DA9
struct RefWords {
    /// Ids of the factory values, in their order.
    std::span<const std::string_view> ids;
    /// The refusal of an id or a slot that does not exist.
    SoundRefusal unknown;
};

/// {"kind":...} of what plays; empty is custom.
template <typename Factory, typename Range>
// uses-cert: stamp GOLD 957B-7180-F807-B3FE
[[nodiscard]] JsonBuilder refBody(
    const std::optional<std::variant<Factory, Slot<Range>>>& ref,
    std::span<const std::string_view> ids)
{
    JsonBuilder body;
    if (!ref) {
        body.addText(keys::kKind, words::kCustomKind);
    } else if (const auto* factory = std::get_if<Factory>(&*ref)) {
        body.addText(keys::kKind, words::kFactoryKind);
        body.addText(keys::kId, ids[static_cast<std::size_t>(*factory)]);
    } else {
        body.addText(keys::kKind, words::kUserKind);
        body.addUnsigned(keys::kSlot,
                         std::get_if<Slot<Range>>(&*ref)->value());
    }
    return body;
}

/// The user slot of the "slot" of a body.
template <typename Range>
// uses-cert: stamp GOLD 3B41-9756-9547-2AAF
[[nodiscard]] Parsed<Slot<Range>> slotOf(const JsonObject& body,
                                         SoundRefusal unknown)
{
    const auto number = asBody(body.integer(keys::kSlot));
    if (!number) {
        return std::unexpected(number.error());
    }
    if (*number < Range::kMin || *number > Range::kMax) {
        return refused(unknown);
    }
    return *Slot<Range>::make(static_cast<std::uint8_t>(*number));
}

/// The slot a save or a delete names; factory ones are not to be changed.
template <typename Range>
// uses-cert: stamp GOLD E089-7378-3CDB-705D
[[nodiscard]] Parsed<Slot<Range>> writableSlotOf(const JsonObject& body,
                                                 SoundRefusal unknown)
{
    const auto kind = body.text(keys::kKind);
    if (kind && *kind == words::kFactoryKind) {
        return refused(SoundRefusal::ReadOnly);
    }
    return slotOf<Range>(body, unknown);
}

/// The factory value of the "id" of a body.
template <typename Factory>
// uses-cert: stamp GOLD BBC6-A029-16CB-FF8F
[[nodiscard]] Parsed<Factory> factoryOf(const JsonObject& body,
                                        const RefWords& words)
{
    const auto id = asBody(body.text(keys::kId));
    if (!id) {
        return std::unexpected(id.error());
    }
    const auto at = wordIndex(words.ids, *id);
    if (!at) {
        return refused(words.unknown);
    }
    return static_cast<Factory>(*at);
}

/// What a body names by its kind.
template <typename Factory, typename Range>
// uses-cert: stamp GOLD AE3F-22EB-8369-5C48
[[nodiscard]] Parsed<std::variant<Factory, Slot<Range>>> refOf(
    const JsonObject& body, const RefWords& words)
{
    using Ref = std::variant<Factory, Slot<Range>>;
    const auto kind = asBody(body.text(keys::kKind));
    if (!kind) {
        return std::unexpected(kind.error());
    }
    if (*kind == words::kFactoryKind) {
        return factoryOf<Factory>(body, words).transform(
            [](Factory factory) { return Ref{factory}; });
    }
    if (*kind != words::kUserKind) {
        return std::unexpected(BodyFailure{ApiError::OutOfRange});
    }
    return slotOf<Range>(body, words.unknown).transform(
        [](Slot<Range> slot) { return Ref{slot}; });
}

}  // namespace api
