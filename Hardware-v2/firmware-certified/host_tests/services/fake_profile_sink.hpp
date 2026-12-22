// uses-cert: stamp-file GOLD 1ABB-AF33-2DC2-5FDB
/// @file
/// Fake of the port that writes a profile to the DSP.
#pragma once

#include <expected>
#include <functional>
#include <vector>

#include "core/sound_profile.hpp"
#include "svc/sound_profile_sink.hpp"

namespace svc_test {

/// One profile the sink was asked to write.
// uses-cert: stamp GOLD E7ED-2ABB-9C44-7BC2
struct SinkCall {
    /// For which source.
    svc::ProfiledSource source;
    /// Which profile.
    core::SoundProfile profile;

    /// Same call.
    [[nodiscard]] bool operator==(const SinkCall&) const = default;
};

/// Sink that records each call and answers as told.
// uses-cert: stamp GOLD 66BD-DC88-EADC-13CC
class FakeProfileSink final : public svc::ISoundProfileSink {
public:
    /// Records the call; answers the queued error first, if any.
    // uses-cert: stamp GOLD 47D5-0D34-4FE7-D157
    std::expected<void, svc::SinkError> apply(
        svc::ProfiledSource source,
        const core::SoundProfile& profile) override
    {
        calls.push_back({source, profile});
        if (during) {
            during();
        }
        if (failOnce) {
            const svc::SinkError error = *failOnce;
            failOnce.reset();
            return std::unexpected(error);
        }
        return {};
    }

    /// The calls received, in order.
    std::vector<SinkCall> calls;
    /// The error of the next call only.
    std::optional<svc::SinkError> failOnce;
    /// Run inside each call.
    std::function<void()> during;
};

}  // namespace svc_test
