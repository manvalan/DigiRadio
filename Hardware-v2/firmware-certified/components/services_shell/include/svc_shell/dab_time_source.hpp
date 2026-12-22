// uses-cert: stamp-file GOLD BAFF-9646-F562-42F9
/// @file
/// Source of the time of the DAB multiplex.
#pragma once

#include <optional>

#include "radio/dab_time_source.hpp"
#include "svc/time_ports.hpp"

namespace svc_shell {

/// Turns the last reading of the radio into a sample of the time.
// uses-cert: stamp GOLD E1E7-649B-D5B0-DAFB
class DabTimeSource final : public svc::ITimeSource {
public:
    /// The radio port must outlive the source.
    explicit DabTimeSource(const radio::IDabTimeSource& radio);

    [[nodiscard]] std::optional<svc::TimeSample> latest() const override;

private:
    const radio::IDabTimeSource& radio_;
};

}  // namespace svc_shell
