#include "configdata/cabinetmount/cabinetmount.h"

#include <gtest/gtest.h>

TEST (CabinetMountTest, positionsAreCalculatedWithHeightFirst)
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

TEST (CabinetMountTest, positionsAreCalculatedWithRankingFirst)
{
    CabinetMount cabinetMount {};

    cabinetMount.addRanking ({"device1", "device2", "device3"});

    cabinetMount.mountDevice ("device1", 3_ru);
    cabinetMount.mountDevice ("device2", 5_ru);
    cabinetMount.mountDevice ("device3", 7_ru);

    EXPECT_TRUE (cabinetMount.position ("device1") == 3_ru);
    EXPECT_TRUE (cabinetMount.position ("device2") == 8_ru);
    EXPECT_TRUE (cabinetMount.position ("device3") == 15_ru);
}

TEST (CabinetMountTest, positionsAreCalculatedWithMountOrderReversed)
{
    CabinetMount cabinetMount {};

    cabinetMount.addRanking ({"device1", "device2", "device3"});

    cabinetMount.mountDevice ("device3", 7_ru);
    cabinetMount.mountDevice ("device2", 5_ru);
    cabinetMount.mountDevice ("device1", 3_ru);
    
    EXPECT_TRUE (cabinetMount.position ("device1") == 3_ru);
    EXPECT_TRUE (cabinetMount.position ("device2") == 8_ru);
    EXPECT_TRUE (cabinetMount.position ("device3") == 15_ru);
}

TEST (CabinetMountTest, positionsAreCalculatedWithOrderMixed)
{
    CabinetMount cabinetMount {};
    cabinetMount.mountDevice ("device3", 7_ru);
    cabinetMount.mountDevice ("device2", 5_ru);
    cabinetMount.addRanking ({"device1", "device2", "device3"});
    cabinetMount.mountDevice ("device1", 3_ru);
    
    EXPECT_TRUE (cabinetMount.position ("device1") == 3_ru);
    EXPECT_TRUE (cabinetMount.position ("device2") == 8_ru);
    EXPECT_TRUE (cabinetMount.position ("device3") == 15_ru);
}

TEST (CabinetMountTest, noRankingSpecified)
{
    CabinetMount cabinetMount {};

    cabinetMount.mountDevice ("device1", 3_ru);
    cabinetMount.mountDevice ("device2", 5_ru);
    cabinetMount.mountDevice ("device3", 7_ru);

    // If no ranking is specified all devices are positioned in the
    // order they are mounted
    EXPECT_TRUE (cabinetMount.position ("device1") == 3_ru);
    EXPECT_TRUE (cabinetMount.position ("device2") == 8_ru);
    EXPECT_TRUE (cabinetMount.position ("device3") == 15_ru);
}
