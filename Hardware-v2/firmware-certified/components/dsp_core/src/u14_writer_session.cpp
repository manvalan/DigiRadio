// uses-cert: stamp-file GOLD 5807-0294-C279-F4EA
/// @file
/// Putting the writer program into the DSP.

#include "dsp/u14_writer_session.hpp"

namespace dsp {

// uses-cert: stamp GOLD D10D-22C7-765A-77ED
std::expected<void, DspError> U14WriterSession::open()
{
    return boot_.enterSpiMode().and_then(
        [this] { return loader_.load(writer_, ImagePatch{}); });
}

}  // namespace dsp
