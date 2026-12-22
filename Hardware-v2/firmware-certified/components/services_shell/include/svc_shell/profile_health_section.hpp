// uses-cert: stamp-file GOLD 0741-3276-B9E3-C5D8
/// @file
/// Part "profiles" of the health section of the services.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "svc/profile_applier.hpp"
#include "svc/profile_book.hpp"

namespace svc_shell {

/// How the stored profiles and the last apply are doing; from RAM only.
// uses-cert: stamp GOLD BE7B-C417-1D03-8E65
class ProfileHealthSection final : public boot::IHealthSection {
public:
    /// The book and the applier must outlive the section.
    ProfileHealthSection(const svc::ProfileBook& book,
                         const svc::ProfileApplier& applier) noexcept;

    /// "profiles".
    [[nodiscard]] std::string_view name() const override;

    /// The object with load, write and apply.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::ProfileBook& book_;
    const svc::ProfileApplier& applier_;
};

}  // namespace svc_shell
