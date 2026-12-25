// uses-cert: stamp-file GOLD A85F-6969-5A6C-1D0A
/// @file
/// What the codecs of the v6 sound routes share.

#include "sound_json.hpp"

#include <algorithm>
#include <variant>

#include "api/json_keys.hpp"
#include "api/sound_v6_keys.hpp"
#include "dsp/scene_id.hpp"

namespace api {

// uses-cert: stamp GOLD AA3C-B70D-0765-2FF5
JsonBuilder sceneBody(const ActiveScene& scene)
{
    JsonBuilder body;
    if (!scene) {
        body.addText(keys::kKind, words::kCustomKind);
    } else if (const auto* factory =
                   std::get_if<dsp::mixer::FactoryScene>(&*scene)) {
        body.addText(keys::kKind, words::kFactoryKind);
        body.addText(keys::kId, words::kFactoryScenes[
            static_cast<std::size_t>(*factory)]);
    } else {
        body.addText(keys::kKind, words::kUserKind);
        body.addUnsigned(keys::kSlot,
            std::get_if<dsp::mixer::UserSceneSlot>(&*scene)->value());
    }
    return body;
}

// uses-cert: stamp GOLD 4573-8ADF-F122-CD48
std::expected<std::size_t, ApiError> wordIndex(
    std::span<const std::string_view> words, std::string_view word)
{
    const auto found = std::ranges::find(words, word);
    if (found == words.end()) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return static_cast<std::size_t>(found - words.begin());
}

// uses-cert: stamp GOLD BB1D-6C32-1949-B983
std::expected<std::optional<std::size_t>, ApiError> wordOf(
    const JsonObject& object, const WordMember& member)
{
    const auto word = object.text(member.name);
    if (!word) {
        return optionalOf<std::size_t>(std::unexpected(word.error()));
    }
    return wordIndex(member.words, *word)
        .transform([](std::size_t at) { return std::optional{at}; });
}

}  // namespace api
