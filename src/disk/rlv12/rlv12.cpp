#include "rlv12.h"
#include "types.h"

#include <thread>
#include <chrono>
#include <memory>
#include <stdexcept>

using std::mutex;
using std::lock_guard;
using std::bind;
using std::placeholders::_1;
using std::make_unique;
using std::make_shared;
using std::runtime_error;

CartridgeHandlerFactory dummyFactory = [] (DiskDrive* drive)
{
		return nullptr;
};

// This constructor is used by the unit tests. It creates a RLV12 controller
// with four unloaded RL01/02 units and default base address and vector. 
RLV12::RLV12 (Bus* bus)
{
    baseAddress_ = RLV12const::RLV_BaseAddress;
    vector_ = RLV12const::RLV_Vector;

    RLConfig rlConfig {RLV12const::RLV_BaseAddress,
        RLV12const::RLV_Vector, 4, {}};

    init (bus, nullptr, dummyFactory, rlConfig);
}

RLV12::RLV12 (Bus* bus, Window* window,
    const CartridgeHandlerFactory cartridgeHandlerFactory,
    const RLConfig& rlConfig)
{
    init (bus, window, cartridgeHandlerFactory, rlConfig);
}

RLV12::RLV12 (Bus* bus, Cabinet* cabinet, Window* window,
    const CartridgeHandlerFactory cartridgeHandlerFactory,
    const RL11Config& rl11Config)
{
    rlType_ = RLV12const::RLType::RL11;
    init (bus, window, cartridgeHandlerFactory, rl11Config.common);
    configureUnits (cabinet, window, rl11Config.common);
}

RLV12::RLV12 (Bus* bus, Cabinet* cabinet, Window* window,
    const CartridgeHandlerFactory cartridgeHandlerFactory,
    const RLV11Config& rlv11Config)
{
    rlType_ = RLV12const::RLType::RLV11;
    init (bus, window, cartridgeHandlerFactory, rlv11Config.common);
    configureUnits (cabinet, window, rlv11Config.common);
}

RLV12::RLV12 (Bus* bus, Cabinet* cabinet, Window* window, 
    const CartridgeHandlerFactory cartridgeHandlerFactory,
    const RLV12Config& rlv12Config)
{
    _22bit_  = rlv12Config._22bit;
    rlType_ = RLV12const::RLType::RLV12;

    init (bus, window, cartridgeHandlerFactory, rlv12Config.common);
    configureUnits (cabinet, window, rlv12Config.common);
}

void RLV12::init (Bus* bus, Window* window, 
    const CartridgeHandlerFactory cartridgeHandlerFactory,
    const RLConfig& rlConfig)
{
    bus_ = bus;
    
    baseAddress_ = (rlConfig.address > 0) ? 
        rlConfig.address : RLV12const::RLV_BaseAddress;
    vector_ = (rlConfig.vector > 0) ?
        rlConfig.vector : RLV12const::RLV_Vector;

    // Allocate the transfer buffer, initializing to zero
    dataBuffer_ = new (std::nothrow) u16[RLV12const::maxTransfer]();

    if (dataBuffer_ == nullptr)
        throw runtime_error ("Allocating memory for transfer buffer failed");

    // Create the in the configuration specified number of RL01/02 units
    createUnits (rlConfig.numUnits, cartridgeHandlerFactory);

    bus_->BINIT().subscribe (bind (&RLV12::BINITReceiver, this, _1));

    // Start the command processor
    cmdProcessor_ = std::make_unique<CmdProcessor> (this);
}

void RLV12::createUnits (size_t numUnits,
    const CartridgeHandlerFactory cartridgeHandlerFactory)
{
	for (size_t unitNumber = 0;
        unitNumber < RLV12const::maxDrivesPerController; ++unitNumber)
	{
        units_[unitNumber] = make_unique<RL01_02> (this,
            cartridgeHandlerFactory);
	}
}

void RLV12::configureUnits (Cabinet* cabinet, Window* window,
    const RLConfig& rlConfig)
{
	for (size_t unitNumber = 0; 
		unitNumber < rlConfig.numUnits; ++unitNumber)
	{
        optional<RLUnitConfig> rlUnitConfig = rlConfig.rlUnitConfig[unitNumber];

        if (!rlUnitConfig.has_value ())
            continue;

		if (unit (unitNumber)->init (rlUnitConfig.value (), cabinet, window) != StatusCode::Success)
			throw runtime_error ("Error attaching " + rlUnitConfig->fileName);
	}
}

