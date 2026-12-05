#ifndef _H950PROCESSOR_H_
#define _H950PROCESSOR_H_

#include <map>

#include "configdata/sectionprocessor/deviceconfigprocessor.h"
#include "configdata/h950/h950config/h950config.h"

class H950Processor : public DeviceConfigProcessor
{
	H950Config h950Config;

	// Define Process as a pointer to a H950ConfigProcessor member function
	// with a iniparser::Value argument and returning void.
	typedef void (H950Processor::* Process)(iniparser::Value);

	std::map<string, Process> valueProcessors =
	{
		{"height", &H950Processor::processHeight},
		{"units",  &H950Processor::processUnits},
	};

	void processValue (iniparser::Section::ValueIterator valueIterator) override;
	void checkConsistency () override;
	void processSubsection (iniparser::Section* subSection) override;
	void processHeight (iniparser::Value value);
	void processUnits (iniparser::Value value);

public:
	DeviceConfig getConfig () override;
};


#endif // !_H950PROCESSOR_H_