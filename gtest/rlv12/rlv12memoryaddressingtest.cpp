#include "bus/qbus/qbus.h"
#include "disk/rlv12/rlv12.h"

#include <gtest/gtest.h>

// Definition of the test fixture
class RLV12MemoryAddressingTest : public ::testing::Test
{
protected:
    // Use our own set of definitions to avoid common cause issues
    static constexpr u16 RLBASE = 0174400;
    static constexpr u16 RLBAR = RLBASE + 02;
    static constexpr u16 RLBAE = RLBASE + 010;

    Qbus bus;
    RLV12* rlv12Device {nullptr};

    void SetUp () override
    {
        // Create an RLV12 controller with 22-bit addressing enabled
        // and no drives attached.
        RLV12Config config {};
        config.common.address = RLBASE;
        config.common.vector = 0160;
        config._22bit = true;

        CartridgeHandlerFactory factory = [] (DiskDrive*)
        {
            return nullptr;
        };

        rlv12Device = new RLV12 (&bus, nullptr, factory, config);
        ASSERT_TRUE (bus.installModule (rlv12Device));
    }
};

// Verify that the address bits above bit 17 are preserved when
// constructing a 22-bit DMA address (VRLBC0, test 29).
TEST_F (RLV12MemoryAddressingTest, construct22BitMemoryAddress)
{
    ASSERT_EQ (rlv12Device->writeWord (RLBAR, 017000),
        StatusCode::Success);
    ASSERT_EQ (rlv12Device->writeWord (RLBAE, 000004),
        StatusCode::Success);

    BusAddress memoryAddress = rlv12Device->memAddrFromRegs ();

    EXPECT_EQ (static_cast<u32> (memoryAddress), 01017000u);
    EXPECT_EQ (memoryAddress.width (), BusAddress::Width::_22Bit);
}