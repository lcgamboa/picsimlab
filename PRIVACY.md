# Privacy policy

PICSimLab is free software and runs fully offline. It does not collect, store, transmit or sell any personal information, telemetry, usage statistics or analytics data. No account, registration or license key is required.

This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

## Local data

PICSimLab stores its configuration and user-created files only on the local computer, in the user's application data/config directory (for example, preferences, board/part configuration, pin aliases and workspace files). These files are not uploaded anywhere by PICSimLab.

## Network access

PICSimLab does not make automatic network connections. Network access can occur only in the following situations initiated by the user:

- **Help → Check for Update:** when the user explicitly selects this menu option, PICSimLab sends an HTTPS request to `raw.githubusercontent.com` to download the version information file of the PICSimLab repository. No user data is sent in this request.
- **Simulated network features:** boards and spare parts that emulate network devices (such as the W5500 Ethernet shield, ESP32 Wi-Fi/Ethernet, or remote-control interfaces) may use the host's network stack when the user configures and uses those features.
- **External links:** help, documentation, example and download links open in the user's default web browser, which is subject to the browser's own privacy policy.
- **External tools:** the Project Wizard and board features can invoke tools installed by the user (for example MPLAB X, VS Code/PlatformIO or compilers). Those tools are not part of PICSimLab and are governed by their own privacy policies.

## Third-party components

PICSimLab includes or links against open-source libraries and components (for example wxWidgets, lxrad, picsim, simavr, uCsim, QEMU, gpsim, curl and their dependencies). Those components do not add telemetry to PICSimLab; their licenses and sources are listed in [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md).

## Changes

Any changes to this privacy policy will be published in this repository. For questions or reports, see [SECURITY.md](./SECURITY.md) or open an issue in the project repository.
