// uses-cert: stamp-file GOLD 322D-A25B-AA18-E266
/// @file
/// What U3 is doing, when its owner may be composed later or not at all.
#pragma once

#include "storage/external_flash_identity.hpp"

namespace storage {

/// Idle while U3 has no owner that erases it: an image without a filesystem
/// never does. A filesystem binds itself to be asked from then on.
// uses-cert: stamp GOLD 5356-BDB2-1DCF-62A5
class LateU3Activity final : public IU3Activity {
public:
    /// Asks this owner, which must outlive the object. Call it before any
    /// task that asks starts.
    // uses-cert: stamp GOLD 31DF-FE34-8F96-4FBB
    void bind(const IU3Activity& owner) noexcept { owner_ = &owner; }

    // uses-cert: stamp GOLD 6D57-9559-3C0A-AA29
    [[nodiscard]] U3Activity activity() const override
    {
        return owner_ != nullptr ? owner_->activity() : U3Activity::Idle;
    }

private:
    const IU3Activity* owner_{nullptr};
};

}  // namespace storage
