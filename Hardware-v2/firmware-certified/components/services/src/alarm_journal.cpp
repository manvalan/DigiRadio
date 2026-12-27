// uses-cert: stamp-file GOLD D11E-AE67-76FA-E623
/// @file
/// Places of the journal.

#include "svc/alarm_journal.hpp"

#include <cstddef>
#include <optional>

namespace svc {

namespace {

/// Whether a place is better to reuse than another: empty before held,
/// older before newer.
// uses-cert: stamp GOLD 950F-256B-4BEE-E220
bool isStaler(const std::optional<JournalEntry>& place,
              const std::optional<JournalEntry>& other) noexcept
{
    if (!place || !other) {
        return !place && other;
    }
    return place->minute < other->minute;
}

}  // namespace

// uses-cert: stamp GOLD 0DB7-14B7-B86A-DCA7
void AlarmJournal::record(const JournalEntry& entry) noexcept
{
    entries_[placeFor(entry.id)] = entry;
}

// uses-cert: stamp GOLD CEBE-C5B5-1101-E87C
JournalSeen AlarmJournal::seen(AlarmId id, LocalMinute minute) const noexcept
{
    const auto& entry = entries_[placeFor(id)];
    const bool same = entry && entry->id == id && entry->minute == minute;
    return same ? JournalSeen::Yes : JournalSeen::No;
}

// uses-cert: stamp GOLD 0D77-D799-1D3C-B307
std::optional<JournalEntry> AlarmJournal::latest() const noexcept
{
    std::optional<JournalEntry> newest;
    for (const auto& entry : entries_) {
        if (entry && (!newest || newest->minute < entry->minute)) {
            newest.emplace(*entry);
        }
    }
    return newest;
}

// uses-cert: stamp GOLD 26B5-0FEE-E69F-D582
const AlarmJournal::Entries& AlarmJournal::entries() const noexcept
{
    return entries_;
}

// uses-cert: stamp GOLD 842B-26F0-0538-310C
std::size_t AlarmJournal::placeFor(AlarmId id) const noexcept
{
    std::size_t stalest = 0;
    for (std::size_t index = 0; index < entries_.size(); ++index) {
        if (entries_[index] && entries_[index]->id == id) {
            return index;
        }
        if (isStaler(entries_[index], entries_[stalest])) {
            stalest = index;
        }
    }
    return stalest;
}

}  // namespace svc
