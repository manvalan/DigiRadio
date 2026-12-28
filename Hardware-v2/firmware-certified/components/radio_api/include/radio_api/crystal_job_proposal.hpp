// uses-cert: stamp-file GOLD E17F-4D13-03FD-B6AB
/// @file
/// Whether the crystal values asked are those the last job proposed.
#pragma once

#include "radio/calibration_command.hpp"
#include "radio/crystal_box.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/scan_ports.hpp"

namespace radio_api {

/// Confirms values asked against a proposal of the crystal job.
// uses-cert: stamp GOLD F423-8F7B-92BD-F8F1
class ICrystalJobProposal {
public:
    /// Lets the concrete check release its resources.
    virtual ~ICrystalJobProposal() = default;

    /// True when all three values are given and are those of a complete
    /// job of this boot, measured on the values still in use.
    [[nodiscard]] virtual bool confirms(
        const radio::command::ApplyCrystal& asked) const = 0;
};

/// What the job left, all safe to read from any task.
// uses-cert: stamp GOLD A763-5417-64D3-07F5
struct CrystalJobSources {
    /// The published scan data.
    const radio::IScanSource& scans;
    /// The values in use.
    const radio::CrystalSettings& settings;
    /// What the job found.
    const radio::CrystalBox& findings;
};

/// The check over the published data. The findings live in RAM, so a
/// restart of the board forgets them.
// uses-cert: stamp GOLD F334-9F30-26E4-CFC3
class CrystalJobProposal final : public ICrystalJobProposal {
public:
    /// Over the sources, which must outlive the check.
    // uses-cert: stamp GOLD FB9D-956C-3F56-1B86
    explicit CrystalJobProposal(const CrystalJobSources& sources) noexcept
        : sources_(sources)
    {
    }

    /// See the interface.
    [[nodiscard]] bool confirms(
        const radio::command::ApplyCrystal& asked) const override;

private:
    CrystalJobSources sources_;
};

}  // namespace radio_api
