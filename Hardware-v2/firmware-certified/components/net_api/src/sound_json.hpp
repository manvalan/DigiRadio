// uses-cert: stamp-file GOLD 35FF-D42A-2FA0-4474
/// @file
/// What the codecs of the v6 sound routes share.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string_view>

#include "api/json_builder.hpp"
#include "api/json_value.hpp"
#include "api/scene_mixer.hpp"
#include "api/sound_refusals.hpp"

namespace api {

/// {"kind":...} of the scene that plays.
[[nodiscard]] JsonBuilder sceneBody(const ActiveScene& scene);

/// Where the word is in the list; OutOfRange when it is not there.
[[nodiscard]] std::expected<std::size_t, ApiError> wordIndex(
    std::span<const std::string_view> words, std::string_view word);

/// A member whose value is one word of a list.
// uses-cert: stamp GOLD 4A57-5A8D-9155-9B67
struct WordMember {
    /// Name of the member.
    std::string_view name;
    /// The words it may hold, in the order of the values they mean.
    std::span<const std::string_view> words;
};

/// Where the word of the member is in its list, or nothing when the member
/// is absent; OutOfRange for a word that is not listed.
[[nodiscard]] std::expected<std::optional<std::size_t>, ApiError> wordOf(
    const JsonObject& object, const WordMember& member);

/// The member as read, or nothing when it is absent.
template <typename Value>
// uses-cert: stamp GOLD FD30-366C-8E3F-A275
[[nodiscard]] std::expected<std::optional<Value>, ApiError> optionalOf(
    const std::expected<Value, ApiError>& read)
{
    if (read) {
        return std::optional<Value>{*read};
    }
    if (read.error() == ApiError::MissingField) {
        return std::optional<Value>{};
    }
    return std::unexpected(read.error());
}

/// The same result, with a failure of reading as a failure of the body.
template <typename Value>
// uses-cert: stamp GOLD 38BC-45CC-9730-662C
[[nodiscard]] Parsed<Value> asBody(std::expected<Value, ApiError> read)
{
    if (!read) {
        return std::unexpected(BodyFailure{read.error()});
    }
    return std::move(*read);
}

/// A failure of the body that is a refusal.
// uses-cert: stamp GOLD 487A-9CBD-39D9-D36A
[[nodiscard]] inline std::unexpected<BodyFailure> refused(SoundRefusal why)
{
    return std::unexpected(BodyFailure{why});
}

}  // namespace api
