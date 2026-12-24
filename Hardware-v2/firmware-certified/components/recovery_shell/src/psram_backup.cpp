// uses-cert: stamp-file GOLD 8A4A-0126-0B35-F2D2
/// @file
/// A kept file is a block and its digest; without the digest there is none.

#include "recovery_shell/psram_backup.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD B73F-BAB1-3FBC-654D
void PsramBackup::reserve(std::size_t bytes)
{
    digest_.reset();
    block_.reserve(bytes);
}

// uses-cert: stamp GOLD 981D-76E3-D709-87C2
std::span<std::byte> PsramBackup::room() const
{
    return block_.bytes();
}

// uses-cert: stamp GOLD 5599-A821-02FC-0B27
void PsramBackup::keep(const core::Sha256Digest& fileDigest)
{
    digest_ = fileDigest;
}

// uses-cert: stamp GOLD 00A0-7C67-D4D2-9331
std::optional<recovery::SlotImage> PsramBackup::kept() const
{
    if (!digest_ || block_.bytes().empty()) {
        return std::nullopt;
    }
    return recovery::SlotImage{block_.bytes(), *digest_};
}

// uses-cert: stamp GOLD 0387-B4A0-2A85-E1D4
void PsramBackup::discard()
{
    digest_.reset();
    block_.clear();
}

}  // namespace recovery_shell
