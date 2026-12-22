// uses-cert: stamp-file GOLD 8ED0-5717-688C-98DC
/// @file
/// Publication and reading of a cached check reading.

#include "diag/reading_cell.hpp"

namespace diag {

// uses-cert: stamp GOLD 4E46-8D95-6E1F-DB95
ReadingCell::ReadingCell() noexcept
    : last_(makeReading(Outcome::NotRun, kNotReadDetail))
{
}

// uses-cert: stamp GOLD C912-B0F2-1B22-BA86
void ReadingCell::publish(const Reading& reading)
{
    const std::scoped_lock lock{mutex_};
    last_ = reading;
}

// uses-cert: stamp GOLD FA17-2386-5B2D-D879
Reading ReadingCell::read() const
{
    const std::scoped_lock lock{mutex_};
    return last_;
}

}  // namespace diag
