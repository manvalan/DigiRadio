// uses-cert: stamp-file GOLD 90D2-FF26-B1CE-AD77
/// @file
/// What happened to the legacy station list, for the parts that show it.
#pragma once

#include <cstdint>

namespace svc {

/// Outcome of the migration of the legacy stations.
enum class LegacyMigration : std::uint8_t {
    /// load() was not called yet.
    NotRun,
    /// The list of this firmware exists: the legacy one is not read.
    NotNeeded,
    /// The legacy firmware saved no list.
    NothingToImport,
    /// The legacy list was saved as the list of this firmware.
    Imported,
    /// The legacy text is not a list: nothing was imported.
    Broken,
    /// A read or a write failed: the next load tries again.
    Retry,
};

/// What to show of the migration.
// uses-cert: stamp GOLD 481B-B732-E651-0DEE
struct LegacyImportReport {
    /// What the last load() did.
    LegacyMigration outcome;
    /// Legacy stations the rules of this firmware refused.
    std::uint8_t skipped;
};

/// Read-only view of the migration.
// uses-cert: stamp GOLD 68B8-0D52-57DC-4736
class IMigrationStatus {
public:
    /// Lets the concrete migration release its resources.
    virtual ~IMigrationStatus() = default;

    /// The outcome and the number of skipped stations.
    [[nodiscard]] virtual LegacyImportReport report() const = 0;
};

}  // namespace svc
