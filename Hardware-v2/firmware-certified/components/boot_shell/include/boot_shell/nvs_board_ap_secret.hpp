// uses-cert: stamp-file GOLD BF9C-FBD5-5902-97CC
/// @file
/// The access point passphrase of the board, kept in NVS.
#pragma once

#include <expected>

#include "boot/board_ap_secret.hpp"
#include "boot_shell/nvs_blob_store.hpp"

namespace boot_shell {

/// Keeps the passphrase as a blob of its own namespace.
// uses-cert: stamp GOLD 0489-5FB3-DDA3-0511
class NvsBoardApSecret final : public boot::IBoardApSecret,
                               public boot::IBoardApSecretSink {
public:
    /// Works on the blobs of kBoardApNamespace, which must outlive it.
    explicit NvsBoardApSecret(NvsBlobStore& blobs) noexcept;

    /// The stored passphrase, or the reason why there is none to use.
    [[nodiscard]] std::expected<boot::BoardApPassphrase, boot::ApSecretError>
    read() const override;

    /// Stores the passphrase and makes it durable.
    [[nodiscard]] std::expected<void, boot::ApSecretError> save(
        const boot::BoardApPassphrase& passphrase) override;

    /// Removes the passphrase.
    [[nodiscard]] std::expected<void, boot::ApSecretError> erase() override;

private:
    NvsBlobStore& blobs_;
};

}  // namespace boot_shell
