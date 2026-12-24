// uses-cert: stamp-file GOLD 19D4-1F04-4739-4876
/// @file
/// Mapping of the selector to the port of the restore.

#include "compose/selector_resume.hpp"

namespace compose {

namespace {

/// The selection's answer in the words of the restore.
// uses-cert: stamp GOLD 658E-39F9-4332-CA2C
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

// uses-cert: stamp GOLD 6167-2F6D-B8A6-8555
SelectorResume::SelectorResume(svc::SourceSelector& selector,
                               const svc::IPlaybackView& view) noexcept
    : selector_(selector), view_(view)
{
}

// uses-cert: stamp GOLD A337-9B14-A038-64A1
std::expected<void, svc::SourceResumeError> SelectorResume::sync()
{
    if (view_.current().source() != selector_.current()) {
        return {};
    }
    return resumeAnswer(selector_.sync());
}

// uses-cert: stamp GOLD DFDF-A014-C1E9-179D
std::expected<void, svc::SourceResumeError> SelectorResume::select(
    svc::AudioSource source)
{
    return resumeAnswer(selector_.select(source));
}

// uses-cert: stamp GOLD 3CF1-98C2-649F-F93A
svc::AudioSource SelectorResume::lastRadio() const
{
    return selector_.lastRadio();
}

}  // namespace compose
