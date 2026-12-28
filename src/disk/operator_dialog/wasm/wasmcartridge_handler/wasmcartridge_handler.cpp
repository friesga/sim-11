#include "wasmcartridge_handler.h"
#include "../wasmmessagebox/wasmmessagebox.h"

#include <iostream>
#include <optional>
#include <string>

#include <stdio.h>  // For fopen and fread

using std::string;

WASMCartridgeHandler::WASMCartridgeHandler (DiskDrive* diskDrive)
    :
    diskDrive_ (diskDrive)
{}

// The function operationActionRequested is called when the user requests
// an operation on the cartridge, such as loading or unloading it.
//
// The function gets the coordinates of the mouse click to open the popup
// menu at that position. This way this class is independent of SDL.
//
void WASMCartridgeHandler::operatorActionRequested (int x, int y)
{
    popupMenu_.open (x, y);
}

void WASMCartridgeHandler::menuItemSelected (const MenuOption* menuOption)
{
    switch (static_cast<OperatorAction> (menuOption->value ()))
    {
        case OperatorAction::UnloadCartridge:
            unloadCartridge ();
            break;

        case OperatorAction::LoadCartridge:
            loadCartridge ();
            break;

        case OperatorAction::LoadBlankCartridge:
            loadBlankCartridge ();
            break;

        case OperatorAction::DownloadCartridge:
            downloadCartridge ();
            break;

        case OperatorAction::None:
            std::cerr << "No option selected\n";
            break;
    }
}

void WASMCartridgeHandler::loadCartridge ()
{
    switch (diskDrive_->driveState ())
    {
        case DiskDrive::State::NoCartridgeLoaded:
            dialog_.uploadFileDialog ([this] (WASMFileDialog::File* file)
                {this->fileSelected (file); });
            break;

        case DiskDrive::State::NoPower:
             messageBox_.open ("Apply power before the cartridge can be loaded");
             break;

        case DiskDrive::State::CartridgeLoaded_SpindleStopped:
             messageBox_.open ("Unload cartridge before loading another cartridge");
             break;

        case DiskDrive::State::CartridgeLoaded_DriveSpunUp:
             messageBox_.open ("Spin down and unload cartridge before loading another cartridge");
             break;

        default:
            messageBox_.open ("Unknown error on loading of cartridge");
            break;
    }
}

void WASMCartridgeHandler::loadBlankCartridge ()
{
    if (!diskDrive_->loadBlankCartridge ())
    {
        messageBox_.open ("Error on loading a blank cartridge");
        return;
    }

    if (diskDrive_->requiresConfirmation ())
        messageBox_.open ("Blank cartridge has been loaded");
}

void WASMCartridgeHandler::fileSelected (WASMFileDialog::File* selectedFile)
{
    if (selectedFile->size () > diskDrive_->capacity ())
    {
        messageBox_.open ("The size of the selected file exceeds the drive capacity");
        return;
    }

    if (selectedFile->size () < diskDrive_->capacity ())
    {
        // Set the selected file for use by preUploadFilemessageBox. This will
        // call uploadFile() with the selected file as parameter.
        selectedFile_ = selectedFile;

        preUploadFilemessageBox_.open ("Warning: The file size is less than the drive capacity.\n\
The image may not be suitable for the drive and might be clobbered.");
        return;
    }

    uploadFile (selectedFile);
}

void WASMCartridgeHandler::uploadFile (WASMFileDialog::File* selectedFile)
{
    uploadedFileName_ = "/"+ selectedFile->name ();

    dialog_.copyToMemfs (selectedFile, uploadedFileName_,
        [this] (bool success) {this->uploadCompleted (success); });
}

void WASMCartridgeHandler::uploadCompleted (bool success)
{
    if (success && fileExists (uploadedFileName_) &&
        diskDrive_->loadCartridge (uploadedFileName_))
            messageBox_.open ("Upload succeeded");
    else
        messageBox_.open ("Upload failed");
}

void WASMCartridgeHandler::unloadCartridge ()
{
    switch (diskDrive_->driveState ())
    {
        case DiskDrive::State::CartridgeLoaded_SpindleStopped:
            if (diskDrive_->unloadCartridge ())
            {
                if (diskDrive_->requiresConfirmation ())
                    messageBox_.open ("Cartridge has been unloaded");
            }
            else
                messageBox_.open ("Cartridge could not be unloaded");
            break;

        case DiskDrive::State::NoPower:
             messageBox_.open ("Apply power before the cartridge can be unloaded");
             break;

        case DiskDrive::State::NoCartridgeLoaded:
             messageBox_.open ("No cartridge to be unloaded");
             break;

        case DiskDrive::State::CartridgeLoaded_DriveSpunUp:
             messageBox_.open ("Spin down disk before unloading the cartridge");
             break;

        default:
            messageBox_.open ("Unknown error on unloading of cartridge");
            break;
    }
}

void WASMCartridgeHandler::downloadCartridge ()
{
    switch (diskDrive_->driveState ())
    {
        case DiskDrive::State::CartridgeLoaded_SpindleStopped:
            [[fallthrough]];

        case DiskDrive::State::NoPower:
        {
            const string cartridgeFileName = diskDrive_->cartridgeFileName ();

            if (!cartridgeFileName.empty () && fileExists (cartridgeFileName))
            {
                dialog_.downloadFileDialog (cartridgeFileName,
                    [this] (WASMFileDialog::DownloadResult result) {this->downloadCompleted (result); });
            }
            break;
        }
            
        case DiskDrive::State::NoCartridgeLoaded:
             messageBox_.open ("No cartridge to be downloaded");
             break;

        case DiskDrive::State::CartridgeLoaded_DriveSpunUp:
             messageBox_.open ("Spin down disk before downloading the cartridge");
             break;

        default:
            messageBox_.open ("Unknown error on downloading of cartridge");
            break;
    }

}

void WASMCartridgeHandler::downloadCompleted (WASMFileDialog::DownloadResult result)
{
    if (result == WASMFileDialog::DownloadResult::Completed ||
            result == WASMFileDialog::DownloadResult::Started)
        std::cerr << "Download completed\n";
    else if (result == WASMFileDialog::DownloadResult::Failed)
        std::cerr << "File could not be downloaded\n"; 
}

bool WASMCartridgeHandler::fileExists (const std::string& fileName)
{
    FILE* pFile = fopen (fileName.c_str (), "r");
    if (pFile == NULL)
        return false;

    fclose (pFile);
    return true;
}

