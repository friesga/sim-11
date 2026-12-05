#ifndef _BA11NPROCESSOR_H_
#define _BA11NPROCESSOR_H_

#include "configdata/sectionprocessor/deviceconfigprocessor.h"
#include "configdata/ba11/ba11n/ba11nconfig/ba11nconfig.h"

#include <map>
#include <string>

using std::map;
using std::string;

class BA11_NProcessor : public DeviceConfigProcessor
{
	BA11_NConfig ba11_nConfig;

	// Define Process as a pointer to a BDV11Processor member function
	// with a iniparser::Value argument and returning void.
	typedef void (BA11_NProcessor::*Process)(iniparser::Value);
	
	map<string, Process> valueProcessors =
	{
		{"logo", &BA11_NProcessor::processLogo},
		{"cabinet", &BA11_NProcessor::processCabinet},
		{"id", &BA11_NProcessor::processId},
	};

	map<string, BA11_NConfig::Logo> availableLogos =
	{
		{"PDP-11/03L",     BA11_NConfig::Logo::PDP_1103L},
		{"PDP-11/23",      BA11_NConfig::Logo::PDP_1123},
		{"PDP-11/23+",     BA11_NConfig::Logo::PDP_1123_PLUS}
	};

	void processValue (iniparser::Section::ValueIterator valueIterator) override;
	void checkConsistency () override;
	void processSubsection (iniparser::Section *subSection) override;
	void processLogo (iniparser::Value value);
	void processCabinet (iniparser::Value value);
    void processId (iniparser::Value value);

public:
	DeviceConfig getConfig () override;
};

#endif // !_BA11NPROCESSOR_H_
