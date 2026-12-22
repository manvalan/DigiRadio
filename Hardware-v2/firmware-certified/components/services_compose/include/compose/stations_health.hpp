// uses-cert: stamp-file GOLD 3329-FB3F-F9C6-0E0D
/// @file
/// Part "stations" of the "services" health section.
#pragma once

#include <optional>
#include <string>

#include "boot/health_section.hpp"
#include "compose/station_load_watch.hpp"
#include "svc/migration_status_port.hpp"
#include "svc/station_store_port.hpp"

namespace compose {

/// Condition of the list, number of stations and what the migration did.
// uses-cert: stamp GOLD 9653-7CAE-3CAD-2B14
class StationsHealth final : public boot::IHealthSection {
public:
    /// All must outlive the part.
    StationsHealth(const svc::IStationStore& stations,
                   const svc::IMigrationStatus& migration,
                   const StationLoadWatch& watch) noexcept;

    /// "stations".
    [[nodiscard]] boot::SectionName name() const override;

    /// The list is read only once the watch says it is settled.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::IStationStore& stations_;
    const svc::IMigrationStatus& migration_;
    const StationLoadWatch& watch_;
};

}  // namespace compose
