<div align="center">
  <img src="docs/hop/images/hop.png" alt="Hop" width="88" height="88">
  <h1>Hop</h1>
  <p><strong>Your VPN subscriptions in one app for Windows and Android.</strong></p>
  <p>Connect using VLESS / Reality or AmneziaWG.<br>Choose which sites use VPN and keep backup locations ready.</p>
  <p>
    <a href="#download"><img src="docs/hop/images/platforms.svg" alt="Windows and Android"></a>
    <a href="LICENSE"><img src="docs/hop/images/license.svg" alt="GPLv3 license"></a>
  </p>
  <p><strong>English</strong> · <a href="README_RU.md">Русский</a></p>
  <p><a href="https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi"><strong>Download for Windows</strong></a> · <a href="https://github.com/Valartex/Hop/releases/download/v0.3.0.10/Hop-0.3.0.10-android-arm64-v8a.apk"><strong>Download for Android</strong></a> · <a href="#features">Features</a> · <a href="CHANGELOG.md">Changelog</a> · <a href="https://github.com/Valartex/Hop/issues">Feedback</a></p>
</div>

<p align="center">
  <img src="docs/hop/images/hero-demo-en.webp" alt="Hop interface demo: choosing a location, connecting, response time, and VPN and direct download and upload speeds" width="1000">
</p>

## Why Hop

- **Subscriptions in one list.** Keep connections from different VPN services
  together and search for the location you need.
- **Your rules for websites.** Choose which sites use VPN, connect directly,
  or are blocked.
- **Backup when a connection drops.** Pin one location or choose the order
  in which Hop should try other servers if the connection fails.
- **Connection statistics.** See the current response time and download and
  upload speeds for VPN and direct traffic. View response-time history
  for the past seven days.

## Download

| Platform | Download |
| --- | --- |
| Windows x64 | [Installer 0.2.56](https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi) |
| Android 9+ (ARM64) | [APK 0.3.0.10](https://github.com/Valartex/Hop/releases/download/v0.3.0.10/Hop-0.3.0.10-android-arm64-v8a.apk) |
| macOS, Linux, iOS | Not available yet |

[Changelog](CHANGELOG.md)

## Hop on Android

<table>
  <tr>
    <td width="33%" align="center" valign="top">
      <img src="docs/hop/images/android-connections-demo-en.webp" alt="Hop Android interface demo: choose a location, connect, view response time and VPN and direct traffic speeds, and disconnect" width="300">
      <p><strong>Connect and see live statistics</strong></p>
    </td>
    <td width="33%" align="center" valign="top">
      <img src="docs/hop/images/android-pool-demo-en.webp" alt="Hop Android interface demo: enable automatic selection, configure network changes, and drag backup locations into order" width="300">
      <p><strong>Keep backup locations ready</strong></p>
    </td>
    <td width="33%" align="center" valign="top">
      <img src="docs/hop/images/android-routes-demo-en.webp" alt="Hop Android interface demo: add a direct website rule, drag to change its priority, apply the order, and swipe to delete" width="300">
      <p><strong>Choose how websites connect</strong></p>
    </td>
  </tr>
</table>

The phone interface has compact connection cards and touch controls.
Drag to reorder subscriptions, backup locations, and website rules;
swipe left to reveal the delete action. The connection card shows the
current response time and VPN and direct traffic speeds.

You can also enable location selection when switching between Wi-Fi and
mobile data: Hop uses ordinary locations on Wi-Fi and profiles you have
marked for restricted networks on mobile data. This option works with
automatic selection; manual mode keeps your chosen location.

## Features

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/hop/images/connections-demo-en.webp" alt="Find a location" width="440">
      <p><strong>Find a location</strong><br>Search by location or subscription name and choose a server to connect to.</p>
    </td>
    <td width="50%" valign="top">
      <img src="docs/hop/images/pool-demo-en.webp" alt="Keep a reserve ready" width="440">
      <p><strong>Keep a reserve ready</strong><br>Put backup servers in order so Hop can use them if the connection drops.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/hop/images/routes-demo-en.webp" alt="Choose how sites connect" width="440">
      <p><strong>Choose how sites connect</strong><br>Set exceptions for sites that should use VPN or connect directly.</p>
    </td>
    <td width="50%" valign="top">
      <img src="docs/hop/images/history-demo-en.webp" alt="See connection history" width="440">
      <p><strong>See connection history</strong><br>Response times and failed checks help you judge a location’s stability.</p>
    </td>
  </tr>
</table>

The interface is available in English, Russian, and Chinese.

## Getting started

In **Connections**, add a subscription, access key, or configuration file
and choose a location. Set website exceptions in **Routes** and configure
backup servers in **Auto-switching**.

## FAQ

<details>
<summary><strong>Do I need a separate VPN subscription?</strong></summary>

Yes, or a configuration for your own server. Hop works with your connections;
it does not provide VPN access on its own.

</details>

<details>
<summary><strong>Will Hop switch servers automatically?</strong></summary>

Manual mode uses only the selected location. Automatic modes follow the rules
you choose. A working connection is kept even if a faster server becomes available.

</details>

<details>
<summary><strong>What happens if the VPN connection drops?</strong></summary>

On Windows, traffic assigned to VPN is blocked until the connection recovers.
Sites configured for direct access keep working. Disconnecting VPN or closing
Hop normally turns protection off; it does not apply before Hop starts.

On Android, you can enable blocking in the system VPN settings. When VPN
stops, Android also blocks sites configured for direct access.

IPv6 is blocked during the VPN session. IPv6 tunneling is not supported yet.

</details>

## Feedback

[Report a problem or suggest an improvement](https://github.com/Valartex/Hop/issues).
Do not post subscription URLs, access keys, or passwords.

## License

Hop is based on [Amnezia VPN](https://github.com/amnezia-vpn/amnezia-client)
and licensed under [GPLv3](LICENSE).
[Third-party notices](THIRD_PARTY_LICENSES.md).

<details>
<summary>Build from source</summary>

[Windows](docs/hop/build.md) · [Android](platforms/android/README.md) ·
[Architecture](docs/hop/architecture.md)

</details>
