#include "disk/rk/rk11d/rk11d.h"
#include "mem/ms11p/ms11p.h"
#include "bus/unibus/unibus.h"
#include "statuscodes.h"
#include "chrono/simulatorclock/simulatorclock.h"
#include "../fakesdl/audio/fakeaudiosystem/fakeaudiosystem.h"
#include "fakecartridgehandler.h"
#include "cabinet/cabinet.h"
#include "configdata/h950/h950config/h950config.h"

#include <gtest/gtest.h>
#include <chrono>

using namespace std::chrono_literals;

// Definition of the test fixture
class RK11DWriteTest : public ::testing::Test
{
protected:
    // Use our own set of definitions to avoid common cause issues
    static constexpr u16 RK11D_BASE = 0177400;
    static constexpr u16 RKDS = RK11D_BASE;
    static constexpr u16 RKER = RK11D_BASE + 02;
    static constexpr u16 RKCS = RK11D_BASE + 04;
    static constexpr u16 RKWC = RK11D_BASE + 06;
    static constexpr u16 RKBA = RK11D_BASE + 010;
    static constexpr u16 RKDA = RK11D_BASE + 012;
    static constexpr u16 RKDB = RK11D_BASE + 016;

    // RKDS bit definitions
    static constexpr u16  RKDS_DRY = (1 << 7);
    constexpr u16 getRKDSdriveId (u16 rkds) { return (rkds >> 13); }

    // RKER bit definitions
    static constexpr u16  RKER_NXS = (1 << 5);
    static constexpr u16  RKER_NXC = (1 << 6);
    static constexpr u16  RKER_NXD = (1 << 7);
    static constexpr u16  RKER_WLO = (1 << 13);
    static constexpr u16  RKER_OVR = (1 << 14);
    static constexpr u16  RKER_DRE = (1 << 15);

    // RKCS bit definitions
    static constexpr u16  RKCS_GO  = (1 << 0);
    static constexpr u16  RKCS_RDY = (1 << 7);
    static constexpr u16  RKCS_IBA = (1 << 11);
    static constexpr u16  RKCS_HE  = (1 << 14);
    static constexpr u16  RKCS_ERR = (1 << 15);
    inline u16 RKCS_OPERATION (u16 function) { return (function & 7) << 1; }


    // Function definitions
    enum Operation
    {
        ControlReset = 0,
        Write,
        Read,
        WriteCheck,
        Seek,
        ReadCheck,
        DriveReset,
        WriteLock
    };

    void waitForControllerReady (RK11D* controller)
    {
        u16 result;
        do
        {
            SimulatorClock::forwardClock (10ms);
            result = controller->read (RKCS);
        } while (!(result & RKCS_RDY));
    }

    void waitForDriveReady (RK11D* controller, u16 driveId)
    {
        u16 result;
        do
        {
            SimulatorClock::forwardClock (10ms);
            result = controller->read (RKDS);
        } while (!((result & RKDS_DRY) && getRKDSdriveId (result) == driveId));

    }
};

// Verify an drive error is reported for a non-ready drive. The specification
// of a spin up time in the configuration causes the drive not be spun up.
TEST_F (RK11DWriteTest, writeOnNonReadyDriveReportsError)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true,
            .spinUpTime = 100
        }));

    Unibus bus;
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Write) | RKCS_GO), StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_DRE, RKER_DRE);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKDS}) & RKDS_DRY, 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);
}

// Attempt to write to sector 12
TEST_F (RK11DWriteTest, writeToNonExistentSectorFails)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 014),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_NXS, RKER_NXS);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);

}

// Attempt to write to cylinder 203
TEST_F (RK11DWriteTest, writeToNonExistentCylinderFails)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 014540),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_NXC, RKER_NXC);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);

}

// Attempt to write to drive 4
TEST_F (RK11DWriteTest, writeToNonExistentDriveFails)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 0100000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_NXD, RKER_NXD);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);
}

// Try to write 512 word starting from the last sector (cylinder 202,
// sector 11, head 1). This should result in an overrun.
TEST_F (RK11DWriteTest, writePastEndOfDiskFails)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 014533),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_OVR, RKER_OVR);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);
}

// Setting the RKCS IBA bit inhbits the RKBA from incrementing during a normal
// transfer function.
TEST_F (RK11DWriteTest, writeWithIBASetSucceeds)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    MS11P ms11p {&bus};
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Create a minimal system, consisting of just the bus, memory
    // and the RK11-D/RK05 to be tested.
    bus.installModule (&ms11p);
    bus.installModule (rk11dDevice);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    // Set the pattern to use at address 0. The rest of the memory will
    // be cleared as a result of the initialization.
    bus.writeWord (0, 0177777);

    // Write 256 words using the pattern at address 0. Load the word count
    // register with the 2's complement value of 256.
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_IBA | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify the pattern has been written 256 times while the BA hasn't
    // been incremented and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 0);

    // Clear the used pattern so all memory should now have the value 0
    bus.writeWord (0, 0);

    // Read back the written sector
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Read) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 01000);

    // The sector read back should contain the pattern
    for (u16 contents = 0, address = 0; address < 512; address += 2)
    {
        contents = bus.read (address);
        ASSERT_EQ (contents, 0177777);
    }
}

