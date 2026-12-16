#include "cabinetmount.h"

#include <algorithm>

using std::ranges::sort;
using std::vector;
using std::string;

// The reset() function is added for use in the unit tests. As the
// mountedDevices_ and ranking_ vectors are static they have to be cleared
// explcicitly in between unit tests.
//
void CabinetMount::reset ()
{
    mountedDevices_.clear ();
    ranking_.clear ();
}

void CabinetMount::mountDevice (std::string deviceId, RackUnit unitHeight)
{
    deviceId_ = deviceId;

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
            return index;
    }

    return NoRanking;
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

    // Device positions start a rack unit zero
    int previousTopPosition {-1};

    // First calculate the position of the ranked devices
    for (DeviceMount& device : mountedDevices_)
    {
        device.position = previousTopPosition + device.height;
        previousTopPosition = device.position;
    }
}

// This version of the position function is used by the unit tests.
RackUnit CabinetMount::position (std::string deviceId) const
{
    for (DeviceMount& device : mountedDevices_)
    {
        if (device.deviceId == deviceId)
            return device.position;
    }

    return 0_ru;
}

// For now just one cabinet is supported
Cabinet::Position CabinetMount::position () const
{
    for (DeviceMount& device : mountedDevices_)
    {
        if (device.deviceId == deviceId_)
            return {0, device.position};
    }

    return {0, 0_ru};
}