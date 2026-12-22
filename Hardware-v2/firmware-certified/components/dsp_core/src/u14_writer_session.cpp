// uses-cert: stamp-file GOLD 3FA4-CE91-144A-FD47
/// @file
/// Putting the writer program into the DSP.

#include "dsp/u14_writer_session.hpp"

namespace dsp {

// uses-cert: stamp GOLD 89B6-9072-4DF8-CD2B
std::expected<void, DspError> U14WriterSession::open()
{
    return boot_.enterSpiMode().and_then(
        [this] { return loader_.load(writer_, ImagePatch{}); });
}

}  // namespace dsp
