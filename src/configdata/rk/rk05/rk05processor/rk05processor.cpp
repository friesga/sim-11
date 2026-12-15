#include "rk05processor.h"
#include "configdata/rk/rk05/rk05config/rk05config.h"
#include "configdata/cabinetkeyprocessor/cabinetkeyprocessor.h"

#include <utility>

using std::make_unique;
using std::move;
using std::invalid_argument;
using std::to_string;

RK05Processor::RK05Processor (iniparser::Section* subSection)
{
	processType (subSection->name ());
}

void RK05Processor::processType (iniparser::Value value)
{
	if (value.asString () != "RK05")
        throw std::invalid_argument {"Invalid device type for RK11-D: " + value.asString ()};
}

void RK05Processor::processValue (iniparser::Section::ValueIterator valueIterator)
{
	Process processFunction = valueProcessors[valueIterator->first];

	if (processFunction == nullptr)
		// This exception will be catched and processed in 
		// SectionProcessor::processSection().
		throw std::out_of_range ("Unknown key in RK05 section");

	(this->*processFunction)(valueIterator->second);
}

void RK05Processor::processUnitNumber (iniparser::Value value)
{
	try
	{
		rk05Config.unitNumber = value.asInt ();
	}
	catch (std::invalid_argument const&)
	{
		throw std::invalid_argument {"Invalid unit number: " + value.asString ()};
	}
}

#ifdef _WIN32
static const string systemType {"Windows"};
#else
static const string systemType {"Linux"};
#endif

// Get filename as a string from the given Value.
// The file name has to be specified as a system-independent string or
// as a map in the format "Windows:filename, Linux:filename".
void RK05Processor::processFileName (iniparser::Value value)
{
	iniparser::Map aMap = value.asMap ();

	// If no system-specific filename is found in the given value map,
	// the unqualified name is returned
	rk05Config.fileName =
		aMap.getValue (iniparser::Value (systemType),
			aMap.getValue (iniparser::Value (""))).asString ();
}

void RK05Processor::processNewFile (iniparser::Value value)
{
	rk05Config.newFile = value.asBool ();
}

void RK05Processor::processWriteProtect (iniparser::Value value)
{
	rk05Config.writeProtect = value.asBool ();
}

void RK05Processor::processCabinet (iniparser::Value value)
{
	rk05Config.cabinetPosition =
		CabinetKeyProcessor::processCabinetKey (value);
}

void RK05Processor::processSpinUpTime (iniparser::Value value)
{
	rk05Config.spinUpTime = value.asInt ();
}

// Check the consistency of the configuration of a RL unit.  A valid cabinet
// position has to be specified.
// This function is called after completion of the processing of the section.
// All configuration information is now present so we now can mount the
// device in the cabinet.
void RK05Processor::checkConsistency ()
{
	if (!rk05Config.cabinetPosition.has_value ())
		throw invalid_argument {"Cabinet position not specified in RK05 section"};

	rk05Config.mountDevice ("RK05-" + to_string (rk05Config.unitNumber), rk05Config.unitHeight);
}

void RK05Processor::processSubsection (iniparser::Section* subSection)
{}

RK05Config RK05Processor::getConfig ()
{
	return rk05Config;
}