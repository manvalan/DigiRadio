// uses-cert: stamp-file GOLD 2091-6BE6-64CE-BD0E
/// @file
/// Part "playback" of the "services" health section.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "svc/playback_view.hpp"
#include "svc/resume_status.hpp"

namespace compose {

/// Last load, last write and stage of the restore.
// uses-cert: stamp GOLD DB70-43B4-C1D1-1952
class PlaybackHealth final : public boot::IHealthSection {
public:
    /// Both must outlive the part and answer from any task: the locked
    /// memory and the resume job.
    PlaybackHealth(const svc::IPlaybackView& view,
                   const svc::IResumeStatus& resume) noexcept;

    /// "playback".
    [[nodiscard]] std::string_view name() const override;

    /// The three words.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::IPlaybackView& view_;
    const svc::IResumeStatus& resume_;
};

}  // namespace compose
