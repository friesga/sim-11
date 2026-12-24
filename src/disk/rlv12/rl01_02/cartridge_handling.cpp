#include "rl01_02.h"
#include "../rlv12const.h"

using std::string;
using std::function;

// This file contains the functions required by the diskdrive interface
// to facilitate the handling (i.e. the loading and unloading) of cartridges
// for the diskdrive.

bool RL01_02::unloadCartridge ()
{
    if (driveState () != DiskDrive::State::CartridgeLoaded_SpindleStopped)
        return false;

    cartridge_ = nullptr;
    stateMachine_->dispatch (UnloadedCartridge {});
    return true;
}

bool RL01_02::loadCartridge (string fileName)
{
    return handleCartridgeLoading ([&fileName, this] ()
    {
        return Cartridge::create (fileName, geometry_,
            Cartridge::OpenMode::ReadWrite);
    });
}

bool RL01_02::loadScratchCartridge ()
{
    bool cartridgeCreated = handleCartridgeLoading ([this] ()
    {
        return Cartridge::create ("scratch.dsk", geometry_,
            Cartridge::OpenMode::NewFile);
    });

    if (cartridgeCreated)
        cartridge_->createBadBlockTable ();

    return cartridgeCreated;
}

bool RL01_02::handleCartridgeLoading (function<std::unique_ptr<Cartridge> ()> createCartridge)
{
    if (driveState () != DiskDrive::State::NoCartridgeLoaded)
        return false;

    cartridge_ = createCartridge ();

    if (cartridge_ == nullptr)
        return false;

    stateMachine_->dispatch (LoadedCartridge {});
    return true;
}

DiskDrive::State RL01_02::driveState ()
{
    return driveStateMapping_[static_cast<size_t> (stateMachine_->currentState ().index ())];
}

// A RL01/02 requires confirmation of the result of loading and unloading a
// cartridge as the result is not visible on the front.
bool RL01_02::requiresConfirmation ()
{
    return true;
}

string RL01_02::cartridgeFileName () const
{
    return (cartridge_ != nullptr) ? cartridge_->attachedFileName () : "";
}

size_t RL01_02::capacity () const
{
    return (driveType_ == DriveType::RL01) ? 
        RLV12const::RL01capacity : RLV12const::RL02capacity;
}