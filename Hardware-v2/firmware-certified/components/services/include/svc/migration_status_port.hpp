// uses-cert: stamp-file GOLD 4B83-971B-43AC-B38D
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
// uses-cert: stamp GOLD E239-89FC-21BB-3D43
struct LegacyImportReport {
    /// What the last load() did.
    LegacyMigration outcome;
    /// Legacy stations the rules of this firmware refused.
    std::uint8_t skipped;
};

/// Read-only view of the migration.
// uses-cert: stamp GOLD 229C-F3E9-C743-9CA8
class IMigrationStatus {
public:
    /// Lets the concrete migration release its resources.
    virtual ~IMigrationStatus() = default;

    /// The outcome and the number of skipped stations.
    [[nodiscard]] virtual LegacyImportReport report() const = 0;
};

}  // namespace svc
