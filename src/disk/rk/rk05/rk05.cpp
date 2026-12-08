#include "rk05.h"
#include "chrono/alarmclock/alarmclock.h"
#include "bitfield.h"

#include <memory>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <cmath>
#include <thread>

using std::make_unique;
using std::chrono::seconds;
using std::abs;
using std::chrono::duration;
using std::bind;
using std::sqrt;
using std::invalid_argument;
using std::bind;
using std::placeholders::_1;

using namespace RKTypes;

RK05::RK05 (Bus* bus, DriveInterface* controller, Cabinet* cabinet, 
    Window* window, AudioSystem* audioSystem,
    const CartridgeHandlerFactory cartridgeHandlerFactory,
    const RK05Config& rk05Config)
    : 
    bus_ {bus},
    controller_ {controller},
    driveId_ {rk05Config.unitNumber},
    cartridgeHandler_ {cartridgeHandlerFactory (this)}
{
    // The maximum number of words that can be transferred in one read
    // or write command is 2^16
    buffer_ = make_unique<u16[]> (1 << 16);
    
    if (!rk05Config.fileName.empty ())
    {
        cartridge_ = Cartridge::create (rk05Config.fileName, rk05Geometry_,
            openMode (rk05Config));
        
        if (cartridge_ == nullptr)
                throw invalid_argument ("Cannot create cartridge " + rk05Config.fileName);
    }

    // In case the constructor is called in the unit tests, the window is
    // not available. The beze has to be created after the creation of the
    // cartridge, as the state of the cartridge pointer is used in
    // createBezel().
    if (window != nullptr)
    {
        Cabinet::Position cabinetPosition = 
            cabinet->addUnit (rk05Config.id, RK05Config::unitHeight);
        createBezel (window, rk05Config, cabinetPosition);
    }

    // Initialize the drive status before an event is dispatched to the
    // state machine as the drive status is changed by the state machine
    // and the initialization would overwrite those changes.
    driveStatus_ = +RKDS::SectorCounterEqualsSectorAddress {1} |
        +RKDS::ReadWriteSeekReady {1} |
        +RKDS::SectorCounterOK {1} |
        +RKDS::Rk05DiskOnLine {1} |
        +RKDS::DriveId {rk05Config.unitNumber};

    stateMachine_ = make_unique<StateMachine> (this,
        seconds (rk05Config.spinUpTime));

    running_ = true;
    driveThread_ = thread (&RK05::driveThread, this);

    stateMachine_->dispatch (Start {});

    // Set the Write Protect status according to the configuration option
    if (rk05Config.writeProtect)
        driveStatus_->writeProtectStatus = 1;

    bpokSubscriberKey_ = 
        bus_->BPOK ().subscribe (bind (&RK05::BPOKReceiver, this, _1));

    audioPlayer_ = audioSystem->createPlayer ("resources/RK05 audio.zip");
}

// Finish the drive thread
RK05::~RK05 ()
{
    // Prevent the callback from being called after destruction of this object
    bus_->BPOK ().unsubscribe (bpokSubscriberKey_);

    // Stop a potentionally running drive thread
    if (running_)
    {
        // Wakeup the drive thread with the indication to finish
        running_ = false;
        startCommand_.notify_one ();

        // Wait till the thread has finished
        driveThread_.join ();
    }
}

void RK05::clearDriveReady ()
{
    driveStatus_->readWriteSeekReady = 0;
}

void RK05::writeLock ()
{
    driveStatus_->writeProtectStatus = 1;
    wtprotIndicator_->show (Indicator::State::On);
}

// The RKDS contains a four-bit sector counter. This counter indicates the
// current sector passing the head. The counter is calculated on a copy
// of the drive status, so this function does not modify driveStatus_.
RKTypes::RKDS RK05::driveStatus ()
{
    SimulatorClock::duration elapsedTimeSinceLastIndexPulse =
        SimulatorClock::now ().time_since_epoch () % indexPulseTime;

    RKTypes::RKDS status = driveStatus_.load ();

    status.sectorCounter =
        elapsedTimeSinceLastIndexPulse / sectorRevolutionTime;

    return status;
}

void RK05::runLoadSwitchClicked (Button::State state)
{
    if (get<Button::TwoPositionsState> (state) == Button::TwoPositionsState::Up)
        sendTrigger (SpinUp {});
    else
        sendTrigger (SpinDown {});
}

// This function puts the specified event in the event queue thereby
// triggering the state machine to process the event.
void RK05::sendTrigger (Event event)
{
    unique_lock<mutex> lock {driveMutex_};
    eventQueue_.push (event);
    startCommand_.notify_one ();
}

// Placing [the WT PROT] momentary contact switch in the WT PROT position
// lights the WT PROT indicator and prevents a write operatopn; it also
// turns off the FAULT indicator, if that is lit.
//
// Depressing this switch in the WT PROT position a second time turns off
// the WT PROT indicator and allows a write operation.
// (EK-RK05-OP-001, p.1-5)
//
void RK05::wtprotSwitchClicked (Button::State state)
{
    if (get<Button::MomentaryUpTwoPositionsState> (state) ==
        Button::MomentaryUpTwoPositionsState::Up)
    {
        {
            Guarded<RKTypes::RKDS>::Proxy ds = driveStatus_.lock ();
            ds->writeProtectStatus = !ds->writeProtectStatus;
        }

        // Update the indicator outside the lock
        wtprotIndicator_->show (driveStatus_->writeProtectStatus ?
            Indicator::State::On : Indicator::State::Off);
    }
}

// The drive is ready when it is in the LockedOn or Seeking state
bool RK05::isReady ()
{
    return stateMachine_->inState (LockedOn {}) ||
        stateMachine_->inState (Seeking {});
}

bool RK05::isWriteProtected ()
{
    return driveStatus_->writeProtectStatus == 1;
}

// Head positioning performance specifcations:
//  10ms - for adjacent tracks,
//  50ms - average
//  85ms - for 200 track movement
// (EK-RK05-OP-001 p. 1-2)
//
// The formula 10ms + (numCylinders * 0.375) seems an acceptable approximation
// of the required seek time.
//
SimulatorClock::duration RK05::seekTime (u16 currentCylinderAddress,
    u16 newCylinderAddress)
{
    u16 numCylinders = abs (newCylinderAddress - currentCylinderAddress);
    return std::chrono::milliseconds (static_cast <uint64_t>
        (3 + 6.25 * sqrt (numCylinders)));
}

// ToDo: This function is a double with RL01_02::openMode()
Cartridge::OpenMode RK05::openMode (const RK05Config& rk05Config)
{
    Cartridge::OpenMode openMode {Cartridge::OpenMode::ReadWrite};

    if (rk05Config.newFile)
        openMode = Cartridge::OpenMode::NewFile;
    return openMode;
}

void RK05::BPOKReceiver (bool signalValue)
{
    sendTrigger (signalValue ? Event {PowerOn {}} : Event {PowerOff {}});
}

void RK05::handleOperatorRequest (InputEvent const* event)
{
    if (event->type () == InputEvent::Type::MouseButtonDown &&
        event->button () == InputEvent::Button::Right &&
        cartridgeHandler_ != nullptr)
    {
        cartridgeHandler_->operatorActionRequested (event->mousePosition ().x,
            event->mousePosition ().y);
    }
}