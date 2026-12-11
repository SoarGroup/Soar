# Soar

[![CMake Multi-Platform](https://github.com/SoarGroup/Soar/actions/workflows/cmake-multi-platform.yml/badge.svg)](https://github.com/SoarGroup/Soar/actions/workflows/cmake-multi-platform.yml)
[![Build/Test](https://github.com/SoarGroup/Soar/actions/workflows/build.yml/badge.svg)](https://github.com/SoarGroup/Soar/actions/workflows/build.yml)

This is the code base for Soar, a cognitive architecture for developing systems
that exhibit intelligent behavior. For more information about this project,
please visit:

- [The Soar home page](http://soar.eecs.umich.edu/)
- [The GitHub project page](https://github.com/SoarGroup/Soar)

Note that the readme included with the Soar distribution for end-users is in the
[Release-Support](https://github.com/SoarGroup/Release-Support/blob/master/txt/README.md)
repository.

## Soar Builds

For binary builds of Soar you can get them in two places:

- [Official Releases](http://soar.eecs.umich.edu/articles/downloads/soar-suite)
  — multiplatform zip including `bin/win_x86-64`, `bin/linux_x86-64`,
  `bin/mac_x86-64`, and `bin/mac_ARM64` (Apple Silicon).
- Latest development builds: the CMake CI
  ([`cmake-multi-platform.yml`](https://github.com/SoarGroup/Soar/actions/workflows/cmake-multi-platform.yml?query=branch%3Adevelopment))
  and release workflow
  ([`release.yml`](https://github.com/SoarGroup/Soar/actions/workflows/release.yml))
  produce per-platform artifacts including ARM64 macOS. The SCons CI
  ([`build.yml`](https://github.com/SoarGroup/Soar/actions/workflows/build.yml?query=branch%3Adevelopment))
  is also kept current across Linux, macOS (`arm64` and `x86_64`), Windows, and `soar-sml` Python wheels.

## Soar Performance

Some performance statistics are calculated automatically using the
Factorization Stress Tests. You can see performance on a commit-by-commit basis
in [Performance.md](https://github.com/SoarGroup/Soar/blob/development/Performance.md).

Disclaimer: These are worst case tests. Average performance is probably much
higher. In addition, these show that even in worst case, Soar beats its goal of
50 msec reactivity (in these tests, the max is ~30msec per decision).

## Development

Soar supports two build systems: `CMake` (see [build with CMake](#build-with-cmake))
and `scons` (see [build with scons](#build-with-scons)). Both are kept in sync
and produce binary-compatible artifacts that land in the same `out/` and
multi-platform install layout. The release zip is built by the CMake-based
[`release.yml`](.github/workflows/release.yml)
workflow.

The following table compares supported build features for Soar between the two
build systems as of 9.6.6a2.

| Feature                           | Scons | CMake |
| --------------------------------- | ----- | ----- |
| Soar dynamic lib                  | ✅    | ✅    |
| Soar static lib                   | ✅    | ✅    |
| Soar CLI                          | ✅    | ✅    |
| Unit tests                        | ✅    | ✅    |
| Performance tests                 | ✅    | ✅    |
| External lib test                 | ✅    | ✅    |
| SVS                               | ✅    | ✅    |
| SWIG Python                       | ✅    | ✅    |
| SWIG Java                         | ✅    | ✅    |
| SWIG JavaScript                   | ❌    | ✅    |
| SWIG C#                           | ✅    | ✅    |
| SWIG Tcl                          | ✅    | ✅    |
| Python package `soar-sml`         | ✅    | ❌    |
| Generate `compile_commands.json`  | ✅    | ✅    |
| Release                           | ✅    | ✅    |
| Debug                             | ✅    | ✅    |
| Debug with address sanitizer      | ❌    | ✅    |
| Conan package manager integration | ❌    | ✅    |
| macOS                             | ✅    | ✅    |
| Linux                             | ✅    | ✅    |
| Windows                           | ✅    | ✅    |
| Java Debugger build               | ✅    | ✅    |

### Prerequisites

The instructions below are cursory and may be out of date; the most up-to-date
instructions for compiling Soar from source will always be the CI build scripts.
The CMake CI and release pipelines are
[`cmake-multi-platform.yml`](.github/workflows/cmake-multi-platform.yml) and
[`release.yml`](.github/workflows/release.yml); the
SCons CI lives in [`build.yml`](.github/workflows/build.yml).

To compile Soar, you will need the dependencies listed below. Note that the
installation commands are not complete, e.g. missing instructions for Mac do not
mean that the dependency is not needed on Mac, etc.:

- C/C++ compiler
  - Mac: `xcode-select --install`
  - Linux: `sudo apt-get install build-essential`
- Python
  - Mac: `brew install python`
- Java
  - We recommend using [SDKMan](https://sdkman.io/). The debugger, etc. require
  Java 11 at a minimum, but it's best to install the latest LTS. Temurin is
  recommended.

To compile the extra SML wrapper libs, you will need the following:

- pkg-config
  - Mac: `brew install pkg-config`
  - Linux: `sudo apt install pkgconf`
- SWIG
  - Mac: `brew install swig`
  - Linux: `sudo apt install swig`
- Python development headers (only needed for Python wrapper)
  - Linux: `sudo apt install python3-dev`
- .NET SDK 6.0+ (`dotnet`) (only needed for C# wrapper)
  - Mac: `brew install --cask dotnet-sdk`
- Tcl 8.6 (only needed for Tcl wrapper and TclSoarlib)
  - Mac: `brew install tcl-tk@8`

### Build with Scons

The project supports generating compile_commands.json, which can be used by e.g.
VSCode with the C/C++ plugin to provide IntelliSense. To generate this file, run
scons with the `cdb` target:

```shell
   python3 scons/scons.py --scu --opt --verbose cdb
```

Note for M-series Mac users: you'll want to make sure you're compiling for
ARM64, not x86_64. Sometimes users have Python installed in compatibility mode,
leading to compiles for the wrong architecture. You can check which architecture
your Python is built for using this:

```python
import sysconfig
>>> print(sysconfig.get_config_vars())
```

You can also check your `clang`'s default compile target using `clang --version`.

To compile everything for local development, you can use the following command:

```shell
   python3 scons/scons.py --scu --dbg --verbose all
```

Debug mode enables debugging, but also activates assertions, which are important
for catching bugs early. `--scu` (single compilation unit) simplifies the
debugging experience.

If you want an optimized build instead:

```shell
    python3 scons/scons.py --opt --verbose all
```

### Build with CMake

The following prerequisites must be available:

- CMake (>= 3.23; >= 3.26 for SWIG Python)
- Python 3, including `pip`, for the [Conan](https://conan.io) package manager
  and Ninja (`pip install conan ninja`).
- A C/C++ toolchain (Visual Studio 2022 or 2026 / Xcode command-line tools / GCC or Clang).
- For the Java debugger and SWIG-Java bindings: a JDK 11 or newer (Temurin recommended).
- For SWIG bindings: SWIG (Windows users can install via `choco install swig`).

Once the dependencies are installed, install Conan dependencies once per build
type (this fetches `sqlite3`, `asio`, and `eigen` from Conan Center):

```shell
conan install . --build=missing
conan install . --build=missing -s build_type=Debug
```

Then pick a preset that matches what you want to build. The most common presets
for everyday development and CI are:

| Preset             | What it builds                                       |
| ------------------ | ---------------------------------------------------- |
| `Release-test`     | Release Soar + unit tests                            |
| `Release-shared`   | Release shared Soar + unit tests                     |
| `Release-svs-test` | Release Soar with SVS + unit tests                   |
| `Release-swig`     | Release Soar + Java debugger + all SWIG bindings     |
| `Debug-test`       | Debug Soar + unit tests (assertions on)              |
| `Debug-shared`     | Debug shared Soar + unit tests (assertions on)       |
| `Debug-test-asan`  | Debug Soar + unit tests + AddressSanitizer           |
| `Debug-swig-full`  | Debug Soar + Java debugger + all SWIG bindings       |

Configure and build a preset:

```shell
cmake --preset Release-test
cmake --build --preset Release-test
```

Or run a full configure/build/test workflow in one step:

```shell
cmake --workflow --preset Release-test-workflow
```

`compile_commands.json` is generated automatically and picked up by VS Code's
C/C++ extension, clangd, and other tools without further configuration. The
VS Code CMake Tools extension integrates with these presets directly.

For the full list of presets:

```shell
cmake --list-presets
cmake --workflow --list-presets
```

See [`CMakePresets.json`](./CMakePresets.json) for the underlying definitions
and [`build.sh`](./build.sh) / [`build.bat`](./build.bat) for one-shot wrapper
scripts.

## License

Soar is available under the following
[LICENSE](https://github.com/SoarGroup/Soar/blob/development/LICENSE.md). This
license is [BSD](http://opensource.org/licenses/BSD-2-Clause)