TEST_F (RK11DWriteTest, writeSectorSucceeds)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    MS11P ms11p {&bus};
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Create a minimal system, consisting of just the bus, memory
    // and the RK11-D/RK05 to be tested.
    bus.installModule (&ms11p);
    bus.installModule (rk11dDevice);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    // Fill the memory's first 512 words with a value to verify that the
    // written sector is read back
    for (u16 address = 040000; address < 041000; address += 2)
        bus.writeWord (address, 0177777);

    // Write 256 words. Load the word count register with the 2's complement
    // value of 256.
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 041000);

    for (u16 address = 040000; address < 041000; address += 2)
        bus.writeWord (address, 0);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Read) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 041000);

    for (u16 contents = 0, address = 040000; address < 041000; address += 2)
    {
        contents = bus.read (address);
        ASSERT_EQ (contents, 0177777);
    }
}

// In this test a number of words, unequal to the sector size, are written
// to the disk. The controller should fill the remaing words upto the sector
// size with zero's before writing the sector to the disk.
//
TEST_F (RK11DWriteTest, writeUnequalSectorSizeSucceeds)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    MS11P ms11p {&bus};
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Create a minimal system, consisting of just the bus, memory
    // and the RK11-D/RK05 to be tested.
    bus.installModule (&ms11p);
    bus.installModule (rk11dDevice);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    // First write a sector with a random value, so buffers are dirty and
    // we chan check that the sector is correctly overwritten.
    for (u16 address = 040000; address < 041000; address += 2)
        bus.writeWord (address, 0133333);

    // Write 256 words. Load the word count register with the 2's complement
    // value of 256.
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 041000);


    // Fill the memory's first 512 words with a value to verify that the
    // written sector is read back
    for (u16 address = 040000; address < 041000; address += 2)
        bus.writeWord (address, 0177777);

    // Write 128 words. Load the word count register with the 2's complement
    // value of 128.
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177600),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 040400);

    // Fill the buffer with a random value not used when writing the disk
    for (u16 address = 040000; address < 041000; address += 2)
        bus.writeWord (address, 0125252);

    // Read back one sector, 256 words
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Read) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 041000);

    // The first part of the buffer should contain the written pattern
    for (u16 contents = 0, address = 040000; address < 040400; address += 2)
    {
        contents = bus.read (address);
        ASSERT_EQ (contents, 0177777);
    }

    // The second part should contain zero's
    for (u16 contents = 0, address = 040400; address < 041000; address += 2)
    {
        contents = bus.read (address);
        ASSERT_EQ (contents, 0);
    }
}

TEST_F (RK11DWriteTest, writeToWriteProtectedDiskFails)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true,
            .writeProtect = true
        }));

    Unibus bus;
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 0),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 014),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_WLO, RKER_WLO);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);

}

TEST_F (RK11DWriteTest, diskCanBeWriteLocked)
{
    RK11DConfig rk11dConfig {};
    rk11dConfig.rk05Config[0] =
        RK05Config (RK05Config
        ({
            .fileName = "rk05.dsk",
            .newFile = true
        }));

    Unibus bus;
    MS11P ms11p {&bus};
    FakeAudioSystem fakeAudioSystem {};
    Cabinet cabinet {H950Config {}};

    // Define a CartridgeHandlerFactory to create a FakeCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<FakeCartridgeHandler> (drive);
	};

    RK11D* rk11dDevice = new RK11D (&bus, &cabinet, nullptr, &fakeAudioSystem, factory,
        rk11dConfig);

    // Create a minimal system, consisting of just the bus, memory
    // and the RK11-D/RK05 to be tested.
    bus.installModule (&ms11p);
    bus.installModule (rk11dDevice);

    // Power on the RK05 drive. The drive will spin up immediately as the
    // default spin up time is zero.
    bus.BPOK ().set (true);

    waitForDriveReady (rk11dDevice, 0);

    // Write 256 words. Load the word count register with the 2's complement
    // value of 256.
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Verify all words have been transferred and no error indicated
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKWC}), 0);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKBA}), 041000);

    // Write Lock the device
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::WriteLock) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    // Try to write to the disk
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKWC}, 0177400),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKBA}, 040000),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKDA}, 07740),
        StatusCode::Success);
    EXPECT_EQ (rk11dDevice->writeWord (BusAddress {RKCS},
        RKCS_OPERATION (Operation::Write) | RKCS_GO),
        StatusCode::Success);

    waitForControllerReady (rk11dDevice);

    EXPECT_EQ (rk11dDevice->read (BusAddress {RKER}) & RKER_WLO, RKER_WLO);
    EXPECT_EQ (rk11dDevice->read (BusAddress {RKCS}) & (RKCS_ERR | RKCS_HE),
        RKCS_ERR | RKCS_HE);
}