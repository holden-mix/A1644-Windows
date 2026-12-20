# A1644 Windows Keyboard

A Windows 11 Bluetooth keyboard customization project for the Apple Magic Keyboard A1644. The driver translates selected Fn combinations for this keyboard and a small Windows helper handles media and brightness actions.

## Key layout

| Apple keyboard | Windows action |
| --- | --- |
| Fn + F1 / F2 | Brightness down / up |
| Fn + F5 | Print Screen |
| Fn + F7 / F8 / F9 | Previous / play-pause / next |
| Fn + F10 / F11 / F12 | Speaker mute / volume down / volume up |
| Fn + Up / Down | Home / End |
| Fn + Left / Right | Page Up / Page Down |
| Eject | Delete |

Caps Lock, Control, Option and Command pass through unchanged. Fn + F6 has no custom action.

## How it works

The UMDF filter matches the Bluetooth A1644 keyboard interface. It rewrites navigation and Print Screen reports directly and signals the helper for media and brightness operations. The helper must be running for these operations. Brightness control depends on Windows exposing a supported display.

## Build and installation

Requirements include Windows 11 x64, Visual Studio C++ build tools, the Windows SDK and WDK. See scripts for the build commands. A driver package must be signed and trusted by Windows before installation. Local development signing changes certificate trust and requires administrator rights. Secure Boot and memory integrity should remain enabled. Driver acceptance depends on system policy.

A prebuilt development package is available below. You can also build and sign a package for your own machine. Keep the package and its signing record to remove the driver and certificate when finished. A production release requires appropriate Microsoft driver signing.

## Scope

Developed against a Bluetooth A1644 on Windows 11. Other keyboard models and USB connections have not been validated. The helper uses Windows media keys and WMI brightness control.

## References

- [Microsoft Windows driver samples](https://github.com/microsoft/Windows-driver-samples)
- [Microsoft UMDF documentation](https://learn.microsoft.com/windows-hardware/drivers/wdf/overview-of-the-umdf)
- [WinAppleKey](https://github.com/samartzidis/WinAppleKey) and [A1644 Windows Driver](https://github.com/rkamiya/a1644-windows-driver) for related keyboard functionality.

## Download

[Download the Windows 11 x64 Bluetooth installer (v0.1.0)](downloads/A1644-Windows-v0.1.0.zip)

Extract the ZIP and run Install.cmd as an administrator when prompted. Keep the extracted folder for Uninstall.cmd. See the included Chinese instructions.

The package uses a development self-signed certificate. Installation adds its public certificate to the local machine Root and TrustedPublisher stores, which changes system trust. Only install if you trust the maintainer. The driver may be blocked by Windows security policy. Keep Secure Boot and memory integrity enabled. The package has been tested on the development PC only.

