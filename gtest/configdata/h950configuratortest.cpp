#include "configdata/systemconfig/systemconfig.h"
#include "configdata/iniprocessor/iniprocessor.h"
#include "configdata/h950/h950config/h950config.h"

#include <fstream>	
#include <gtest/gtest.h>

TEST (H950ConfiguratorTest, cabinetHeightAccepted)
{
    iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"height = 10\n";
	stream >> ft;

	IniProcessor iniProcessor;
	EXPECT_NO_THROW (iniProcessor.process (ft)); 

	SystemConfig systemConfig = 
		iniProcessor.getSystemConfig ();

	// The only device type in this testset is the H950 so if that's
	// not correct the following tests will fail too.
	ASSERT_TRUE (holds_alternative<H950Config> (systemConfig[0]));

	// The device's type is H950 so the configuration is a H950Config object
	H950Config h950Config = get<H950Config> (systemConfig[0]);

	EXPECT_EQ (h950Config.cabinetHeight, 10);
}

TEST (H950ConfiguratorTest, invalidHeightThrows)
{
    iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"height = XXX";
	stream >> ft;

	IniProcessor iniProcessor;

	try
	{
		iniProcessor.process (ft);
		FAIL();
	}
	catch (std::invalid_argument const &except)
	{
		EXPECT_STREQ (except.what(), "Invalid height in H950 section: XXX");
	}
	catch (...)
	{
		FAIL();
	}
}

TEST (H950ConfiguratorTest, invalidOptionThrows)
{
    iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"invalid_option = 10";
	stream >> ft;

	IniProcessor iniProcessor;

	try
	{
		iniProcessor.process (ft);
		FAIL();
	}
	catch (std::invalid_argument const &except)
	{
		EXPECT_STREQ (except.what(), "Unknown key in section H950: invalid_option");
	}
	catch (...)
	{
		FAIL();
	}
}

TEST (H950ConfiguratorTest, unitsAccepted)
{
    iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"units = device-1:0, device-2:1, device-3:2\n";
	stream >> ft;

	IniProcessor iniProcessor;
	EXPECT_NO_THROW (iniProcessor.process (ft)); 

	SystemConfig systemConfig = 
		iniProcessor.getSystemConfig ();

	// The only device type in this testset is the H950 so if that's
	// not correct the following tests will fail too.
	ASSERT_TRUE (holds_alternative<H950Config> (systemConfig[0]));

	// The device's type is H950 so the configuration is a H950Config object
	H950Config h950Config = get<H950Config> (systemConfig[0]);

	EXPECT_EQ (h950Config.devicePosition.size (), 3);
    EXPECT_EQ (h950Config.devicePosition["device-1"], 0);
	EXPECT_EQ (h950Config.devicePosition["device-2"], 1);
	EXPECT_EQ (h950Config.devicePosition["device-3"], 2);
}

TEST (H950ConfiguratorTest, invalidUnitsThrow)
{
    iniparser::File ft;
	std::stringstream stream;
	stream << "[H950]\n"
		"units = device:xx";
	stream >> ft;

	IniProcessor iniProcessor;

	try
	{
		iniProcessor.process (ft);
		FAIL();
	}
	catch (std::invalid_argument const &except)
	{
		EXPECT_STREQ (except.what(), "Invalid units key in H950 section: device:xx");
	}
	catch (...)
	{
		FAIL();
	}
}