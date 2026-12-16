#include "configdata/systemconfig/systemconfig.h"
#include "configdata/iniprocessor/iniprocessor.h"
#include "configdata/deviceconfig/deviceconfig.h"
#include "configdata/ba11/ba11l/ba11lconfig/ba11lconfig.h"
#include "rackunit.h"
#include "overloaded.h"

#include <fstream>	
#include <variant>
#include <gtest/gtest.h>


TEST (CabinetConfigTest, cabinetPositionIsCalculated)
{
	// The CabinetMount static vectors have to be cleared to avoid
	// taking over the effects of a previous test.
	CabinetMount::reset ();

	iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"height = 50\n"
		"units = BA11-L, BA11-N, RK05-0, RL02-0, RL01-1\n"
		"[BA11-L]\n"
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

	// The systemConfig will hold a H950Config, BA11_LConfig, BA11_NConfig,
	// RK05Config, KY11_A and two RLUnitConfig objects in alphabetical
	// order.
	ASSERT_TRUE (holds_alternative<BA11_LConfig> (systemConfig[0]));
	BA11_LConfig ba11_lConfig = get<BA11_LConfig> (systemConfig[0]);
	EXPECT_TRUE (ba11_lConfig.position ().height == 2_ru);

	ASSERT_TRUE (holds_alternative<BA11_NConfig> (systemConfig[1]));
	BA11_NConfig ba11_nConfig = get<BA11_NConfig> (systemConfig[1]);
	EXPECT_TRUE (ba11_nConfig.position ().height == 5_ru);

	ASSERT_TRUE (holds_alternative<KA11Config> (systemConfig[3]));
	KA11Config ka11Config = get<KA11Config> (systemConfig[3]);
	KY11_AConfig ky11_aConfig = ka11Config.ky11_aConfig_.value ();
	EXPECT_TRUE (ky11_aConfig.position ().height == 29_ru);

	ASSERT_TRUE (holds_alternative<RK11DConfig> (systemConfig[4]));
	RK11DConfig rk11dConfig = get<RK11DConfig> (systemConfig[4]);
	EXPECT_TRUE (rk11dConfig.rk05Config[0].value ().position ().height == 11_ru);

	ASSERT_TRUE (holds_alternative<RL11Config> (systemConfig[5]));
	RL11Config rl11Config = get<RL11Config> (systemConfig[5]);
	EXPECT_TRUE (rl11Config.common.rlUnitConfig[0].value ().position ().height == 17_ru);
	EXPECT_TRUE (rl11Config.common.rlUnitConfig[1].value ().position ().height == 23_ru);
}
