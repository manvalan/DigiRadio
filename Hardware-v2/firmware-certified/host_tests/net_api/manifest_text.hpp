// uses-cert: stamp-file GOLD 6ACC-ECAF-9ABC-1359
/// @file
/// A release manifest as JSON text, member by member.
#pragma once

#include <map>
#include <string>
#include <string_view>

#include "release_test_constants.hpp"

namespace api_test {

/// The members of a manifest, as JSON text.
using Members = std::map<std::string, std::string>;

/// The text as a JSON string.
// uses-cert: stamp GOLD 8D32-4087-1EB5-0F47
inline std::string jsonText(std::string_view text)
{
    return "\"" + std::string(text) + "\"";
}

/// The members of a good manifest.
// uses-cert: stamp GOLD 9A55-DE8F-9F19-7032
inline Members goodMembers()
{
    return {{"schema", "1"},
            {"board", jsonText("digiradio-v2")},
            {"project", jsonText("digiradio_certified")},
            {"version", jsonText("1.2.0")},
            {"size", std::to_string(kImageSize)},
            {"sha256", jsonText(kDigestHex)},
            {"url", jsonText(kImageUrl)},
            {"notes", jsonText("Più stabile")},
            {"approved", "[" + jsonText(kOtherDigestHex) + "]"}};
}

/// The JSON object of the members.
// uses-cert: stamp GOLD CA66-3FA7-7CF0-AC8E
inline std::string bodyOf(const Members& members)
{
    std::string body = "{";
    for (const auto& [name, value] : members) {
        body += (body.size() == 1 ? "" : ",") + jsonText(name) + ":" + value;
    }
    return body + "}";
}

}  // namespace api_test
