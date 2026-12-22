// uses-cert: stamp-file GOLD BE99-6188-57F1-E8A4
/// @file
/// Part "playback" of the "services" health section.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "svc/playback_view.hpp"
#include "svc/resume_status.hpp"

namespace compose {

/// Last load, last write and stage of the restore.
// uses-cert: stamp GOLD B4E7-59F8-DA2A-8635
class PlaybackHealth final : public boot::IHealthSection {
public:
    /// Both must outlive the part and answer from any task: the locked
    /// memory and the resume job.
    PlaybackHealth(const svc::IPlaybackView& view,
                   const svc::IResumeStatus& resume) noexcept;

    /// "playback".
    [[nodiscard]] boot::SectionName name() const override;

    /// The three words.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const svc::IPlaybackView& view_;
    const svc::IResumeStatus& resume_;
};

}  // namespace compose
