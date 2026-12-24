// uses-cert: stamp-file GOLD 2DFC-D326-055E-E0E6
/// @file
/// The published programme.

#include "radio/metadata_box.hpp"

namespace radio {

// uses-cert: stamp GOLD CCAD-D123-58E7-0A1A
void MetadataBox::publish(const ProgrammeMetadata& value)
{
    const std::scoped_lock lock(mutex_);
    value_ = value;
}

// uses-cert: stamp GOLD 46AB-19EB-64B0-304E
ProgrammeMetadata MetadataBox::metadata() const
{
    const std::scoped_lock lock(mutex_);
    return value_;
}

}  // namespace radio
