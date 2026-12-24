// uses-cert: stamp-file GOLD C466-0BF7-9EEE-B09A
/// @file
/// Reads the running image through its seams.

#include "boot_shell/idf_running_image.hpp"

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

namespace {

/// The names of the descriptor, checked.
// uses-cert: stamp GOLD B9F6-9BFE-11C8-DE38
struct CheckedNames {
    api::ProjectName project;
    api::ImageVersion version;
};

/// The names, unless one breaks its rules.
// uses-cert: stamp GOLD 4962-82CF-1C71-2D81
std::optional<CheckedNames> checked(const EspAppNames& names)
{
    const auto project = api::ProjectName::make(names.project);
    const auto version = api::ImageVersion::make(names.version);
    if (!project || !version) {
        return std::nullopt;
    }
    return CheckedNames{*project, *version};
}

/// The application slot of a partition subtype.
// uses-cert: stamp GOLD 34A9-A7E0-0864-8FBB
std::optional<api::BootSlot> slotOf(std::uint8_t subtype)
{
    if (subtype == kFirstOtaSubtype) {
        return api::BootSlot::Ota0;
    }
    if (subtype == kFirstOtaSubtype + 1) {
        return api::BootSlot::Ota1;
    }
    return std::nullopt;
}

/// Only an image awaiting its first confirm is on trial. One with no OTA
/// record has nothing to roll back; another failed read says nothing.
// uses-cert: stamp GOLD 2F7B-E8F9-49D8-6A1B
std::optional<api::TrialState> trialOf(const EspResult<EspCode>& state)
{
    if (state) {
        return *state == kEspOtaImgPendingVerify ? api::TrialState::Trial
                                                 : api::TrialState::Confirmed;
    }
    if (state.error() == kEspErrNotFound) {
        return api::TrialState::Confirmed;
    }
    return std::nullopt;
}

}  // namespace

std::expected<api::RunningImageView, api::PortFailure>
// uses-cert: stamp GOLD 4CBD-F953-D4E6-9EAC
IdfRunningImage::current() const
{
    const auto names = checked(sources_.release.runningNames());
    const auto slot = slotOf(sources_.ota.runningSubtype());
    const auto trial = trialOf(sources_.state.runningImageState());
    const auto sha256 = digest();
    if (!names || !slot || !trial || !sha256) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return api::RunningImageView{api::BoardModel::DigiRadioV2,
                                 names->project,
                                 names->version,
                                 *sha256,
                                 *slot,
                                 *trial,
                                 sources_.release.runningElfSha256()};
}

// uses-cert: stamp GOLD 9601-A870-6189-D3C0
std::optional<api::ImageDigest> IdfRunningImage::digest() const
{
    const std::scoped_lock lock(mutex_);
    if (!digest_) {
        const auto read = sources_.appended.appendedDigest();
        if (read) {
            digest_.emplace(*read);
        }
    }
    return digest_;
}

}  // namespace boot_shell
