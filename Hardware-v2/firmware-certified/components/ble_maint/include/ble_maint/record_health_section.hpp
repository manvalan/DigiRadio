// uses-cert: stamp-file GOLD B461-1938-5442-B220
/// @file
/// Health member of the password record: it tells a record written by a newer
/// firmware apart from the states of the BLE.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "ble_maint/password_store.hpp"
#include "boot/health_section.hpp"

namespace ble_maint {

/// What the last load of the record found, written by the BLE task and read
/// by the HTTP task. The member is "newer_record" or null.
// uses-cert: stamp GOLD F280-FD3D-6203-ED0A
class RecordHealthSection final : public boot::IHealthSection {
public:
    /// Knows of nothing wrong.
    RecordHealthSection() noexcept = default;

    /// Takes note of a load. A read failure says nothing about the record,
    /// so it changes nothing.
    void note(const std::expected<std::optional<PasswordRecord>, StoreError>&
                  loaded) noexcept;

    /// The name of the member.
    [[nodiscard]] boot::SectionName name() const override;

    /// The value of the member.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    std::atomic<bool> newer_{false};
};

}  // namespace ble_maint
