#ifndef _BA11NCONFIG_H_
#define _BA11NCONFIG_H_

#include "devicetype.h"
#include "cabinet/cabinet.h"
#include "configdata/cabinetmount/cabinetmount.h"

#include <memory>

#include <optional>

using std::optional;
using std::nullopt;

struct BA11_NConfig : public DeviceType<BusType::QBus>, CabinetMount
{
    BA11_NConfig ();
    BA11_NConfig (Cabinet::Position cabinetPosition);

    // Definition of the available front cover logo's. The logo has no
    // part number and there are no separate BA11-N versions for PDP-11/03's
    // and PDP-11/23's, but the logo is separate item as defined in the
    // BA11-N parts list (EK-BA11N-UG-001).
    enum class Logo
    {
        PDP_1103L,
        PDP_1123,
        PDP_1123_PLUS
    };

    Logo logo {Logo::PDP_1103L};
    optional<Cabinet::Position> cabinetPosition {nullopt};

    // The BA11-N has a height of three rack units
    static const RackUnit unitHeight;
};

#endif // !_BA11NCONFIG_H_
