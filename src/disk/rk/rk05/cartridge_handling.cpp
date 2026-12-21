#include "rk05.h"

#include <array>

using std::string;
using std::array;

// This file contains the functions required by the diskdrive interface
// to facilitate the handling (i.e. the loading and unloading) of cartridges
// for the diskdrive.

bool RK05::unloadCartridge ()
{
    if (driveState () != DiskDrive::State::CartridgeLoaded_SpindleStopped)
        return false;

    cartridge_ = nullptr;
    audioPlayer_->play ({{"Unload cartridge.wav", PlaybackMode::OneShot}});
    driveSystem_->show (Front::State::Primary);
    stateMachine_->dispatch (UnloadedCartridge {});
    return true;
}

bool RK05::loadCartridge (string fileName)
{
    if (driveState () != DiskDrive::State::NoCartridgeLoaded)
        return false;

    cartridge_ = Cartridge::create (fileName, RKTypes::rk05Geometry_,
        Cartridge::OpenMode::ReadWrite);

    if (cartridge_ == nullptr)
        return false;
    
    audioPlayer_->play ({{"Load cartridge.wav", PlaybackMode::OneShot}});
    driveSystem_->show (Front::State::Secondary);
    stateMachine_->dispatch (LoadedCartridge {});
    return true;
}

bool RK05::loadScratchCartridge ()
{
    if (driveState () != DiskDrive::State::NoCartridgeLoaded)
        return false;

    cartridge_ = Cartridge::create ("scratch.dsk", RKTypes::rk05Geometry_,
        Cartridge::OpenMode::NewFile);

    if (cartridge_ == nullptr)
        return false;
    
    audioPlayer_->play ({{"Load cartridge.wav", PlaybackMode::OneShot}});
    driveSystem_->show (Front::State::Secondary);
    stateMachine_->dispatch (LoadedCartridge {});
    return true;
}

DiskDrive::State RK05::driveState ()
{
    return driveStateMapping_[static_cast<size_t> (stateMachine_->currentState ().index ())];
}

// For a RK05 no confirmation of the result of loading and unloading a
// cartridge is required.
bool RK05::requiresConfirmation ()
{
    return false;
}

string RK05::cartridgeFileName () const
{
    return (cartridge_ != nullptr) ? cartridge_->attachedFileName () : "";
}

size_t RK05::capacity () const
{
    return RKTypes::driveCapacity;
}