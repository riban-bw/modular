# riban modular


## Overview

Riban modular is an open source and (where practical) open hardware virtual modular synthesiser with physical control panels that fit the Eurorack physical format. See the [wiki](https://github.com/riban-bw/modular/wiki) for documentation.

There are hardware panels that represent each virtual module. The panels are plugged together via a daisy-chain ribbon cable which provides power and a CAN bus for inter-communication. Modules have rotary controls, switches, LEDs, etc. that mimic and control the virtual modules. A Raspberry Pi 5 forms the core, providing the audio processing and interfacing with the hardware panels. Panels are detected automatically when connected, creating a corresponding virtual module within the virtual modular system.

The system consists of a _Brain_ and panels. The Brain consists of a Raspberry Pi 5, STM32F103 microcontroller, CAN connector, audio interface and associated connectors, buttons, pots, etc. Panels consist of STM32F103 microcontroller, CAN connector and buttons, pots, etc.

Each panel is based on a STM32F103C8 microcontroller with a common firmware that supports various quantities and types of controls and indicators. Each panel has a type number that identifies what type of virtual module it represents.

Connect each module to a ribbon cable connector then power up the system. The core will communicate via CAN to detect which panels are installed, assign each panel an id then add a correspoding virtual module to its model.

## Usage

Hardware panels are required to interface with the firmware. See the [wiki](https://github.com/riban-bw/modular/wiki) for documentation.

## Building

There are two core elements to _riban modular_: Hardware panels (including the firmware that runs on them) and the core. Panel firmware is written in C++ for the STMicroelectronics STM32 range of ARM based microcontrollers. The core is written in C++ for the Raspberry Pi ARM based SBC. VSCode IDE is used by the developer with plugins including platformio, which provides the build platform for the STM32 firmware. VSCode is run on a development PC, connected via ssh to the target (Raspberry Pi) platform.

### Core

The core code runs on a Raspberry Pi (4 or later), running [DietPi](https://dietpi.com/) operating system. CMake is used as the build tool. We use some modules from Bogaudio so have a dependancy on their source code with a small patch to exclude the GUI code. To compile the code:

- Install dependencies, e.g. `sudo apt install build-essential libjack-jackd2-dev libreadline-dev git cmake nlohmann-json3-dev`
- Clone this repository, e.g. `git clone --recursive https://github.com/riban-bw/modular.git`
- Change to the directory, e.g. `cd modular/firmware/rmcore`
- Create build files, e.g. `cmake -B build` (defaults to a Release build; use `-DCMAKE_BUILD_TYPE=Debug` for a debug build)
- Build, e.g. `cmake --build build -j4`
- Optionally install, e.g. `sudo cmake --install build`

An executable file called _rmcore_ is created in the build directory. This may be run with optional command line options, e.g. `rmcore -h` to show help / usage. When run from the build directory, plugins are loaded from `./plugins`, otherwise from the installed plugin directory (`/usr/local/lib/rmcore/plugins` by default). Use `--plugins <dir>` to override.

User configuration and snapshots are stored in `$XDG_CONFIG_HOME/rmcore` (normally `~/.config/rmcore`). Use `--config <dir>` to override. On first run the default [config/config.json](config/config.json) is copied there. (Earlier versions used `~/modular/config` - copy any snapshots from there or run with `--config ~/modular/config`.)

### Panels

Each panel has a platformio configuration. These build instructions are for platformio within vscode IDE. (You could just use platformio directly.) I have written up a [guide](https://github.com/riban-bw/blog/wiki/STM32--development-on-PlatformIO-in-VSCode-on-64-bi-ARM) to using platformio within vscode over ssh to a Raspberry Pi to develop STM32 code. Follow that guide to get a working build environment. There are sepearate platformio projects for each panel, defined by a _platformio.ini_ file in the panel's firmware directory.

- Within vscode, click on the platformio icon in the left toolbar.
- Click on "Open Folder" and open the panel directory.
- If this is the first time, platformio will download and install the STM32 toolkit which may take several minutes.
- Click on the tick icon in the bottom toolbar to build the project. First time build may take longer as it builds all the dependant libraries.

To switch panels, use vscode file menu, open folder... Each time a new panel project is opened for the first time, platformio takes some time to configure. (Even on subsequent switches, platformio can take some time to open a project.)

Be aware that rmcore is within the firmware directory but is not a panel firmware and should be built as described in the [above section](#core).

## CAN Protocol

The Brain and panels communicate over a CAN bus, with the Brain passing messages to and from rmcore over a serial port. The protocol, including message formats, panel detection, firmware update and watchdog, is described in [docs/can-protocol.md](docs/can-protocol.md).

## Configuration

Configuration is stored in config.json which is loaded before command line parameters are parsed, so command line parameters take precedent.

Global settings are defined in the "global" object.

```
{
    "global": { # Global settings
        "polyphony": 1 # Quantity of concurrent voices (1..16)
    }
}
```

Each panel is defined in "panel" object.

```
{
    "panels" : { # Object of panel types
        "1": { # Object of panel configuration indexed by panel type id
            "module": "vco", # Name of the module type this panel controls
            "buttons": [ # List of buttons, indexed by physical button number
                [0, # Button function (input, poly input, output, poly output, param)
                0], # Index of the parameter or input/output
                # .. more button configs
            ],
            "leds": [ # List of LEDs, indexed by physical LED number
                [0, # LED function  (input, poly input, output, poly output, param)
                0], # Index of parameter or input/output
                # ... more LEDs
            ],
            "adcs": [ # List of parameters, indexed by physical ADC number
                0, # Parameter index
                # ... more ADCs
            ]
            "encs": { # List of parameters, indexed by physical PEC11 encoder number
                0, # Parameter index
                # ... more encoders
            }
        }, # ... More panel types
    }
}
```

panel_types.h defines mapping of panel types to module types and defines the STM32F103 pins used for sensors (controls) on each panel. 

## License

_riban modular_ is free and open source software, avaialble for distibution, use and modification by all. It has three open source licences, each applied to different parts of the code. Each source code file (including headers) contain a copyright notice describing which license applies to that part of the code. If a file is missing this banner, LGPL v3 is applied.

### LGPL V3
LGPL v3 is used for the core software and some plugins. This protects the core application whilst allowing non-open source plugins to be hosted by exercising dynamic linking with runtime loading (plugin exception). The text of the LGPL v3 license is distributed with the source code within the file called, lgpl-3.0.txt and may also be obtained from https://www.gnu.org/licenses/lgpl-3.0.en.html.

### GPL V3
To support plugins derived from GPL licensed code, some plugins have been licenced using GPL v3. These plugins continue to be fully copy-left protected whilst also able to be loaded into the core application using dynamic linking with runtime loading (plugin exception). The text of the GPL v3 license is distributed with the source code within the file called, gpl-3.0.txt and may also be obtained from https://www.gnu.org/licenses/gpl-3.0.en.html.

### MIT
To encourage third party plugin developement, there is a plugin template released under MIT license. This permits the use of the template as the basis of new plugins with the option for the author to release the derived work under any other license. We encourage use of LGPL for plugins where an open source license is required or preferred.

### Guidance and advice for plugin creators

If you are creating plugins to run within _riban modular_, you may use the `template.h` and `template.cpp` files as the boiler plate code. These files are published under the MIT license, specifically to allow and encourage developers to create new plugins without restricitve licensing constraints. You may create a new plugin and use the _riban modular_ cmake based build system to create the shared library. You may release this under a license that best suits your use case. You must attribute riban ltd as the author of the original template code, as described in the template source code.
