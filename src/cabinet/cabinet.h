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
    // The concept of a cabinet position, consisting of a cabinet number and
    // a cabinet height, doesn't correspond with the idea of a class
    // Cabinet which describes the layout of a single cabinet. The cabinet
    // number is included in the position to allow for the possibility of
    // multiple cabinets in the future. In the future implementation a
    // cabinet position will be part of a class CabinetConfiguration
    // which will describe the layout of multiple cabinets.
    struct Position
    {
        size_t cabinetNr;
        RackUnit height;
    };

    Cabinet (const H950Config& cabinetConfig);
    RackUnit height () const;
    Cabinet::Position addUnit (std::string deviceId, RackUnit unitHeight);
    bool addUnit (Cabinet::Position position, RackUnit unitHeight);
    bool sectionOutOfRange (RackUnit position, RackUnit unitHeight) const;
    bool sectionOccupied (RackUnit position, RackUnit unitHeight) const;

private:
    RackUnit cabinetHeight_;
    std::map<std::string, RackUnit> devicePosition_;
    std::vector<bool> sectionOccupied_;
};

#endif // _CABINET_H_