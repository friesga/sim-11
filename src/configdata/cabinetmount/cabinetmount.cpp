#include "cabinetmount.h"

#include <algorithm>

using std::ranges::sort;

void CabinetMount::addCabinetMount (std::string deviceId, RackUnit unitHeight)
{
    cabinetMounts_.push_back (DeviceMount {deviceId, unitHeight});
}

void CabinetMount::addRank (std::string deviceId, size_t rank)
{
    for (DeviceMount& device : cabinetMounts_)
    {
        if (device.deviceId == deviceId)
        {
            device.rank = rank;
            return;
        }
    }
}

// The positions are calculate in the following process:
// first the devices are sorted based on their rank in ascending order,
// then the position of each units is calculated consecutively.
//
// For now the position is the top of the device, but this should be
// changed to the bottom of the device.
void CabinetMount::calculatePositions ()
{
    sort (cabinetMounts_, [] (const DeviceMount &a, const DeviceMount &b)
    { 
        return a.rank < b.rank; 
    });

    int previousTopPosition {0};

    for (DeviceMount& device : cabinetMounts_)
    {

        device.position = previousTopPosition + device.height;
        previousTopPosition = device.position;
    }
}

RackUnit CabinetMount::position (std::string deviceId)
{
    for (DeviceMount& device : cabinetMounts_)
    {
        if (device.deviceId == deviceId)
            return device.position;
    }

    return 0_ru;
}