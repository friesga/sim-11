#include "cabinetmount.h"

#include <algorithm>

using std::ranges::sort;
using std::vector;
using std::string;

// As the mountedDevices_ and ranking_ vectors are static they have to be
// cleared explcicitly, at least for the correct execution of the unit tests.
//
CabinetMount::CabinetMount ()
{
    mountedDevices_.clear ();
    ranking_.clear ();
}

void CabinetMount::mountDevice (std::string deviceId, RackUnit unitHeight)
{
    mountedDevices_.push_back (DeviceMount {deviceId, unitHeight,
        getRank (deviceId)});

    calculatePositions ();
}

// This function returns the rank of the specified deviceId in the ranking_
// vector or zero if no rank is found (e.g. because the ranking vector has
// not been filled yet). Rankings starts at 1 to be able to discriminate
// between no-ranking and found rankings.
size_t CabinetMount::getRank (const string& deviceId)
{
    // If the ranking_ vector has not been filled yet, the for statement
    // will immediately fall through and zero will be returned.
    for (size_t index = 0; index < ranking_.size (); ++index)
    {
        if (ranking_[index] == deviceId)
            return index + 1;
    }

    return 0;
}

void CabinetMount::addRanking (vector<string> ranking)
{
    ranking_ = ranking;

    for (DeviceMount& device : mountedDevices_)
        device.rank = getRank (device.deviceId);

    calculatePositions ();
}

// The positions are calculate in the following process:
// first the devices are sorted based on their rank in ascending order,
// then the position of each units is calculated consecutively.
//
// For now the position is the top of the device, but this should be
// changed to the bottom of the device.
void CabinetMount::calculatePositions ()
{
    sort (mountedDevices_, [] (const DeviceMount &a, const DeviceMount &b)
    { 
        return a.rank < b.rank; 
    });

    int previousTopPosition {0};

    for (DeviceMount& device : mountedDevices_)
    {

        device.position = previousTopPosition + device.height;
        previousTopPosition = device.position;
    }
}

RackUnit CabinetMount::position (std::string deviceId)
{
    for (DeviceMount& device : mountedDevices_)
    {
        if (device.deviceId == deviceId)
            return device.position;
    }

    return 0_ru;
}