// uses-cert: stamp-file GOLD A4F4-39C6-3EC1-8FF8
/// @file
/// ESP-IDF reader of the rolled back image.
#pragma once

#include "boot/rollback_note.hpp"

namespace boot_shell {

/// Asks ESP-IDF for the last invalid or aborted OTA slot and reads the
/// digest of its app descriptor. Compiled for the target only; reads only.
// uses-cert: stamp GOLD 606E-865A-2592-D6E5
class IdfRolledBackImage final : public boot::IRolledBackImage {
public:
    /// The digest, or nothing when no slot was rolled back from or its
    /// descriptor cannot be read.
    [[nodiscard]] std::optional<core::Sha256Digest> rolledBack()
        const override;
};

}  // namespace boot_shell
