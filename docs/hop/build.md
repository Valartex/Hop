# Building Hop

[English README](../../README.md) · [Русский README](../../README_RU.md)

Hop uses C++, Qt 6, QML, and Go. Windows and Android share code under `shared/`;
platform integrations are under `platforms/`. This guide describes development
builds. Building and staging do not register the Windows VPN service or install
drivers.

## Get the source

```powershell
git clone --recurse-submodules https://github.com/Valartex/Hop.git
cd Hop
```

For an existing checkout, run `git submodule update --init --recursive`.

To use the source corresponding to the published Windows installer, check out
its release tag before building:

```powershell
git fetch origin tag v0.2.56
git switch --detach v0.2.56
git submodule update --init --recursive
```

## Windows

### Toolchain

Use the versions pinned by the [Windows workflow](../../.github/workflows/hop-windows.yml):

| Tool | Version / requirements |
| --- | --- |
| Visual Studio Build Tools | 2022, C++ x64 tools and Windows SDK |
| Qt | 6.10.1, `msvc2022_64`, with Qt Remote Objects, Qt 5 Compatibility, and Qt Shader Tools |
| Python | 3.13, with [the build requirements](../../hop/requirements-build.txt) |
| CMake / Ninja / Conan | 3.31.10 / 1.13.2 / 2.33.0 |
| Go | 1.27.2 |
| Zig | 0.17.0, used as the C compiler for Hop Xray bindings |

Create the Python build environment in the project root:

```powershell
py -3.13 -m venv .tools/build-python
& .tools/build-python/Scripts/python.exe -m pip install -r hop/requirements-build.txt
```

By default, scripts look for Qt, MSVC, Go, and Zig under `.tools/`. For tools
installed elsewhere, set these process environment variables before building:

| Variable | Path |
| --- | --- |
| `HOP_VCVARS` | MSVC `VC/Auxiliary/Build/vcvarsall.bat` |
| `HOP_QT_ROOT` | Qt `6.10.1/msvc2022_64` directory |
| `HOP_PYTHON_SCRIPTS` | Python build environment's `Scripts` directory |
| `HOP_GO_EXE` | `go.exe` |
| `HOP_ZIG_EXE` | `zig.exe` |

See [enter-build-env.ps1](../../hop/scripts/enter-build-env.ps1) and
[build-xray-bindings.ps1](../../hop/scripts/build-xray-bindings.ps1) for the defaults.

### Build and check

Run from the repository root in PowerShell:

```powershell
& hop/scripts/build-windows.ps1 -Tests
. hop/scripts/enter-build-env.ps1
ctest --test-dir build/windows/client/tests -R 'Hop|XraySerializationTest' --output-on-failure
```

The build directory is `build/windows/`. The build script also builds Hop's
Xray bindings. Native tests check client logic; they do not establish a system
VPN connection or replace network acceptance in a VM.

### Stage the application

```powershell
& hop/scripts/stage-windows.ps1 -Destination build/windows-stage
```

The staging directory contains `Hop.exe`, `Hop-service.exe`, dependencies,
license notices, and a build manifest. This is a development package;
copying it does not install the privileged service required for system VPN.

The [MSI build script](https://github.com/Valartex/Hop/blob/v0.2.56/hop/scripts/build-installer.ps1) additionally needs
WiX 4.0.6 and its UI extension in the local `.tools/wix/` layout. It consumes a
staged package and produces an installer under `build/installer/`. To build from
the `v0.2.56` source after staging:

```powershell
& hop/scripts/build-installer.ps1 -Stage build/windows-stage -Version 0.2.56
```

The ready-to-install [Windows MSI 0.2.56](https://github.com/Valartex/Hop/releases/tag/v0.2.56)
contains client 0.2.0.55 and includes a SHA-256 checksum. The published package is
unsigned; its [installer lifecycle report](https://github.com/Valartex/Hop/blob/v0.2.56/docs/hop/windows-installer-validation-2026-12-08.md)
records the Windows 10 VM checks.

For system connection tests, consult the [Windows VM guide](windows-vm-test.md)
and [project log](../../HOP.md). Run those tests in the intended isolated VM.

## Android

Follow [platforms/android/README.md](../../platforms/android/README.md) for the
Android SDK, NDK, JDK, Qt Android setup, APK/AAB builds, and device acceptance.
The current target ABI is `arm64-v8a`.

## CI

The [Hop Windows workflow](../../.github/workflows/hop-windows.yml) runs manually
through `workflow_dispatch`. It builds, runs native checks, and uploads a
development artifact. It does not install VPN, sign packages, or publish a release.
