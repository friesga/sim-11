#ifndef _H950CONFIG_H_
#define _H950CONFIG_H_

#include "rackunit.h"
#include "configdata/cabinetmount/cabinetmount.h"

#include <vector>
#include <string>

// The H950 is the bare DEC rack around which other cabinets were built. The
// rack has a height of 42 rack units, but for the time being we consider it
// having a configurable height.
//
struct H950Config : public DeviceType<BusType::None>, public CabinetMount
{
    RackUnit cabinetHeight {0_ru};
};

#endif // _H950CONFIG_H_