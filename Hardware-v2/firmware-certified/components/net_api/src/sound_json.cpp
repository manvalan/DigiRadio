// uses-cert: stamp-file GOLD 9116-147B-7A3B-34C1
/// @file
/// What the codecs of the v6 sound routes share.

#include "sound_json.hpp"

#include <algorithm>


namespace api {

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
