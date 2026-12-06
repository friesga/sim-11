#ifndef _CABINET_H_
#define _CABINET_H_

#include "rackunit.h"
#include "configdata/h950/h950config/h950config.h"

#include <string>
#include <vector>
#include <map>

// The height of the cabinet is expressed in "rack units"(U).
// See https://en.wikipedia.org/wiki/19-inch_rack and 
// https://en.wikipedia.org/wiki/Rack_unit.
//
class Cabinet
{
public:
    // Definition of the position of a device in a cabinet. The cabinet number
    // is ranking number, the left-most cabinet is cabinet 0. The height of the
    // device in the cabinet is expressed in rack units, measured from the top
    // of the device. 
    //
    struct Position
    {
        size_t cabinetNr;
        RackUnit height;
    };

    Cabinet (const H950Config& cabinetConfig);
    RackUnit height () const;
    RackUnit postionOf (std::string deviceId) const;
    bool addUnit (Cabinet::Position position, RackUnit unitHeight);
    bool sectionOutOfRange (Cabinet::Position position, RackUnit unitHeight) const;
    bool sectionOccupied (Cabinet::Position position, RackUnit unitHeight) const;

private:
    RackUnit cabinetHeight_;
    std::map<std::string, RackUnit> devicePosition_;
    std::vector<bool> sectionOccupied_;
};

using CabinetConfiguration = std::vector<Cabinet>;

#endif // _CABINET_H_