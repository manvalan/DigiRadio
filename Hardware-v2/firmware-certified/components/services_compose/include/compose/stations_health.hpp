// uses-cert: stamp-file GOLD E869-1C5C-EA65-7C0D
/// @file
/// Part "stations" of the "services" health section.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "compose/station_load_watch.hpp"
#include "svc/migration_status_port.hpp"
#include "svc/station_store_port.hpp"

namespace compose {

/// Condition of the list, number of stations and what the migration did.
// uses-cert: stamp GOLD A72B-B93D-667B-0BA9
class StationsHealth final : public boot::IHealthSection {
public:
    /// All must outlive the part.
    StationsHealth(const svc::IStationStore& stations,
                   const svc::IMigrationStatus& migration,
                   const StationLoadWatch& watch) noexcept;

    /// "stations".
    [[nodiscard]] boot::SectionName name() const override;

    /// The list is read only once the watch says it is settled.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const svc::IStationStore& stations_;
    const svc::IMigrationStatus& migration_;
    const StationLoadWatch& watch_;
};

}  // namespace compose
