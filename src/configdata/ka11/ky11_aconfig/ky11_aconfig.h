#ifndef _KY11ACONFIG_H_
#define _KY11ACONFIG_H_

#include "cabinet/cabinet.h"
#include "types.h"
#include "configdata/cabinetmount/cabinetmount.h"

struct KY11_AConfig : public CabinetMount
{
    KY11_AConfig ();

    u16 switchRegister {0};

    // The KY11-A panel  has a height of 10.5 inch, i.e. six rack units.
    // The unit height is defined as a static constant to allow the KY11_A
    // struct to be copied with the default copy constructor.
    static const RackUnit unitHeight;
};

#endif // _KY11ACONFIG_H_