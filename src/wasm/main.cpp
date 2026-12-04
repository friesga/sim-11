#include "configdata/systemconfig/systemconfig.h"
#include "panel.h"
#include "pdp11/pdp11.h"
#include "trace/trace.h"
#include "cmdlineoptions/cmdlineoptions.h"
#include "logger/logger.h"
#include "configdata/iniprocessor/iniprocessor.h"
#include "sdl/video/sdlwindow/sdlwindow.h"
#include "chrono/simulatorclock/simulatorclock.h"
#include "ba11/ba11_n/ba11_n.h"
#include "configdata/ba11/ba11n/ba11nconfig/ba11nconfig.h"
#include "sdl/audio/sdlaudiosystem/sdlaudiosystem.h"
#include "disk/operator_dialog/wasm/wasmcartridge_handler/wasmcartridge_handler.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <emscripten.h>
#include <html5.h>
#include <iostream>
#include <memory>
#include <variant>

using std::get;

std::unique_ptr<SDLWindow> sdlWindow;

SystemConfig createSystemConfig (const char* const& configFile)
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

RackUnit getCabinetHeight (SystemConfig const &systemConfig)
{
	for (auto const& deviceConfig : systemConfig)
	{
        if (holds_alternative<H950Config> (deviceConfig))
            return (get<H950Config> (deviceConfig)).cabinetHeight;
	}
	return 0_ru;
}

EM_JS (void, resizePdp11Window, (int width, int height),
{
    const win = window.pdp11Window;

    const extraWidth =
        win.window.offsetWidth - win.body.clientWidth;
    const extraHeight =
        win.window.offsetHeight - win.body.clientHeight;

    win.resize(width + extraWidth, height + extraHeight);
});

static void renderLoop ()
{
    sdlWindow->wasmLoop ();
}

int main (int argc, char const** argv)
{
    // Get command line options
    CmdLineOptions cmdLineOptions (argc, argv);

    RackUnit cabinetHeight {0_ru};
	SystemConfig systemConfig {};

	// If a configuration file is specified create the system configuration from
    // that file. The cabinet height is then determined from the configuration.
	// This has to be done before the SDWLWindow is created.
	if (cmdLineOptions.config_file)
	{
		systemConfig = createSystemConfig (cmdLineOptions.config_file);
		cabinetHeight = getCabinetHeight (systemConfig);
	}

    // The default cabinet height is 20 rack units. If no configuration file is
	// specified or if the configuration file does not specify a cabinet height
    // then the default height is used.
	if (cabinetHeight == 0_ru)
        cabinetHeight = 20_ru;

    if (!SDL_Init (SDL_INIT_VIDEO))
    {
       throw runtime_error ("SDL could not be initialized SDL error: " +
            string (SDL_GetError ()));
    }

    if (!TTF_Init ())
    {
       throw runtime_error ("TTF could not be initialized SDL error: " +
            string (SDL_GetError ()));
    }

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
	int windowHeight {static_cast<int> (cabinetHeight * pixelsPerRackUnit)};

    // Set dimensions of the canvas element in the HTML page and the WinBox
    // to the required size.
    emscripten_set_canvas_element_size ("#canvas", windowWidth, windowHeight);
    emscripten_set_element_css_size ("#canvas", windowWidth, windowHeight);
    resizePdp11Window (windowWidth, windowHeight);

    // Limit SDL3 keyboard handling to the canvas so it will not conflict with
    // the keyboard handling by xterm.js. The effect if this call is omitted
    // is that keypress events will not be passed on to the browser which is
    // caused by a emscripten_set_keypress_callback() call in the SDL3 code.
    SDL_SetHint (SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");

    sdlWindow = std::make_unique<SDLWindow> ("sim-11",
        Frame {100, 100, windowWidth, windowHeight},
        std::set<Window::Flag> {Window::Flag::WindowHidden});

    Qbus* bus = new Qbus ();

    // Create a pdp-11 with configured (or default) devices.
    // The devices are created after creation of the window to make sure the
    // devices are destructed befor destruction of the SDLWindow. This prevents
    // a segmentation fault that can occur if the devices access the window's
    // panels.
    PDP_11 pdp11 {cmdLineOptions};

    // Create the audio system to be used by the devices that generate sound
    // Note: the initialization of the sdl audio system takes place in the
    // SDLWindow constructor.
    SDLAudioSystem sdlAudioSystem;

    // Define a CartridgeHandlerFactory to create a WASMCartridgeHandler
	CartridgeHandlerFactory factory = [] (DiskDrive* drive)
	{
		return std::make_unique<WASMCartridgeHandler> (drive);
	};

    // If a configuration file is specified create the system configuration from
    // that file and configure the pdp-11 with the devices and parameters as
    // specified in that file. If no file is specified use the default
    // configuration.
    if (cmdLineOptions.config_file)
    {
        pdp11.configureDevices (systemConfig, sdlWindow.get (),
            factory, &sdlAudioSystem);
    }
    else
        pdp11.configureDevices (sdlWindow.get (), factory, &sdlAudioSystem);

    // Configuration succeeded and required size of the window is known so it
    // can be shown now.
    sdlWindow->show ();

    // Start the pdp-11. This starts the processor
    pdp11.run ();

    // Argument 3 (set_infinite_loop) is set to true to prevent the browser
    // from timing out the main loop after a certain amount of time. This is
    // necessary as the main loop will run indefinitely until the user closes
    // the page, and we don't want the browser to think that the page has
    // become unresponsive.
    emscripten_set_main_loop (renderLoop, 0, 1);
}
