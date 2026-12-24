// uses-cert: stamp-file GOLD 438B-7A2F-00FC-1A29
/// @file
/// What U3 is doing, when its owner may be composed later or not at all.
#pragma once

#include "storage/external_flash_identity.hpp"

namespace storage {

/// Idle while U3 has no owner that erases it: an image without a filesystem
/// never does. A filesystem binds itself to be asked from then on.
// uses-cert: stamp GOLD 1E9A-556D-C84D-5954
class LateU3Activity final : public IU3Activity {
public:
    /// Asks this owner, which must outlive the object. Call it before any
    /// task that asks starts.
    // uses-cert: stamp GOLD 7403-70CE-2A21-CE68
    void bind(const IU3Activity& owner) noexcept { owner_ = &owner; }

    // uses-cert: stamp GOLD F6F7-1392-6301-8747
    [[nodiscard]] U3Activity activity() const override
    {
        return owner_ != nullptr ? owner_->activity() : U3Activity::Idle;
    }

private:
    const IU3Activity* owner_{nullptr};
};

}  // namespace storage
