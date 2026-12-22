// uses-cert: stamp-file GOLD 0983-9B3B-000A-55A5
/// @file
/// The published programme.

#include "radio/metadata_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 7463-CBAE-3ECA-7DBC
void MetadataBox::publish(const ProgrammeMetadata& value)
{
    const std::scoped_lock lock(mutex_);
    value_ = value;
}

// uses-cert: stamp GOLD 6819-9CF6-4699-8FE5
ProgrammeMetadata MetadataBox::metadata() const
{
    const std::scoped_lock lock(mutex_);
    return value_;
}

}  // namespace radio
