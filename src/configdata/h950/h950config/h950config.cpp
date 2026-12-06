#include "h950config.h"

H950Config::H950Config ()
    :
    cabinetHeight {0_ru}
{}

H950Config::H950Config (RackUnit height)
    :
    cabinetHeight {height}
{}