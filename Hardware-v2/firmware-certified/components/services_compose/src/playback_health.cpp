// uses-cert: stamp-file GOLD 86CC-26ED-7CC5-022E
/// @file
/// JSON of the playback memory and of the restore.

#include "compose/playback_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 6362-DF2F-50BB-F3D7
PlaybackHealth::PlaybackHealth(const svc::IPlaybackView& view,
                               const svc::IResumeStatus& resume) noexcept
    : view_(view), resume_(resume)
{
}

// uses-cert: stamp GOLD DEB7-F967-AC98-C8A0
boot::SectionName PlaybackHealth::name() const
{
    return boot::SectionName::fixed(kPlaybackPartName);
}

// uses-cert: stamp GOLD 259F-66F4-7B7E-5FE9
std::optional<std::string> PlaybackHealth::renderValue() const
{
    const svc::PlaybackStatus status = view_.status();
    boot::JsonObjectBuilder json;
    json.addText(kLoadField, wordOf(kLoadWords, status.load));
    json.addText(kWriteField, wordOf(kWriteWords, status.write));
    json.addText(kResumeField, wordOf(kResumeWords, resume_.stage()));
    return json.str();
}

}  // namespace compose
