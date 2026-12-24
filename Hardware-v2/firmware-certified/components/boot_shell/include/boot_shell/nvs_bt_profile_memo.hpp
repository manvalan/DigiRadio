// uses-cert: stamp-file GOLD 2817-F93C-2A81-793E
/// @file
/// The PROFILE to put back on the BT1058, stored in NVS.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "boot_shell/nvs_blob_store.hpp"
#include "bt1058/bt_profile_memo.hpp"

namespace boot_shell {

/// NVS key of the value PROFILE had before the firmware wrote it.
constexpr char kBtProfilePrevKey[] = "profile_prev";
/// The memo over a blob store of the namespace kBluetoothNamespace. The
/// first value stored is never written over.
// uses-cert: stamp GOLD 2668-6E9B-EC0B-9F95
class NvsBtProfileMemo final : public bt1058::IBtProfileMemo {
public:
    /// Works on the store, which must outlive the memo.
    // uses-cert: stamp GOLD F20C-24C1-1077-D430
    explicit NvsBtProfileMemo(NvsBlobStore& blobs) noexcept : blobs_{blobs} {}

    /// Stores the value when the key holds none.
    [[nodiscard]] std::expected<void, bt1058::BtMemoError> keep(
        std::string_view value) override;

    /// The stored value, or empty.
    [[nodiscard]] std::string kept() const override;

private:
    NvsBlobStore& blobs_;
};

}  // namespace boot_shell
