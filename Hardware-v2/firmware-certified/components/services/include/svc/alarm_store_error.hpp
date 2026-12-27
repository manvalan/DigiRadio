// uses-cert: stamp-file GOLD 4177-3064-2CB5-AD0F
/// @file
/// Why the saved alarms or their journal could not be read or changed.
#pragma once

#include <cstdint>

namespace svc {

/// Why a store of the alarms refused or failed.
enum class AlarmStoreError : std::uint8_t {
    /// The saved value was not read yet.
    NotLoaded,
    /// The table is full.
    Full,
    /// No alarm has that identity.
    NotFound,
    /// The storage could not be read; a later load may succeed.
    ReadFailed,
    /// The saved bytes are damaged or of an unknown version.
    Unreadable,
    /// The change could not be saved.
    PersistFailed,
    /// Only unreadable alarms can be reset.
    NotUnreadable,
    /// The reset was not confirmed.
    NotConfirmed,
};

}  // namespace svc
