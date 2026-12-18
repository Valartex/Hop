# Changelog

**English** · [Русский](CHANGELOG_RU.md) · [Home](README.md)

## 0.3.0.10 — December 18, 2026 · Android

The first publicly downloadable Android preview, for Android 9 or newer on ARM64 devices.

### Added and improved

- Adapted connection lists, subscriptions, routing and settings for mobile devices.
- Added network-aware automatic location selection.
- Restored connection monitoring and traffic statistics when returning to the app.

[Download for Android](https://github.com/Valartex/Hop/releases/download/v0.3.0.10/Hop-0.3.0.10-android-arm64-v8a.apk) ·
[Release page](https://github.com/Valartex/Hop/releases/tag/v0.3.0.10)

## 0.2.56 — December 10, 2026 · Windows

The first Hop release with a Windows installer. Application version: 0.2.0.55.

### Fixed

- Fixed upgrades from earlier versions.
- The previous application version is restored if installation fails.
- Fixed the Start menu shortcut and application icon.

[Download for Windows](https://github.com/Valartex/Hop/releases/download/v0.2.56/Hop-0.2.56-windows-x64.msi) ·
[Release page](https://github.com/Valartex/Hop/releases/tag/v0.2.56)

## Earlier development versions

All changes below are included in release 0.2.56.

### 0.2.0.55 — December 3, 2026

**Fixed**

- Other subscriptions no longer show an unrelated stop action for location checks.

### 0.2.0.54 — December 3, 2026

**Changed**

- Moved location checks into subscription menus.
- Made refresh, add, and routing action buttons more compact.

### 0.2.0.53 — December 3, 2026

**Improved**

- When a connection fails, Hop switches to a reserve location without waiting
  for a subscription refresh. Manual and scheduled refreshes run separately.

### 0.2.0.52 — November 28, 2026

**Improved**

- Hop can check several AmneziaWG locations at the same time.
- Subscription refresh now has one clear menu action.
- Refreshing the location catalog does not interrupt a working connection.

**Fixed**

- If a subscription refresh fails, Hop can retry a connection using saved
  settings.
- A network change during connection setup no longer clears the selected
  location.

### 0.2.0.51 — November 28, 2026

**Fixed**

- Amnezia Premium checks do not use additional device or configuration slots
  in the subscription.
- Connection preparation errors are shown separately from a server
  that did not respond.
- The selected country is preserved when connection settings are renewed.
- Removing a subscription unregisters only Hop; other devices and exported
  configurations are preserved.

### 0.2.0.49 — November 26, 2026

**Changed**

- Light and dark appearance follow the Windows setting.
- Removed the large logo from the sidebar.

### 0.2.0.48 — November 26, 2026

**Added**

- Response-time history collection can be turned off in Diagnostics.
  Existing history is retained.

### 0.2.0.45 — November 26, 2026

**Fixed**

- Fixed a VPN connection failure on some networks.

### 0.2.0.44 — November 25, 2026

**Changed**

- Removed manual country assignment. Country groups use the country supplied
  by the provider or included in the location name.
- Moved the reserve-pool country selector below the priority list.

### 0.2.0.40 — November 25, 2026

**Changed**

- GeoIP and GeoSite are now configured on the Routes page.
- Rule datasets can be imported from a local file or an HTTPS address.
- Each dataset can refresh daily. If a download fails, Hop keeps using
  the last working copy.

**When upgrading:** if an earlier version used the old GeoIP or GeoSite rule
format, the route list is reset and the rules need to be added again.
Subscriptions and other settings are retained.
