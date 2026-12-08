#include "cabinet.h"

#include <stdexcept>

using std::string;
using std::invalid_argument;

Cabinet::Cabinet (const H950Config& cabinetConfig)
    :
    cabinetHeight_ {cabinetConfig.cabinetHeight},
    devicePosition_ {cabinetConfig.devicePosition}
{
    // Set the sections unoccupied
    for (RackUnit unit = 0_ru; unit < cabinetHeight_; ++unit)
        sectionOccupied_.push_back (false);
}

RackUnit Cabinet::height () const
{
    return cabinetHeight_;
}

Cabinet::Position Cabinet::addUnit (string deviceId, RackUnit unitHeight)
{
    auto position = devicePosition_.find (deviceId);
    if (position == devicePosition_.end ())
        throw invalid_argument ("Device not found in cabinet");

    if (sectionOutOfRange (position->second, unitHeight) ||
            sectionOccupied (position->second, unitHeight))
        throw invalid_argument ("Section for " + deviceId + " out of range");

    if (sectionOccupied (position->second, unitHeight))
        throw invalid_argument ("Section for " + deviceId + " occupied");

    for (RackUnit unit = position->second;
            unit > position->second - unitHeight; --unit)
        sectionOccupied_[unit] = true;

    return {0, position->second};
}

// The unit position refers to the position of the top of the unit.
bool Cabinet::addUnit (Cabinet::Position unitPosition,
    RackUnit unitHeight)
{
    if (sectionOutOfRange (unitPosition.height, unitHeight) ||
            sectionOccupied (unitPosition.height, unitHeight))
        return false;

    for (RackUnit unit = unitPosition.height;
            unit > unitPosition.height - unitHeight; --unit)
        sectionOccupied_[unit] = true;

    return true;
}
bool Cabinet::sectionOutOfRange (RackUnit position,
    RackUnit unitHeight) const
{ 
    return (position >= cabinetHeight_ ||
        position - unitHeight + 1 < 0_ru);
}

bool Cabinet::sectionOccupied (RackUnit position,
    RackUnit unitHeight) const
{
    if (sectionOutOfRange (position, unitHeight))
        throw invalid_argument ("Reference outside the cabinet");

    for (RackUnit unit = position; 
        unit > position - unitHeight; --unit)
    {
        if (sectionOccupied_[unit])
            return true;
    }

    return false;
}
