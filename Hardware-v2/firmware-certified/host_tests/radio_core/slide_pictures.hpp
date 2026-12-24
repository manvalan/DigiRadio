// uses-cert: stamp-file GOLD B951-B65C-2EDA-191E
/// @file
/// Pictures and their segments for the host tests.
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

#include "radio/slide_constants.hpp"
#include "slide_groups.hpp"

namespace radio_test {

/// A JPEG of kPicture bytes: the signature, then a count.
// uses-cert: stamp GOLD 9314-B7E4-179A-1644
inline Octets jpegPicture()
{
    Octets out(radio::kJpegSignature.begin(), radio::kJpegSignature.end());
    while (out.size() < kPicture) {
        putByte(out, kFiller + out.size());
    }
    return out;
}

/// The bytes of one segment of a picture cut in kSegment pieces.
// uses-cert: stamp GOLD 8AD0-FB35-B1DD-45BC
inline Octets pieceOf(const Octets& picture, std::size_t number)
{
    const std::size_t from = number * kSegment;
    const std::size_t count = std::min(kSegment, picture.size() - from);
    return Octets(picture.begin() + from, picture.begin() + from + count);
}

}  // namespace radio_test
