// uses-cert: stamp-file GOLD 4A65-7F72-CF3C-7A45
/// @file
/// Loading and saving of the journal.

#include "svc/alarm_journal_store.hpp"

#include <expected>

#include "svc/alarm_journal_codec.hpp"

namespace svc {

namespace {

/// The error that a failed read stands for.
// uses-cert: stamp GOLD 4805-7CC9-903C-1345
AlarmStoreError journalReadError(StoreError error)
{
    // A value too long for the store never becomes readable by retrying.
    return error == StoreError::TooLarge ? AlarmStoreError::Unreadable
                                         : AlarmStoreError::ReadFailed;
}

}  // namespace

// uses-cert: stamp GOLD 53F9-6060-E7A8-BD00
AlarmJournalStore::AlarmJournalStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 6C1B-8043-9206-9884
std::expected<void, AlarmStoreError> AlarmJournalStore::load()
{
    journal_ = AlarmJournal{};
    const auto stored = store_.read(StoreKey::AlarmJournal);
    if (!stored) {
        return std::unexpected(journalReadError(stored.error()));
    }
    if (!stored->has_value()) {
        return {};
    }
    const auto decoded = AlarmJournalCodec::decode(**stored);
    if (!decoded) {
        return std::unexpected(AlarmStoreError::Unreadable);
    }
    journal_ = *decoded;
    return {};
}

// uses-cert: stamp GOLD E610-D700-153C-30CF
const AlarmJournal& AlarmJournalStore::journal() const { return journal_; }

// uses-cert: stamp GOLD 09FD-9F0D-CEA8-CA33
std::expected<void, AlarmStoreError> AlarmJournalStore::record(
    const JournalEntry& entry)
{
    journal_.record(entry);
    if (!store_.write(StoreKey::AlarmJournal,
                      AlarmJournalCodec::encode(journal_))) {
        return std::unexpected(AlarmStoreError::PersistFailed);
    }
    return {};
}

}  // namespace svc
