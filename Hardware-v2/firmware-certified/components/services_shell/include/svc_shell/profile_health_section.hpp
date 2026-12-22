// uses-cert: stamp-file GOLD D0C8-3306-EC55-A5A0
/// @file
/// Part "profiles" of the health section of the services.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "svc/profile_applier.hpp"
#include "svc/profile_book.hpp"

namespace svc_shell {

/// How the stored profiles and the last apply are doing; from RAM only.
// uses-cert: stamp GOLD 12FA-CE6A-FE77-0D01
class ProfileHealthSection final : public boot::IHealthSection {
public:
    /// The book and the applier must outlive the section.
    ProfileHealthSection(const svc::ProfileBook& book,
                         const svc::ProfileApplier& applier) noexcept;

    /// "profiles".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object with load, write and apply.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const svc::ProfileBook& book_;
    const svc::ProfileApplier& applier_;
};

}  // namespace svc_shell
