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

There are two parts to _riban modular_:

- **rmcore** - the core application, written in C++, which runs on the Raspberry Pi and does the audio processing.
- **Firmware** - C++ for the STM32F103 microcontrollers in the _Brain_ and in each hardware panel, built with [PlatformIO](https://platformio.org/).

Everything can be installed, configured and built from the command line. The instructions below assume a Debian based OS such as [DietPi](https://dietpi.com/) or Raspberry Pi OS. The firmware can be built on the Raspberry Pi or on any Linux PC.

### Get the source

The core depends on two git submodules (Bogaudio DSP code with a small patch to exclude the GUI code, and MoogLadders), so clone recursively:

```
git clone --recursive https://github.com/riban-bw/modular.git
cd modular
```

If you have already cloned without `--recursive`, fetch the submodules with `git submodule update --init`.

### Core (rmcore)

rmcore runs on a Raspberry Pi 4 or later. It is built with CMake.

#### Install dependencies

```
sudo apt install build-essential cmake git libjack-jackd2-dev libreadline-dev nlohmann-json3-dev jackd2
```

#### Configure

```
cmake -S firmware/rmcore -B build
```

Useful options, passed as `-D<option>=<value>` when configuring:

| Option | Default | Description |
|---|---|---|
| `CMAKE_BUILD_TYPE` | `Release` | `Release` for an optimised build, `Debug` for debugging, `RelWithDebInfo` for both |
| `CMAKE_INSTALL_PREFIX` | `/usr/local` | Where `cmake --install` puts files |

For example, `cmake -S firmware/rmcore -B build -DCMAKE_BUILD_TYPE=Debug`.

#### Build

```
cmake --build build -j$(nproc)
```

This creates the `rmcore` executable in `build/` and the plugin modules in `build/plugins/`.

#### Install (optional)

```
sudo cmake --install build
```

This installs:

| Path | Contents |
|---|---|
| `<prefix>/bin/rmcore` | Core application |
| `<prefix>/lib/rmcore/plugins/` | Plugin modules |
| `<prefix>/lib/rmcore/libbogaudiodsp.so` | Bogaudio DSP library used by the `bog*` plugins |
| `<prefix>/share/rmcore/config.json` | Default configuration |

#### Run

rmcore is a JACK client and does not start a JACK server itself, so start one first. For example (adjust the ALSA device and period size for your audio interface):

```
jackd -d alsa -d hw:0 -r 48000 -p 256 &
```

Then run rmcore, either from the build directory or, if installed, from anywhere:

```
cd build
./rmcore -P /dev/ttyS0
```

rmcore provides an interactive command line. Type `help` for a list of commands. Command line options:

| Option | Description |
|---|---|
| `-P`, `--port <device>` | Serial port connected to the _Brain_ (default: `/dev/ttyS0`) |
| `-p`, `--poly <n>` | Polyphony (1..16) |
| `-s`, `--snapshot <name>` | Load a snapshot on startup |
| `-c`, `--config <dir>` | Configuration directory (default: `$XDG_CONFIG_HOME/rmcore`, normally `~/.config/rmcore`) |
| `-L`, `--plugins <dir>` | Plugin directory (default: `./plugins` if present, otherwise the installed plugin directory) |
| `-V`, `--verbose <level>` | Verbosity: 0 silent, 1 error, 2 info, 3 debug |
| `-v`, `--version` | Show version |
| `-h`, `--help` | Show help |

#### Configure rmcore

User configuration and snapshots are stored in `$XDG_CONFIG_HOME/rmcore` (normally `~/.config/rmcore`), or in the directory given by `--config`. On first run the default [config/config.json](config/config.json) is copied there. Edit that copy to map panels to modules - see [Configuration](#configuration) below for the file format.

Earlier versions stored configuration in `~/modular/config`. Copy any snapshots from there, or run with `--config ~/modular/config`.

### Firmware

There is a PlatformIO project for each firmware, each defined by a _platformio.ini_ file:

| Directory | Firmware |
|---|---|
| `firmware/brain` | _Brain_ STM32 - CAN bus manager and serial link to rmcore |
| `firmware/generic_panel_f103` | Panel firmware, common to all panel types |

Shared headers are in `firmware/include`. Platform and library versions are pinned in each _platformio.ini_ so that builds are reproducible.

#### Install PlatformIO

```
sudo apt install pipx
pipx install platformio
pipx ensurepath
```

Open a new shell so that `pio` is on the path. The first build of each project downloads the STM32 toolchain and libraries, which takes several minutes and a few hundred MB of disk space.

To flash firmware with an ST-Link programmer, install the PlatformIO udev rules so that the programmer can be used without root:

```
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/develop/platformio/assets/system/99-platformio-udev.rules | sudo tee /etc/udev/rules.d/99-platformio-udev.rules
sudo udevadm control --reload-rules && sudo udevadm trigger
```

#### Select the panel type

Each panel type uses the same firmware, configured at compile time by `PANEL_TYPE`. Set it in the `build_flags` of `firmware/generic_panel_f103/platformio.ini`, e.g. `-D PANEL_TYPE=11` for the Bogaudio VCO panel. The panel types and their controls are defined in [firmware/include/panel_types.h](firmware/include/panel_types.h).

#### Build

```
pio run -d firmware/brain
pio run -d firmware/generic_panel_f103
```

#### Flash

Connect an ST-Link programmer to the board's SWD programming header, then:

```
pio run -d firmware/generic_panel_f103 -t upload
```

Use `-t clean` to remove build output. Use `pio device list` to show connected serial devices.

`tools/test.py` is a serial debug tool that prints panel messages received by the _Brain_ and can set panel LEDs. Run `python3 tools/test.py -h` for usage. It requires pyserial (`sudo apt install python3-serial`).

#### Using an IDE

PlatformIO also works within VSCode. See this [guide](https://github.com/riban-bw/blog/wiki/STM32--development-on-PlatformIO-in-VSCode-on-64-bi-ARM) to using PlatformIO within VSCode over ssh to a Raspberry Pi. Open the firmware directory (e.g. `firmware/brain`) as the project folder.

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
