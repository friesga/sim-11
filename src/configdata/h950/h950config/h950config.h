#ifndef _H950CONFIG_H_
#define _H950CONFIG_H_

#include "rackunit.h"
#include "devicetype.h"

#include <map>
#include <string>

// The H950 is the bare DEC rack around which other cabinets were built. The
// rack has a height of 42 rack units, but for the time being we consider it
// having a configurable height.
//
struct H950Config : public DeviceType<BusType::None>
{
    H950Config ();
    H950Config (RackUnit height);

    RackUnit cabinetHeight {0_ru};
    std::map<std::string, RackUnit> devicePosition {};
};

#endif // _H950CONFIG_H_