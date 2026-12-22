// uses-cert: stamp-file GOLD 95C9-1717-9FD7-B339
/// @file
/// Mapping of the selector to the port of the restore.

#include "compose/selector_resume.hpp"

namespace compose {

namespace {

/// The selection's answer in the words of the restore.
// uses-cert: stamp GOLD 8B02-91DB-4258-A50D
std::expected<void, svc::SourceResumeError> resumeAnswer(
    const std::expected<void, svc::SourceError>& answer)
{
    if (answer) {
        return {};
    }
    return std::unexpected(answer.error() == svc::SourceError::Unavailable
                               ? svc::SourceResumeError::Unavailable
                               : svc::SourceResumeError::Failed);
}

}  // namespace

// uses-cert: stamp GOLD 84B8-4B97-E626-4B29
SelectorResume::SelectorResume(svc::SourceSelector& selector,
                               const svc::IPlaybackView& view) noexcept
    : selector_(selector), view_(view)
{
}

// uses-cert: stamp GOLD E8B6-BAFB-EAE9-A37F
std::expected<void, svc::SourceResumeError> SelectorResume::sync()
{
    if (view_.current().source() != selector_.current()) {
        return {};
    }
    return resumeAnswer(selector_.sync());
}

// uses-cert: stamp GOLD 33AE-4B81-39B0-D8A6
std::expected<void, svc::SourceResumeError> SelectorResume::select(
    svc::AudioSource source)
{
    return resumeAnswer(selector_.select(source));
}

// uses-cert: stamp GOLD CD5D-DEB7-0FAF-C01E
svc::AudioSource SelectorResume::lastRadio() const
{
    return selector_.lastRadio();
}

}  // namespace compose
