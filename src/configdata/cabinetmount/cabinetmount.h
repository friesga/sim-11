#ifndef _CABINETMOUNT_H_
#define _CABINETMOUNT_H_

#include "rackunit.h"

#include <vector>
#include <string>

// The class CabinetMount is a base class for DeviceConfig classes, allowing
// them to add and retrieve cabinet mount information.
//
// The composition of the cabinet mount information is performed in two steps:
// first the config processors add DeviceMount information, consisting of
// the deviceId and the height of the unit. After all config processors
// have added their device mount information, the unit order as specified
// in the cabinet units key is added and the unit positions are
// calculated. The position of a device can then be retrieved with the
// device id.
//
class CabinetMount
{
public:
    void addCabinetMount (std::string deviceId, RackUnit unitHeight);
    void addRank (std::string, size_t rank);
    void calculatePositions ();
    RackUnit position (std::string deviceId);

private:
    // Note that the order of the struct members depends on the 
    // addCabinetMount() function.
    struct DeviceMount
    {
        std::string deviceId {};
        RackUnit height {0_ru};
        size_t rank {0};
        RackUnit position {0_ru};
    };

    // The cabinetMounts_ vector holds the cabinet mount information for
    // all devices and therefore has to be static.
    inline static std::vector<DeviceMount> cabinetMounts_ {};
};

#endif // _CABINETMOUNT_H_