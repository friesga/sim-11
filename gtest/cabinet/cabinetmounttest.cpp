#include "configdata/cabinetmount/cabinetmount.h"

#include <gtest/gtest.h>

TEST (CabinetMountTest, positionsAreCalculated)
{
    CabinetMount cabinetMount {};

    cabinetMount.addCabinetMount ("device1", 3_ru);
    cabinetMount.addCabinetMount ("device2", 5_ru);
    cabinetMount.addCabinetMount ("device3", 7_ru);

    cabinetMount.addRank ("device1", 0);
    cabinetMount.addRank ("device2", 1);
    cabinetMount.addRank ("device3", 2);

    cabinetMount.calculatePositions ();

    EXPECT_TRUE (cabinetMount.position ("device1") == 3_ru);
    EXPECT_TRUE (cabinetMount.position ("device2") == 8_ru);
    EXPECT_TRUE (cabinetMount.position ("device3") == 15_ru);
}