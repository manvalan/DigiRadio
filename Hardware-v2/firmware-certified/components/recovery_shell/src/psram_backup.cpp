// uses-cert: stamp-file GOLD 97C6-52EE-049E-29BF
/// @file
/// A kept file is a block and its digest; without the digest there is none.

#include "recovery_shell/psram_backup.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 90FE-AB1B-20C6-FDAB
void PsramBackup::reserve(std::size_t bytes)
{
    digest_.reset();
    block_.reserve(bytes);
}

// uses-cert: stamp GOLD 07CF-D517-9456-4EC1
std::span<std::byte> PsramBackup::room() const
{
    return block_.bytes();
}

// uses-cert: stamp GOLD A06E-24D8-FC6A-8313
void PsramBackup::keep(const core::Sha256Digest& fileDigest)
{
    digest_ = fileDigest;
}

// uses-cert: stamp GOLD FE07-1847-45B0-CABB
std::optional<recovery::SlotImage> PsramBackup::kept() const
{
    if (!digest_ || block_.bytes().empty()) {
        return std::nullopt;
    }
    return recovery::SlotImage{block_.bytes(), *digest_};
}

// uses-cert: stamp GOLD 3C59-11BB-CEA7-A682
void PsramBackup::discard()
{
    digest_.reset();
    block_.clear();
}

}  // namespace recovery_shell
