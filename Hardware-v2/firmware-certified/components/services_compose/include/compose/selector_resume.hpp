// uses-cert: stamp-file GOLD 27A8-7835-5F60-42A0
/// @file
/// The source selection as the restore asks for it.
#pragma once

#include <expected>

#include "svc/playback_view.hpp"
#include "svc/source_resume.hpp"
#include "svc/source_selector.hpp"

namespace compose {

/// Puts the selector behind the port of the restore.
// uses-cert: stamp GOLD 795F-42B7-077C-F1CF
class SelectorResume final : public svc::ISourceResume {
public:
    /// Both must outlive this.
    SelectorResume(svc::SourceSelector& selector,
                   const svc::IPlaybackView& view) noexcept;

    /// Syncs the selector when it is on the remembered source. When it is
    /// not, writes nothing: the select that follows writes volume and
    /// route, and the source the selector was born with is never heard.
    [[nodiscard]] std::expected<void, svc::SourceResumeError> sync()
        override;

    /// Selects the source; only Unavailable stays apart from a failure.
    [[nodiscard]] std::expected<void, svc::SourceResumeError> select(
        svc::AudioSource source) override;

    /// The radio band selected last.
    [[nodiscard]] svc::AudioSource lastRadio() const override;

private:
    svc::SourceSelector& selector_;
    const svc::IPlaybackView& view_;
};

}  // namespace compose
