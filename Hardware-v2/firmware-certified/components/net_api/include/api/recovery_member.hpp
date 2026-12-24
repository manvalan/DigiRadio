// uses-cert: stamp-file GOLD 3BEA-45E8-E971-CE68
/// @file
/// The "recovery" member of the release manifest.
#pragma once

#include <optional>

#include "api/json_value.hpp"
#include "recovery/recovery_entry.hpp"

namespace api {

/// The entry of "recovery": {"version","url","size","sha256","approved"}.
/// Nothing when the member is absent, is not of that form or breaks a rule
/// of the entry: the rest of the manifest is read the same either way.
[[nodiscard]] std::optional<recovery::RecoveryEntry> recoveryMemberOf(
    const JsonObject& manifest);

}  // namespace api
