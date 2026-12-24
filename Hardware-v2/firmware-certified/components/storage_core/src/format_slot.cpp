// uses-cert: stamp-file GOLD EEB8-45F7-24E1-45CC
/// @file
/// Hand-over of the format request under a lock.
#include "storage/format_slot.hpp"

namespace storage {

// uses-cert: stamp GOLD C068-79E7-262B-DBD9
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

// uses-cert: stamp GOLD D455-C540-8F45-46F6
std::optional<platform::ExplicitCommand> FormatSlot::waiting() const
{
    const std::lock_guard hold{lock_};
    return pending_;
}

// uses-cert: stamp GOLD 9501-1147-6F27-12E4
void FormatSlot::begin()
{
    const std::lock_guard hold{lock_};
    pending_.reset();
    busy_ = FormatActivity::Running;
}

// uses-cert: stamp GOLD 5C5E-FCF8-8CE5-E34D
void FormatSlot::done()
{
    const std::lock_guard hold{lock_};
    busy_ = FormatActivity::Idle;
}

// uses-cert: stamp GOLD 58A3-8F91-78B3-E365
FormatActivity FormatSlot::activity() const
{
    const std::lock_guard hold{lock_};
    return busy_;
}

}  // namespace storage
