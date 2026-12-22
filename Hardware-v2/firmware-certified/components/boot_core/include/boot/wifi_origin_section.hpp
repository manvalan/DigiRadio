// uses-cert: stamp-file GOLD CA5F-AE70-84B0-00CF
/// @file
/// The "wifi_origin" member of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "boot/wifi_status.hpp"

namespace boot {

/// Tells which store of credentials the station uses, read from the cell the
/// Wi-Fi task writes; the cell must outlive the section.
// uses-cert: stamp GOLD 9254-C916-D44C-808A
class WifiOriginSection final : public IHealthSection {
public:
    /// Reads the cell it is given.
    explicit WifiOriginSection(const WifiStatusCell& status) noexcept;

    /// The member name, "wifi_origin".
    [[nodiscard]] SectionName name() const override;

    /// The text "prod" or "safe".
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const WifiStatusCell& status_;
};

}  // namespace boot
