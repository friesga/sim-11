#include "pdp11/pdp11.h"
#include "disk/rlv12/rlv12.h"
#include "cmdlineoptions/cmdlineoptions.h"
#include "cabinet/cabinet.h"
#include "configdata/h950/h950config/h950config.h"

#include <gtest/gtest.h>

// Attach file to unit tests.
// 
// The following situations are possible:
// - Attach a non-existing file
// - Attach a file read-only (-r)
// - Attach a file read/write (default)
// - Attach a newly created file read/write (-n)
// - Attach a newly created already existing file (-n -o)
// - Attach a newly created file read only (-n -r)
// 
// These tests require that the unit flag UNIT_ATTABLE is set.
// 
// Definition of the test fixture
class RLV12AttachTest : public ::testing::Test
{
protected:
    // Create bus structure, an RLV12 device and install the device
    Qbus bus;
    Cabinet cabinet {H950Config {}};
    RLV12 *rlv12Device = new RLV12 (&bus);

    void SetUp() override
    {
        bus.installModule (rlv12Device);
    }
};


// Verify attaching a non-existing file returns the appropriate error
TEST_F (RLV12AttachTest, attachReturnsOpenError)
{
    RLUnitConfig rlUnitConfig
    ({
        .fileName = "non-existingfile",
        .newFile = false,
        .writeProtect = false
    });
 
    ASSERT_EQ (rlv12Device->unit (0)->init (RLUnitConfig {rlUnitConfig}, &cabinet),
        StatusCode::OpenError);
}


TEST_F (RLV12AttachTest, attachCreatesNewFile)
{
    RLUnitConfig attachCreatesNewFileConfig
    ({
        .fileName = "rl02.dsk",
        .newFile = true
    });

    // Remove a possibly existing file
    char fileName[] = "rl02.dsk";
    remove (fileName);

    // This creates a file in the default directory (out\build\<config>)
    ASSERT_EQ (rlv12Device->unit (0)->init (RLUnitConfig {attachCreatesNewFileConfig}, &cabinet),
        StatusCode::Success);
}

// This test requires the UNIT_ROABLE flag to be set and depends on the
// file created in the previous test.
TEST_F (RLV12AttachTest, attachOpensReadOnly)
{
    RLUnitConfig attachOpensReadOnlyConfig
    ({
        .fileName = "rl02.dsk",
        .writeProtect = true
    });

    ASSERT_EQ (rlv12Device->unit (0)->init (RLUnitConfig {attachOpensReadOnlyConfig}, &cabinet),
        StatusCode::Success);
}

// Verify an existing file is overwritten
TEST_F (RLV12AttachTest, existingFileIsOverwritten)
{
    RLUnitConfig existingFileIsOverwrittenConfig
    ({
        .fileName = "rl02.dsk"
    });

    ASSERT_EQ (rlv12Device->unit (0)->init (RLUnitConfig {existingFileIsOverwrittenConfig}, &cabinet),
        StatusCode::Success);
}
