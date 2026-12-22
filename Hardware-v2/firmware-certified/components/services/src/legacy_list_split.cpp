// uses-cert: stamp-file GOLD 7D88-11FE-A835-413E
/// @file
/// Structure of the legacy list. Objects are delimited by counting braces,
/// as the legacy firmware did.

#include "svc/legacy_list_split.hpp"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string_view>
#include <vector>

#include "svc/legacy_station_constants.hpp"

namespace svc {

namespace {

// uses-cert: stamp GOLD D0C2-3714-A51A-8F18
std::string_view withoutSpaces(std::string_view text) noexcept
{
    return text.substr(
        std::min(text.find_first_not_of(kLegacySpaces), text.size()));
}

/// What follows the tokens, spaces allowed between them; nothing when the
/// text does not start with them.
// uses-cert: stamp GOLD 3973-8A8B-F731-505C
std::optional<std::string_view> after(
    std::string_view text, std::initializer_list<std::string_view> tokens)
{
    for (const std::string_view token : tokens) {
        text = withoutSpaces(text);
        if (!text.starts_with(token)) {
            return std::nullopt;
        }
        text.remove_prefix(token.size());
    }
    return text;
}

/// Change of brace depth that the character makes.
// uses-cert: stamp GOLD 2228-E36C-DED9-651F
int depthStep(char character) noexcept
{
    if (character == kLegacyObjectOpen[0]) {
        return 1;
    }
    return character == kLegacyObjectClose[0] ? -1 : 0;
}

/// Length of the object that starts the text, if it is closed.
// uses-cert: stamp GOLD B751-B37B-751F-C57D
std::optional<std::size_t> objectLength(std::string_view text) noexcept
{
    if (!text.starts_with(kLegacyObjectOpen)) {
        return std::nullopt;
    }
    int depth = 0;
    for (std::size_t position = 0; position < text.size(); ++position) {
        depth += depthStep(text[position]);
        if (depth == 0) {
            return position + 1;
        }
    }
    return std::nullopt;
}

/// Collects the comma-separated objects at the front of the text and returns
/// what follows them; nothing when one is missing or not closed.
// uses-cert: stamp GOLD ECA5-621D-73C9-D553
std::optional<std::string_view> takeObjects(
    std::string_view rest, std::vector<std::string_view>& objects)
{
    std::optional<std::string_view> next = rest;
    while (next) {
        rest = withoutSpaces(*next);
        const auto length = objectLength(rest);
        if (!length) {
            return std::nullopt;
        }
        objects.push_back(rest.substr(0, *length));
        rest.remove_prefix(*length);
        next = after(rest, {kLegacySeparator});
    }
    return rest;
}

}  // namespace

// uses-cert: stamp GOLD A19D-3560-2E83-4509
std::optional<std::vector<std::string_view>> splitLegacyList(
    std::string_view json)
{
    std::optional<std::string_view> rest =
        after(json, {kLegacyObjectOpen, kLegacyListName, kLegacyColon,
                     kLegacyArrayOpen});
    std::vector<std::string_view> objects;
    if (rest && !after(*rest, {kLegacyArrayClose})) {
        rest = takeObjects(*rest, objects);
    }
    if (rest) {
        rest = after(*rest, {kLegacyArrayClose, kLegacyObjectClose});
    }
    if (!rest || !withoutSpaces(*rest).empty()) {
        return std::nullopt;
    }
    return objects;
}

}  // namespace svc
