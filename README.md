<p align="center">
  <a href = "https://dirkwhoffmann.github.io/Silicium"><img src="https://dirkwhoffmann.github.io/Silicium/images/redirect.png"></a>
</p>

Silicium emulates the Commodore 64, the Commodore Amiga, and the Atari 2600, and
manages all virtual machines in a single library. It is the successor to
VirtualC64 and vAmiga.

Silicium comes with a collection of games and demos that are ready to run. The
original ROMs of the C64 and the Amiga are not included, but there are free
replacements for them.

## Requirements

- A Mac with Apple silicon
- macOS 27.2 or later

## Installation

1. Download Silicium from the [releases page](https://github.com/dirkwhoffmann/silicium/releases).
2. Copy Silicium into the Applications folder and start it.

Silicium contains the three emulators. If you only need one of them, you can
download it as a separate app (SiC64, SiAmiga, or Si2600) from the same page.

## Building from source

Silicium needs CMake, Ninja, Qt 6, and SDL3. On a Mac, all of them are available
from [Homebrew](https://brew.sh).

```bash
brew install cmake ninja qt sdl3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The apps are located in `build/Apps/bin`. The code also compiles on Linux and
Windows, but only the macOS version is tested and released at the moment.

## License

The app as a whole is distributed under the GNU General Public License v3. Parts
of the code are available under more permissive licenses. See [LICENSE](LICENSE)
and [THIRD-PARTY.md](THIRD-PARTY.md) for details.
