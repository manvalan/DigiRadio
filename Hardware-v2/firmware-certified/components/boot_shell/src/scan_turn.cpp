// uses-cert: stamp-file GOLD 38AD-9007-15DD-2410
/// @file
/// Numbering of the turns and matching of the ends of scan to them.

#include "boot_shell/scan_turn.hpp"

#include <utility>

namespace boot_shell {

// uses-cert: stamp GOLD A441-CE61-9BE2-DD41
std::optional<TurnNumber> ScanTurn::tryTake()
{
    if (!free_.try_acquire()) {
        return std::nullopt;
    }
    open();
    return number();
}

// uses-cert: stamp GOLD 7EDD-AD28-1BDE-B890
void ScanTurn::open()
{
    const std::lock_guard lock(mutex_);
    current_ = TurnNumber{std::to_underlying(current_) + 1};
    end_ = ScanProgress::Running;
    dropped_ = false;
}

// uses-cert: stamp GOLD 868C-06F7-C067-0D9F
TurnNumber ScanTurn::number() const
{
    const std::lock_guard lock(mutex_);
    return current_;
}

// uses-cert: stamp GOLD 47D3-29C8-DC83-F3CA
void ScanTurn::release()
{
    free_.release();
}

// uses-cert: stamp GOLD 867F-24A7-16CE-57EC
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

// uses-cert: stamp GOLD 1D50-B8D1-BE80-99A5
ScanProgress ScanTurn::progress(TurnNumber turn) const
{
    const std::lock_guard lock(mutex_);
    return turn == current_ ? end_ : ScanProgress::Running;
}

// uses-cert: stamp GOLD BD7F-0417-75C6-E57C
void ScanTurn::oweEnd()
{
    const std::lock_guard lock(mutex_);
    owed_ = !dropped_;
}

}  // namespace boot_shell
