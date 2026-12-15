#include "configdata/systemconfig/systemconfig.h"
#include "configdata/iniprocessor/iniprocessor.h"
#include "configdata/deviceconfig/deviceconfig.h"
#include "configdata/ba11/ba11l/ba11lconfig/ba11lconfig.h"
#include "rackunit.h"

#include <fstream>	
#include <gtest/gtest.h>


TEST (CabinetConfigTest, cabinetPositionIsCalculated)
{
	iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"height = 50\n"
		"units = BA11-L, BA11-N, RK05-0, RL02-0, RL01-1\n"
		"[BA11-L]\n"
		"cabinet = 0/0\n"
		"[BA11-N]\n"
		"cabinet = 0/0\n"
		"[RK11-D]\n"
		"units = 1\n"
		"[RK11-D.RK05]\n"
		"cabinet = 0/0\n"
		"unit = 0\n"
		"[RL11]\n"
		"units = 2\n"
		"[RL11.RL02]\n"
		"unit = 0\n"
		"cabinet = 0/16\n"
		"[RL11.RL01]\n"
		"unit = 1\n"
		"cabinet = 0/16\n"
		"[KA11]\n"
		"[KA11.KY11-A]\n"
		"cabinet = 0/5\n";

	stream >> ft;

	IniProcessor iniProcessor;
	EXPECT_NO_THROW (iniProcessor.process (ft));

	SystemConfig systemConfig =
		iniProcessor.getSystemConfig ();

	// The only device type in this testset is the BA11-N so if that's
	// not correct the following tests will fail too.
	ASSERT_TRUE (holds_alternative<BA11_LConfig> (systemConfig[0]));

	// The device's type is BA11_N so the configuration is a BA11_NConfig object
	BA11_LConfig ba11_lConfig = get<BA11_LConfig> (systemConfig[0]);

	EXPECT_TRUE (ba11_lConfig.position ("BA11-L") == 3_ru);
	EXPECT_TRUE (ba11_lConfig.position ("BA11-N") == 6_ru);
	EXPECT_TRUE (ba11_lConfig.position ("RK05-0") == 12_ru);
	EXPECT_TRUE (ba11_lConfig.position ("RL02-0") == 18_ru);
	EXPECT_TRUE (ba11_lConfig.position ("RL01-1") == 24_ru);
	EXPECT_TRUE (ba11_lConfig.position ("KY11-A") == 30_ru);
}
