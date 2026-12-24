// uses-cert: stamp-file GOLD 612E-834C-9BDD-59A5
/// @file
/// The "recovery" member of a manifest as JSON text.
#pragma once

#include <string>

#include "manifest_text.hpp"

namespace api_test {

/// The members of a good "recovery".
// uses-cert: stamp GOLD C84B-E5FE-66AC-F6CF
inline Members goodRecovery()
{
    return {{"version", jsonText("v1.2.3")},
            {"url", jsonText(kImageUrl)},
            {"size", std::to_string(kImageSize)},
            {"sha256", jsonText(kDigestHex)},
            {"approved", "[" + jsonText(kOtherDigestHex) + "]"}};
}

/// The good manifest with this text as "recovery".
// uses-cert: stamp GOLD 348A-9E7E-EAD6-7552
inline std::string manifestOffering(const std::string& recovery)
{
    Members members = goodMembers();
    members["recovery"] = recovery;
    return bodyOf(members);
}

}  // namespace api_test
