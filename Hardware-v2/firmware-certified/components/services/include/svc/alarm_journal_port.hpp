// uses-cert: stamp-file GOLD 3E09-C86C-E193-666E
/// @file
/// Port to the saved journal of the alarms.
#pragma once

#include <expected>

#include "svc/alarm_journal.hpp"
#include "svc/alarm_store_error.hpp"

namespace svc {

/// The journal that lasts across restarts.
// uses-cert: stamp GOLD EAD8-5FAD-7B1C-F342
class IAlarmJournal {
public:
    /// Lets the concrete journal release its resources.
    virtual ~IAlarmJournal() = default;

    /// Takes the saved journal; on error the journal is empty.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> load() = 0;

    /// The journal as it is now.
    [[nodiscard]] virtual const AlarmJournal& journal() const = 0;

    /// Keeps the entry, then saves the journal.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> record(
        const JournalEntry& entry) = 0;
};

}  // namespace svc
