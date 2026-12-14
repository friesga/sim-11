#include "configdata/cabinetmount/cabinetmount.h"

#include <gtest/gtest.h>

TEST (CabinetMountTest, positionsAreCalculated)
{
    CabinetMount cabinetMount {};

    cabinetMount.mountDevice ("device1", 3_ru);
    cabinetMount.mountDevice ("device2", 5_ru);
    cabinetMount.mountDevice ("device3", 7_ru);

    cabinetMount.addRanking ({"device1", "device2", "device3"});

    EXPECT_TRUE (cabinetMount.position ("device1") == 3_ru);
    EXPECT_TRUE (cabinetMount.position ("device2") == 8_ru);
    EXPECT_TRUE (cabinetMount.position ("device3") == 15_ru);
}

