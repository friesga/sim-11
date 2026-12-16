#ifndef _CABINETMOUNT_H_
#define _CABINETMOUNT_H_

#include "rackunit.h"
#include "cabinet/cabinet.h"

#include <vector>
#include <string>

// The class CabinetMount is a base class for DeviceConfig classes, allowing
// them to add and retrieve cabinet mount information.
//
// The position of a device in a cabinet is calculated from the information
// in two sources: the ranking of the devices (as an array of device names
// from bottom to top) in the cabinet configuration and the height of each
// device. The height of the device is specified during the processing of the
// device configuration.
// 
// The class is defined in such a way that the order of addition of ranking
// and devices is insignificant. The position of the devices is (as far as
// possible) (re)calculated after each addition. This leads to overhead during
// the processing of the configurations, but this way the class is
// independent of the order of the sections in the configuration file and the
// implementation of the section processors.
// 
class CabinetMount
{
public:
    static void reset ();
    void mountDevice (std::string deviceId, RackUnit unitHeight);
    void addRanking (std::vector<std::string> ranking);
    RackUnit position (std::string deviceId) const;
    Cabinet::Position position () const;

private:
    // Note that the order of the struct members depends on the 
    // mountDevice() function.
    struct DeviceMount
    {
        std::string deviceId {};
        RackUnit height {0_ru};
        size_t rank {0};
        RackUnit position {0_ru};
    };

    void calculatePositions ();
    size_t getRank (const std::string& deviceId);

    std::string deviceId_;

    static const size_t NoRanking {999};
    // The mountedDevices_ vector holds the cabinet mount information for
    // all devices and therefore has to be static.
    inline static std::vector<DeviceMount> mountedDevices_ {};
    inline static std::vector<std::string> ranking_ {};
};

#endif // _CABINETMOUNT_H_