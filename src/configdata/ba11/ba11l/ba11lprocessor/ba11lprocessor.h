#ifndef _BA11LPROCESSOR_H_
#define _BA11LPROCESSOR_H_

#include "configdata/sectionprocessor/deviceconfigprocessor.h"
#include "configdata/ba11/ba11l/ba11lconfig/ba11lconfig.h"

#include <map>
#include <string>

using std::map;
using std::string;

class BA11_LProcessor : public DeviceConfigProcessor
{
	BA11_LConfig ba11_lConfig;

	void processValue (iniparser::Section::ValueIterator valueIterator) override;
	void checkConsistency () override;
	void processSubsection (iniparser::Section* subSection) override;

public:
	DeviceConfig getConfig () override;
};

#endif // !_BA11LPROCESSOR_H_
