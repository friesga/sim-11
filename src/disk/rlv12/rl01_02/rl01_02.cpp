#include "rl01_02.h"
#include "../rlv12.h"
#include "concepts/diskaddress/diskaddress.h"
#include "panel.h"

#include <chrono>

using std::chrono::seconds;
using std::make_unique;
using namespace std::chrono_literals;
using std::filesystem::path;
using std::filesystem::file_size;

// Constructor
// By default the unit is off-line. It is set on-line when a file is
// attached.
RL01_02::RL01_02 (AbstractBusDevice* owningDevice,
    const CartridgeHandlerFactory cartridgeHandlerFactory)
    :
    currentDiskAddress_ {0},
    cartridgeHandler_ {cartridgeHandlerFactory (this)},
    seekTime_ {}
{}

// Finish the drive thread
RL01_02::~RL01_02 ()
{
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

// This function can be called from both the simulator and the unit tests.
// In the latter case the window pointer is nullptr and no bezel is created.
//
StatusCode RL01_02::init (const RLUnitConfig& rlUnitConfig, Cabinet* cabinet,
    Window* window)
{
    if (StatusCode status = configure (rlUnitConfig); status != StatusCode::Success)
        return status;

    // The bezel has to be created before the state machine is started as it will
    // set the states of buttons and indicators in the bezel.
    if (window != nullptr)
    {
        Cabinet::Position cabinetPosition = 
            cabinet->addUnit (rlUnitConfig.id, RLUnitConfig::unitHeight);
        createBezel (window, cabinetPosition, rlUnitConfig);
    }

    running_ = true;
    driveThread_ = std::thread (&RL01_02::driveThread, this);
    stateMachine_ = make_unique<StateMachine> (this, 
        seconds (rlUnitConfig.spinUpTime));

    // If no file name is specified transition to the CartridgeUnloaded
    // state, else transition to the LockedOn state if the spin up
    // time is zero or to the SpindleStopped state if the spin up time is
    // greater than zero.
    //
    if (rlUnitConfig.fileName.empty ())
        stateMachine_->dispatch (UnloadedCartridge {});
    else if (rlUnitConfig.spinUpTime == 0)
        stateMachine_->dispatch (SpunUp {});
    else
        stateMachine_->dispatch (SpunDown {});

    return StatusCode::Success;
}

// Reset errors and clear the FAULT indicator
// According to Table 4-6 in EK-RL012-UG-005 this also resets the
// Volume Check condition
void RL01_02::resetDriveError ()
{
    faultIndicator_->show (Indicator::State::Off);

    driveStatus_ &= static_cast<u16> (~(RLV12const::MPR_GS_AnyError |
        RLV12const::MPR_GS_VolumeCheck));
}

// This function returns the drive status as expected in the MPR on a
// Get Status command.
// 
// The MPR contains information from several sources:
// - State information from the drive (bits 0-5),
// - Information resulting from the last access (Head Select),
// - Configuration information (Drive Type),
// - Error conditions.
//
// These statuses are set at the location at which the status changes,
// except for the head select bit. That bit is derived from the current
// disk address which changes often.
//
u16 RL01_02::driveStatus ()
{
    return driveStatus_ | 
        (currentDiskAddress_ & RLV12const::MPR_GS_HeadSelect) |
        (writeProtected_ ? RLV12const::MPR_GS_WriteLock : 0) |
        (driveType_ == DriveType::RL02 ? RLV12const::MPR_GS_DriveType : 0);
}

bool RL01_02::volumeCheck () const
{
    return driveStatus_ & RLV12const::MPR_GS_VolumeCheck;
}

// This function puts the specified event in the event queue thereby
// triggering the state machine to process the event.
void RL01_02::sendTrigger (Event event)
{
    unique_lock<mutex> lock {driveMutex_};
    eventQueue_.push (event);
    startCommand_.notify_one ();
}

// Convert the disk address as given in the Disk Address Register to
// a DiskAddress the Cartridge class needs.
DiskAddress RL01_02::darToDiskAddress (int32_t diskAddress) const
{
    return DiskAddress
    {
        RLV12const::getSector (diskAddress),
        RLV12const::getHead (diskAddress),
        RLV12const::getCylinder (diskAddress)
    };
}

// The variable seeksInProgress_ can have three values:
// - 0: No seeks are in progress. This is the default value and the value
//      the variable is set to when a seek is completed.
// - 1: A Seek Command has been issued. In RLV12::writeWord() clearDeviceReady()
//      has been called to immediately report the drive no longer ready.
//      RL01_02::seek() calls waitForSeekComplete() which falls through as the
//      seek is not yet in progress.
// - 2: A Seek Command has been issued while another seek is in progress.
//      RL01_02::seek() has to wait till the first seek has been completed by
//      calling waitForSeekComplete().
//
// This implies that the drive is ready when there is no seek in progress, i.e.
// seeksInProgress_ equals zero.
//
void RL01_02::setDriveReady ()
{
    std::lock_guard<std::mutex> guard {driveReadyMutex_};
    seeksInProgress_ = 0;

    // If a thread is waiting wake up this thread
    driveReadyCondition_.notify_one ();
}

void RL01_02::clearDriveReady ()
{
    std::lock_guard<std::mutex> guard {driveReadyMutex_};
    ++seeksInProgress_;
}

// In principle the drive is ready when it is in the LockedOn state. That is
// not a sufficient condition however as the drive isn't ready anymore when
// a seek is initiated (in RLV12::writeWord()). At that point clearDriveReady()
// is called.
bool RL01_02::driveReady ()
{
    std::lock_guard<std::mutex> guard {driveReadyMutex_};
    return stateMachine_->inState (LockedOn {}) && seeksInProgress_ == 0;
}

void RL01_02::waitForDriveReady ()
{
    // Lock the drive ready mutex
    unique_lock<std::mutex> lock (driveReadyMutex_);

    // wait() calls unlock() on the given lock and blocks the thread.
    // The thread will be unblocked when setDriveReady() is executed.
    // As it may also be unblocked spuriously, seeksInProgress_ has to be
    // tested on wakeup. When the thread is unblocked, it locks the given
    // lock so we have to unlock it on wakeup.
    if (seeksInProgress_ > 0)
        driveReadyCondition_.wait (lock, [this] { return seeksInProgress_ == 0; });

    lock.unlock ();
}

// In situations in which the drive is not ready and a seek command is
// initiated in RLV12::writeWord(), the seek is aborted in
// CmdProcessor::seekCmd(). In that case the number of seeks in progress
// has to be reset.
void RL01_02::setSeekIncomplete ()
{
    // Lock the drive ready mutex
    unique_lock<std::mutex> lock (driveReadyMutex_);
    seeksInProgress_ = 0;
}

void RL01_02::waitForSeekComplete ()
{
    // Lock the drive ready mutex
    unique_lock<std::mutex> lock (driveReadyMutex_);

    // See comment in waitForDriveReady()
    if (seeksInProgress_ > 1)
        driveReadyCondition_.wait (lock, [this] { return seeksInProgress_ == 0; });

    lock.unlock ();
}

// Get the size of the given file in bytes. The size will be the actual file
// size of an existing file and also zero if the file doesn't exist. That's
// not very clean but suffices for now.
size_t RL01_02::fileSize (string filePath) const
{
    try
    {
        return file_size (path (filePath));
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        return 0;
    }
}

bool RL01_02::cartridgeLoaded ()
{
    return cartridge_ != nullptr;
}

void RL01_02::handleOperatorRequest (InputEvent const* event)
{
    if (event->type () == InputEvent::Type::MouseButtonDown &&
        event->button () == InputEvent::Button::Right &&
        cartridgeHandler_ != nullptr)
    {
        cartridgeHandler_->operatorActionRequested (event->mousePosition ().x,
            event->mousePosition ().y);
    }
}
