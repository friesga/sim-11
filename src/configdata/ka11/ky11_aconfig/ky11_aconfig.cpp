#include "ky11_aconfig.h"

const RackUnit KY11_AConfig::unitHeight {6_ru};

KY11_AConfig::KY11_AConfig ()
{
    mountDevice ("KY11-A", unitHeight);
}