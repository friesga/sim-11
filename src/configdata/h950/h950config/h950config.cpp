#include "h950config.h"

// The default cabinet height is 20 rack units. This value is used when
// no configuration file is specified or when the configuration file does
// not specify a cabinet height.
H950Config::H950Config ()
    :
    cabinetHeight {20_ru}
{}

H950Config::H950Config (RackUnit height)
    :
    cabinetHeight {height}
{}