// uses-cert: stamp-file GOLD 0D9F-D0BD-8AB6-E5A5
/// @file
/// The journal of the alarms, kept in the key-value store.
#pragma once

#include <expected>

#include "svc/alarm_journal_port.hpp"
#include "svc/key_value_store.hpp"

namespace svc {

/// Journal in RAM, backed by the stored blob. It holds only history: saved
/// bytes that cannot be read give an empty journal, written over by the next
/// record. One task alone uses it.
// uses-cert: stamp GOLD A0F5-06D4-E7E8-0F0C
class AlarmJournalStore final : public IAlarmJournal {
public:
    /// Starts empty. The store must outlive the journal.
    explicit AlarmJournalStore(IKeyValueStore& store);

    /// Takes the saved journal; a missing one is empty. ReadFailed or
    /// Unreadable leave it empty. Never writes.
    [[nodiscard]] std::expected<void, AlarmStoreError> load() override;

    /// The journal in RAM.
    [[nodiscard]] const AlarmJournal& journal() const override;

    /// Keeps the entry in RAM, even when saving it then fails.
    [[nodiscard]] std::expected<void, AlarmStoreError> record(
        const JournalEntry& entry) override;

private:
    IKeyValueStore& store_;
    AlarmJournal journal_;
};

}  // namespace svc
