#include "ba11nprocessor.h"
#include "configdata/ba11/ba11n/ba11nconfig/ba11nconfig.h"
#include "configdata/cabinetkeyprocessor/cabinetkeyprocessor.h"

#include <optional>

using std::make_unique;
using std::move;
using std::invalid_argument;
using std::optional;

void BA11_NProcessor::processValue (iniparser::Section::ValueIterator valueIterator)
{
    Process processFunction = valueProcessors[valueIterator->first];

	if (processFunction == nullptr)
        // This exception will be catched and processed in 
        // SectionProcessor::processSection().
		throw std::out_of_range ("Unknown key in BA11-N section");

    (this->*processFunction)(valueIterator->second);
}

// Check the consistency of the configuration of the BA11-N. A valid cabinet
// position has to be specified.
void BA11_NProcessor::checkConsistency ()
{
    if (!ba11_nConfig.cabinetPosition.has_value ())
        throw invalid_argument {"Cabinet position not specified in BA11-N section"};
}

void BA11_NProcessor::processSubsection (iniparser::Section *subSection)
{}

DeviceConfig BA11_NProcessor::getConfig ()
{
	return ba11_nConfig;
}

void BA11_NProcessor::processLogo (iniparser::Value value)
{
	map<string, BA11_NConfig::Logo>::iterator iter;

    if ((iter = availableLogos.find (value.asString ())) != 
            availableLogos.end ())
        ba11_nConfig.logo = iter->second;
    else
        throw invalid_argument {"Unavailable BA11-N logo selected"};
}

void BA11_NProcessor::processCabinet (iniparser::Value value)
{
    optional <Cabinet::Position> cabinetPosition =
        CabinetKeyProcessor::processCabinetKey (value);

    if (!cabinetPosition.has_value ())
        throw invalid_argument {"Invalid BA11-N cabinet position specified"};

    ba11_nConfig.cabinetPosition = cabinetPosition;
}

void BA11_NProcessor::processId (iniparser::Value value)
{
    ba11_nConfig.id = value.asString ();
}