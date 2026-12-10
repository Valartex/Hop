<div align="center">
  <img src="docs/hop/images/hop.png" alt="Hop" width="88" height="88">
  <h1>Hop</h1>
  <p><strong>Your subscriptions. Your routes. Your next connection.</strong></p>
  <p>A VPN client that brings VLESS / Reality and AmneziaWG together.<br>Choose a location, set your routing rules, and keep a reserve ready.</p>
  <p>
    <a href="#platforms-and-downloads"><img src="docs/hop/images/status.svg" alt="In development"></a>
    <a href="#platforms-and-downloads"><img src="docs/hop/images/platforms.svg" alt="Windows and Android"></a>
    <a href="LICENSE"><img src="docs/hop/images/license.svg" alt="GPLv3 license"></a>
  </p>
  <p><strong>English</strong> · <a href="README_RU.md">Русский</a></p>
  <p><a href="https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi"><strong>Download for Windows</strong></a> · <a href="#why-hop">Why Hop</a> · <a href="#getting-started">Getting started</a> · <a href="docs/hop/build.md">Build from source</a> · <a href="https://github.com/Valartex/Hop/issues">Feedback</a></p>
</div>

<p align="center">
  <img src="docs/hop/images/connections-en.png" alt="Hop connections screen with VLESS / Reality and AmneziaWG locations grouped by subscription" width="1000">
  <br><sub>Windows interface with demonstration data. Provider names are examples.</sub>
</p>

## Why Hop

- **Keep your subscriptions together.** Browse locations from HTTPS subscriptions,
  Amnezia API access keys, and imported configurations in one list.
- **Decide where traffic goes.** Send matching domains, IP ranges, GeoIP, and
  GeoSite categories through VPN, directly, or block them.
- **Choose how to switch.** Stay with one location, build an ordered reserve pool,
  or select locations by response time. Country groups can span subscriptions.
- **See how a location responds.** Check availability and explore up to seven days
  of response-time history, including failed checks.

## Platforms and downloads

**[Download Hop for Windows x64 — MSI 0.2.56](https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi)**

The installer includes Hop client **0.2.0.55**. Installation, upgrades, rollback,
and uninstall were validated in a Windows 10 VM. The package is unsigned.
[Release notes and SHA-256](https://github.com/Valartex/Hop/releases/tag/v0.2.56) ·
[Installer validation](https://github.com/Valartex/Hop/blob/v0.2.56/docs/hop/windows-installer-validation-2026-12-08.md)

Hop remains in active development. Android packages are not published yet.

| Platform | Status | Download / build |
| --- | --- | --- |
| Windows x64 | MSI 0.2.56 · client 0.2.0.55 | [Download installer](https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi) · [Build](docs/hop/build.md#windows) |
| Android arm64 | Phone client in development; device and network acceptance is ongoing | [Android build](platforms/android/README.md) |
| Linux, macOS, iOS | Upstream platform code remains; Hop builds are not validated | [Roadmap](docs/hop/roadmap.md) |

[Releases](https://github.com/Valartex/Hop/releases) ·
[Development status and test reports](HOP.md)

## Features

| | What you can do |
| --- | --- |
| **Protocols** | Use VLESS / Reality and AmneziaWG, including AWG 3.1 profiles |
| **Subscriptions** | Import and refresh HTTPS subscriptions and Amnezia API catalogs; keep locations grouped by service |
| **Location selection** | Pin a location, order a reserve pool, include countries, or choose by measured response time |
| **Routing** | Order domain, IP/CIDR, GeoIP, and GeoSite rules with VPN / Direct / Block actions; import DAT files locally or over HTTPS |
| **Connection health** | Check locations, inspect response times, and configure switching after failures or sustained high latency |
| **Interface** | Use Russian, English, or Chinese; follow the system's light or dark appearance |

### A history you can inspect

<p align="center">
  <img src="docs/hop/images/latency-history-en.png" alt="Hop response-time chart with individual measurements, a failed-check marker, and minimum, average, and maximum response times" width="640">
  <br><sub>Demonstration measurements; these are not provider benchmarks.</sub>
</p>

The chart shows response time in milliseconds, along with failed checks and
summary values for the selected period. It helps you compare stability over time;
it does not measure download speed.

## Getting started

1. [Download the Windows installer](https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi) and run it.
2. Complete the installation of Hop and its Windows service.
3. Open Hop from the Start menu.

Then add your connection:

1. Open **Connections → Add** and import a supported subscription, access key,
   or configuration. Hop needs access to a VPN server or provider you already use.
2. Select a location. Check its availability if needed, then connect.
3. Open **Routes** to choose which traffic uses VPN, goes directly, or is blocked.
4. Open **Auto-switching** to choose a selection mode and configure a reserve pool.

To work with the source:

```powershell
git clone --recurse-submodules https://github.com/Valartex/Hop.git
cd Hop
```

Continue with the [Windows build guide](docs/hop/build.md) or the
[Android instructions](platforms/android/README.md).

## FAQ

<details>
<summary><strong>Does Hop include a VPN subscription?</strong></summary>

No. Hop is the client. Bring a supported subscription, Amnezia access key,
or server configuration. Hop does not sell access or provision servers.

</details>

<details>
<summary><strong>Will it switch away from my chosen location?</strong></summary>

Manual mode reconnects to the selected location. Automatic modes use the location
policy you configure. A working connection is kept rather than replaced simply
because another candidate has become faster.

</details>

<details>
<summary><strong>How does connection protection work?</strong></summary>

On Windows, protection is scoped to the Hop VPN session: traffic assigned to VPN
is blocked during connection loss and switching, while Direct rules remain
available. An explicit disconnect or normal exit ends that session. Always-on
blocking before Hop starts or after a reboot is outside the current scope.

Full IPv6 tunneling is not supported in the current Windows version; IPv6 is
blocked during the VPN session. Android uses its own VpnService integration and
system VPN settings. See the [requirements](docs/hop/requirements.md) and
[Android documentation](platforms/android/README.md) for platform details.

</details>

<details>
<summary><strong>Is Hop ready for every network?</strong></summary>

Development tests describe specific builds, devices, and networks. They do not
guarantee availability of a provider or access through a restricted network.
Check the [development status](HOP.md) and platform reports for the known limits.

</details>

## Feedback and development

[Report a problem or suggest an improvement](https://github.com/Valartex/Hop/issues).
Include the Hop version, OS, protocol, and steps to reproduce. Remove subscription
URLs, access keys, passwords, and other private data from screenshots and logs
before attaching them.

| For contributors | |
| --- | --- |
| [Build guide](docs/hop/build.md) | Toolchain, Windows build, and native checks |
| [Architecture](docs/hop/architecture.md) | Shared modules and platform integration |
| [Requirements](docs/hop/requirements.md) | Expected behavior and acceptance scope |
| [Roadmap](docs/hop/roadmap.md) | Planned work and development stages |
| [Project log](HOP.md) | Build-specific results and known limitations |

## Acknowledgements and license

Hop is built on [Amnezia VPN](https://github.com/amnezia-vpn/amnezia-client),
using C++, Qt 6, QML, Xray, and AmneziaWG. Thanks to the upstream developers and
the maintainers of these projects.

Licensed under [GPLv3](LICENSE). Third-party notices are in
[THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
The original Amnezia READMEs are preserved in
[English](docs/upstream/README.amnezia.md) and
[Russian](docs/upstream/README.amnezia.ru.md).
