#include "ba11lprocessor.h"
#include "configdata/ba11/ba11l/ba11lconfig/ba11lconfig.h"
#include "configdata/cabinetkeyprocessor/cabinetkeyprocessor.h"

#include <optional>

using std::make_unique;
using std::move;
using std::invalid_argument;
using std::optional;

void BA11_LProcessor::processValue (iniparser::Section::ValueIterator valueIterator)
{
    Process processFunction = valueProcessors[valueIterator->first];

    if (processFunction == nullptr)
        // This exception will be catched and processed in 
        // SectionProcessor::processSection().
        throw std::out_of_range ("Unknown key in BA11-L section");

    (this->*processFunction)(valueIterator->second);
}

void BA11_LProcessor::checkConsistency ()
{}

void BA11_LProcessor::processSubsection (iniparser::Section* subSection)
{}

DeviceConfig BA11_LProcessor::getConfig ()
{
    return ba11_lConfig;
}

void BA11_LProcessor::processId (iniparser::Value value)
{
    ba11_lConfig.id = value.asString ();
}