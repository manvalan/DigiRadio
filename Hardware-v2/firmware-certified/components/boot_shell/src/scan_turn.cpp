// uses-cert: stamp-file GOLD 38AD-9007-15DD-2410
/// @file
/// Numbering of the turns and matching of the ends of scan to them.

#include "boot_shell/scan_turn.hpp"

#include <utility>

namespace boot_shell {

// uses-cert: stamp GOLD 6C0E-96F9-B6B9-227F
std::optional<TurnNumber> ScanTurn::tryTake()
{
    if (!free_.try_acquire()) {
        return std::nullopt;
    }
    open();
    return number();
}

// uses-cert: stamp GOLD F2D6-2041-ACDC-4651
void ScanTurn::open()
{
    const std::lock_guard lock(mutex_);
    current_ = TurnNumber{std::to_underlying(current_) + 1};
    end_ = ScanProgress::Running;
    dropped_ = false;
}

// uses-cert: stamp GOLD CB35-E614-BDDB-D3D9
TurnNumber ScanTurn::number() const
{
    const std::lock_guard lock(mutex_);
    return current_;
}

// uses-cert: stamp GOLD 2F6D-B791-977B-2982
void ScanTurn::release()
{
    free_.release();
}

// uses-cert: stamp GOLD 5C9E-5472-E179-C74C
void ScanTurn::announceEnd(ScanProgress end)
{
    const std::lock_guard lock(mutex_);
    if (owed_) {
        owed_ = false;
        dropped_ = true;
        return;
    }
    end_ = end;
}

// uses-cert: stamp GOLD 84E5-1A0D-E781-BD63
ScanProgress ScanTurn::progress(TurnNumber turn) const
{
    const std::lock_guard lock(mutex_);
    return turn == current_ ? end_ : ScanProgress::Running;
}

// uses-cert: stamp GOLD FA89-E25D-244E-A823
void ScanTurn::oweEnd()
{
    const std::lock_guard lock(mutex_);
    owed_ = !dropped_;
}

}  // namespace boot_shell
