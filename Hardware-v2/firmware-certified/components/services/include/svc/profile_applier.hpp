// uses-cert: stamp-file GOLD DA77-DC30-0A5D-BAEF
/// @file
/// The profile of a source, applied when the source changes.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "svc/audio_source.hpp"
#include "svc/profile_book.hpp"
#include "svc/sound_profile_sink.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// How the last apply towards the DSP went.
enum class ProfileApply : std::uint8_t { None, Applied, Failed };

/// Takes the profile of a source from the book and gives it to the DSP.
// uses-cert: stamp GOLD 2B70-02FE-463F-E93E
class ProfileApplier final : public ISourceProfile {
public:
    /// The book and the sink must outlive this.
    ProfileApplier(const ProfileBook& book, ISoundProfileSink& sink);

    /// Applies the profile of the source; the beep has none and succeeds
    /// without writing.
    [[nodiscard]] std::expected<void, SourceError> apply(
        AudioSource source) override;

    /// The last outcome; safe to read from any task.
    [[nodiscard]] ProfileApply lastApply() const noexcept;

private:
    const ProfileBook& book_;
    ISoundProfileSink& sink_;
    std::atomic<ProfileApply> last_{ProfileApply::None};
};

}  // namespace svc
