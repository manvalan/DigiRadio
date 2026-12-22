// uses-cert: stamp-file GOLD 21C2-3EBB-CBBD-8DD2
/// @file
/// Hand-over of the format request under a lock.
#include "storage/format_slot.hpp"

namespace storage {

// uses-cert: stamp GOLD 58AB-2EA0-7C06-46D5
std::expected<void, FsRequestError> FormatSlot::put(
    const platform::ExplicitCommand& command)
{
    const std::lock_guard hold{lock_};
    if (busy_ != FormatActivity::Idle) {
        return std::unexpected{FsRequestError::AlreadyRunning};
    }
    pending_.emplace(command);
    busy_ = FormatActivity::Requested;
    return {};
}

// uses-cert: stamp GOLD 3C0A-7A0B-26AC-3D6C
std::optional<platform::ExplicitCommand> FormatSlot::waiting() const
{
    const std::lock_guard hold{lock_};
    return pending_;
}

// uses-cert: stamp GOLD 8662-0EA8-B107-D00A
void FormatSlot::begin()
{
    const std::lock_guard hold{lock_};
    pending_.reset();
    busy_ = FormatActivity::Running;
}

// uses-cert: stamp GOLD 4A27-B3BE-6134-3147
void FormatSlot::done()
{
    const std::lock_guard hold{lock_};
    busy_ = FormatActivity::Idle;
}

// uses-cert: stamp GOLD CD8A-152D-4C76-097C
FormatActivity FormatSlot::activity() const
{
    const std::lock_guard hold{lock_};
    return busy_;
}

}  // namespace storage