// Destructor to deallocate transfer buffer
// ToDo: Delete copy constructor and copy assignment operator
RLV12::~RLV12 ()
{
    // Explicitly signal the command processor to stop. This is necessary
    // to prevent Linux pthread scheduling to block on the cmdProcessor
    // thread.
    cmdProcessor_->finish ();

    if (dataBuffer_ != nullptr)
        delete [] dataBuffer_;
}

// On assertion of the BINIT signal initialize the device.
void RLV12::BINITReceiver (bool signalValue)
{
    if (signalValue)
    {
        // Guard against controller register access from writeWord()
        lock_guard<mutex> lock {controllerMutex_};

        reset ();
    }
}

//
// RLV12 device reset
//
// The proper bits of the CSR have to be reset. Those bits are bits 1-6,
// 8-13 and 15. Bit 15 has to be cleared only if bit 14 (Drive Error) is not
// set. Bit 0 (Drive Ready) is a don't care. Source: ZRLGE0 test 14.
// 
// Note that the RL11 does NOT recalibrate its drives on RESET.
// Source: simh comment.
void RLV12::reset ()
{
    constexpr u16 properBits = 037576;

    // Reset CRS
    csr_ &= ~properBits;
    if (!(csr_ & RLV12const::CSR_DriveError))
        csr_ &= ~RLV12const::CSR_CompositeError;

    bar_ = 0;
    dar_ = 0;
    bae_ = 0;
    
    // ToDo: Clear interrupt request
    // CLR_INT(RL);

    // for (RL01_02 unit : units_)
    // {
        // ToDo: Cancel outstanding timer for this unit
        // sim_cancel(uptr);

        // ToDo: Clear unit error condition
        // N.B. STAT == u4
        // uptr->STAT &= ~RLDS_ERR;
    // }
}

// An RLV11 controller or an RLV12 with the 22-bit option disabled has no
// Bus Address Extension register. This function will return true for
// an access to that register; following reads and writes to that register
// however will return a non-existing memory error.
bool RLV12::responsible (BusAddress busAddress)
{
    if (!busAddress.isInIOpage ())
        return false;

    return busAddress.registerAddress () >= baseAddress_ &&
            busAddress.registerAddress () <= (baseAddress_ + BAE) ? 
        true : false;
}

// Update the BA register and the CSR BA16 and BA17 bits from the given
// memory address. In case of an RLV12 (with enabled 22-bit addressing)
// also update the BAE register. For systems without a BAE keep the contents
// of that register zero, so it can be used to calculate a memory address
// for 16-, 18- and 22-bit systems.
void RLV12::memAddrToRegs (u32 memoryAddress)
{
    // Load the lower 16 bits in the BAR, the upper two bits in the RLCS
    // and the upper 6 bits in the BAE
    u16 upper6Bits = memoryAddress >> 16;
    bar_ = memoryAddress & RLV12const::BAR_Mask;
    // rlcs = (rlcs & ~RLCS_MEX) | ((upper6Bits & RLCS_M_MEX) << RLCS_V_MEX);
    csr_ = (csr_ & ~RLV12const::CSR_AddressExtension) |
        ((upper6Bits & RLV12const::CSR_AddressExtMask) << 
            RLV12const::CSR_AddressExtPosition);

    if (rlType_ == RLV12const::RLType::RLV12 && _22bit_)
        bae_ = upper6Bits & RLV12const::BAE_Mask;
}

// Get a 18- or 22-bit address from the BA, CSR and (in case of 22-bit
// systems) BAE registers. For 18-bit systems the BA16 and BA17 bits are
// used, for 22-bit systems the BAE register is used.
BusAddress RLV12::memAddrFromRegs ()
{
    if (!(rlType_ == RLV12const::RLType::RLV12 && _22bit_))
        return BusAddress ((getBA16BA17 (csr_) << 16) | bar_, BusAddress::Width::_22Bit);
    else
        return BusAddress ((bae_ << 16) | bar_, BusAddress::Width::_18Bit);
}

// Update the BAE register bits 00 and 01 from the contents of the CSR BA16
// and BA17 bits
void RLV12::updateBAE ()
{
    if (rlType_ == RLV12const::RLType::RLV12 && _22bit_)
        bae_ = (bae_ & ~RLV12const::CSR_AddressExtMask) |
            ((csr_ >> RLV12const::CSR_AddressExtPosition) & RLV12const::CSR_AddressExtMask);
}

// Get the BA16 and BA17 bits from the given csr_
constexpr u16 RLV12::getBA16BA17 (u16 csr_)
{
    return (csr_ >> RLV12const::CSR_AddressExtPosition) & RLV12const::CSR_AddressExtMask;
}