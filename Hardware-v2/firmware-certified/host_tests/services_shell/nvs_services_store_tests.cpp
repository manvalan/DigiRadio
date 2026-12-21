// uses-cert: stamp-file GOLD 38AE-D845-6401-EB60
/// @file
/// Tests of NvsServicesStore, over the fake NVS seam of the boot shell.

#include <gtest/gtest.h>

#include "svc_shell/nvs_services_store.hpp"

namespace {

using boot_shell::BlobError;
using svc::StoreError;

}  // namespace

// uses-cert: stamp GOLD 2904-418F-BE08-1795
TEST(ReadErrorOf, ABlobLongerThanTheBufferIsTooLarge)
{
    EXPECT_EQ(svc_shell::readErrorOf(BlobError::TooLarge),
              StoreError::TooLarge);
}

// uses-cert: stamp GOLD 8C60-ADB3-5E5B-2D62
TEST(ReadErrorOf, EveryOtherFailureIsAFailedRead)
{
    for (const auto error :
         {BlobError::NamespaceNotWritable, BlobError::OpenFailed,
          BlobError::ReadFailed, BlobError::WriteFailed,
          BlobError::CommitFailed}) {
        EXPECT_EQ(svc_shell::readErrorOf(error), StoreError::ReadFailed);
    }
}
