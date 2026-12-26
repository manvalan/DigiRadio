// uses-cert: stamp-file GOLD D740-941F-EBC2-FD84
/// @file
/// The "button" member of the health card.
#pragma once

#include <atomic>
#include <optional>

#include "boot/health_section.hpp"
#include "button/button_report.hpp"

namespace button {

/// Writes last, what the last touch did, and overflows, the times edges
/// were lost. Nothing until the job is bound.
// uses-cert: stamp GOLD 2F22-33A0-51C1-52AE
class ButtonHealth final : public boot::IHealthSection {
public:
    /// The report must outlive the section; it is built after it.
    void bind(const IButtonReport& report) noexcept;

    /// The name of the member.
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of the report.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    std::atomic<const IButtonReport*> report_{nullptr};
};

}  // namespace button
