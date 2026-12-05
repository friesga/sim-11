#include "h950processor.h"


void H950Processor::processValue (iniparser::Section::ValueIterator valueIterator)
{
    Process processFunction = valueProcessors[valueIterator->first];

    if (processFunction == nullptr)
        // This exception will be catched and processed in 
        // SectionProcessor::processSection().
        throw std::out_of_range ("Unknown key in H950 section");

    (this->*processFunction)(valueIterator->second);
}

void H950Processor::checkConsistency ()
{}

void H950Processor::processSubsection (iniparser::Section* subSection)
{}

DeviceConfig H950Processor::getConfig ()
{
    return h950Config;
}

void H950Processor::processHeight (iniparser::Value value)
{
	try
	{
		h950Config.cabinetHeight = value.asInt ();
	}
	catch (std::invalid_argument const&)
	{
		throw std::invalid_argument {"Invalid height in H950 section: " + value.asString ()};
	}
}

void H950Processor::processUnits (iniparser::Value value)
{
	try
	{
		h950Config.devicePosition =
			value.asMap ().toMap<std::string, RackUnit> ();
	}
	catch (...)
	{
		throw std::invalid_argument {"Invalid units key in H950 section: " + value.asString ()};
    }
}