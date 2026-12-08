#include "configdata/systemconfig/systemconfig.h"
#include "panel.h"
#include "pdp11/pdp11.h"
#include "trace/trace.h"
#include "cmdlineoptions/cmdlineoptions.h"
#include "logger/logger.h"
#include "configdata/iniprocessor/iniprocessor.h"
#include "sdl/video/sdlwindow/sdlwindow.h"
#include "sdl/audio/sdlaudiosystem/sdlaudiosystem.h"
#include "chrono/simulatorclock/simulatorclock.h"
#include "disk/operator_dialog/SDL/sdlcartridge_handler/sdlcartridge_handler.h"

#include <iostream>
#include <variant>

using std::cerr;
using std::get;

SystemConfig createSystemConfig (const char* const &configFile)
{
    IniProcessor configProcessor;
    iniparser::File ft;

    if (!ft.load (configFile))
        throw invalid_argument ("Error: cannot open file " +
			string (configFile));

    try
    {
        configProcessor.process (ft);
    }
    catch (std::invalid_argument const& except)
    {
        throw invalid_argument ("Error in configuration file: " +
			string (except.what ()));
    }

	return configProcessor.getSystemConfig ();
}

const H950Config* getCabinetConfig (SystemConfig const &systemConfig)
{
	for (auto const& deviceConfig : systemConfig)
	{
		if (holds_alternative<H950Config> (deviceConfig))
			return &get<H950Config> (deviceConfig);
	}
	return nullptr;
}

int main (int argc, char const **argv)
try
{
	// Open log file
	Logger::init ("sim-11.log");

	// Get command line options
	CmdLineOptions cmdLineOptions (argc, argv);

	// Activate the tracing facility when specified on the command line
	if (cmdLineOptions.trace_file)
		trace.activate (cmdLineOptions.trace_file,
			Trace::Category::Debug |
            Trace::Category::RLV12 |
			Trace::Category::Clock |
			Trace::Category::CpuStep);

	SystemConfig systemConfig {};
	unique_ptr<Cabinet> cabinet {nullptr};

	// If a configuration file is specified create the system configuration from
    // that file. The cabinet height is then determined from the configuration.
	// This has to be done before the SDWLWindow is created.
	if (cmdLineOptions.config_file)
	{
		systemConfig = createSystemConfig (cmdLineOptions.config_file);
        cabinet = make_unique<Cabinet> (*getCabinetConfig (systemConfig));
	}
	else
        // No configuration file specified, create a default cabinet
		// configuration. The default cabinet height is 20 rack units.
		cabinet = make_unique<Cabinet> (H950Config {});

	// One rack unit in a cabinet is 19" wide with a height of 1.75 inches. The
	// aspect ratio of a cabinet therefore is 19 / 1.75.
	const double cabinetRatio {19 / 1.75};
	
	// For the dimension of the window we take the width of the window as
    // starting point. The height of the window is then calculated from the
    // width and the aspect ratio of a cabinet.
	static const int windowWidth = 500;
 
    // The height in pixels of one rack unit can be calculated with the
	// following formula:
    // 19 / 1.75 = windowWidth (in px) / pixelsPerRackUnit 
    // which can be tranformed to:
    // pixelsPerRackUnit = windowWidth / cabinetRatio
	const double pixelsPerRackUnit {windowWidth / cabinetRatio};
	int windowHeight {static_cast<int> (cabinet->height () * pixelsPerRackUnit)};
	
	// Set the window initially hidden as configuring the devices may
	// throw an exception.
	SDLWindow sdlWindow {"PDP-11 Console", {100, 100, windowWidth,
		windowHeight}, {Window::Flag::WindowHidden}};

    // Create the audio system to be used by the devices that generate sound
	// Note: the initialization of the sdl audio system takes place in the
	// SDLWindow constructor.
	SDLAudioSystem sdlAudioSystem;

	// Define a CartridgeHandlerFactory to create an SDLCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<SDLCartridgeHandler> (drive);
	};

	// Create a pdp-11 with configured (or default) devices.
	// The devices are created after creation of the window to make sure the
	// devices are destructed befor destruction of the SDLWindow. This prevents
	// a segmentation fault that can occur if the devices access the window's
	// panels.
	PDP_11 pdp11 {cmdLineOptions};

	// If a configuration file is specified create the system configuration from
	// that file and configure the pdp-11 with the devices and parameters as
	// specified in that file. If no file is specified use the default
	// configuration.
	if (cmdLineOptions.config_file)
	{
		pdp11.configureDevices (systemConfig, cabinet.get(), &sdlWindow,
			factory, &sdlAudioSystem);
	}
	else
		pdp11.configureDevices (cabinet.get(), &sdlWindow, factory,
			&sdlAudioSystem);

	// Configuration succeeded and required size of the window is known so it
	// can be shown now.
	sdlWindow.show ();

	// Start the pdp-11. This starts the processor
	pdp11.run();

	// Start rendering the window and processing events
	sdlWindow.handler ();

	SimulatorClock::halt ();

	// Necessary for linux to get the command line prompt on the next line
	std::cout << std::endl;
}
catch (const std::exception& ex)
{
	cerr << ex.what () << '\n';
	return 1;
}


