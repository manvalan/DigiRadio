// uses-cert: stamp-file GOLD D278-E980-2EFF-FE36
/// @file
/// Publication and reading of a cached check reading.

#include "diag/reading_cell.hpp"

namespace diag {

// uses-cert: stamp GOLD F67E-2C23-D8A8-6C5C
ReadingCell::ReadingCell() noexcept
    : last_(makeReading(Outcome::NotRun, kNotReadDetail))
{
}

// uses-cert: stamp GOLD 3F51-7661-A3FB-DCC2
void ReadingCell::publish(const Reading& reading)
{
    const std::scoped_lock lock{mutex_};
    last_ = reading;
}

// uses-cert: stamp GOLD F905-A26E-B7B4-7C65
Reading ReadingCell::read() const
{
    const std::scoped_lock lock{mutex_};
    return last_;
}

}  // namespace diag
