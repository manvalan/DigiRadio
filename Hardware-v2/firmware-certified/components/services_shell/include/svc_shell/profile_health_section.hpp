// uses-cert: stamp-file GOLD 3658-B268-2D35-7E19
/// @file
/// Part "profiles" of the health section of the services.
#pragma once

#include <optional>
#include <string>

#include "boot/health_section.hpp"
#include "svc/profile_applier.hpp"
#include "svc/profile_book.hpp"

namespace svc_shell {

/// How the stored profiles and the last apply are doing; from RAM only.
// uses-cert: stamp GOLD 3ABF-3BE6-C262-7BE1
class ProfileHealthSection final : public boot::IHealthSection {
public:
    /// The book and the applier must outlive the section.
    ProfileHealthSection(const svc::ProfileBook& book,
                         const svc::ProfileApplier& applier) noexcept;

    /// "profiles".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object with load, write and apply.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::ProfileBook& book_;
    const svc::ProfileApplier& applier_;
};

}  // namespace svc_shell
