// uses-cert: stamp-file GOLD 55C0-7476-F006-6873
/// @file
/// The "recovery" member of a manifest as JSON text.
#pragma once

#include <string>

#include "manifest_text.hpp"

namespace api_test {

/// The members of a good "recovery".
// uses-cert: stamp GOLD C5DC-949B-0D8A-22D7
inline Members goodRecovery()
{
    return {{"version", jsonText("v1.2.3")},
            {"url", jsonText(kImageUrl)},
            {"size", std::to_string(kImageSize)},
            {"sha256", jsonText(kDigestHex)},
            {"approved", "[" + jsonText(kOtherDigestHex) + "]"}};
}

/// The good manifest with this text as "recovery".
// uses-cert: stamp GOLD 84B4-C920-2581-2072
inline std::string manifestOffering(const std::string& recovery)
{
    Members members = goodMembers();
    members["recovery"] = recovery;
    return bodyOf(members);
}

}  // namespace api_test
