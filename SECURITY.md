# Security policy

## Supported versions

Security fixes are provided for the latest stable release and the latest development build (`latestbuild`) of PICSimLab.

## Reporting a vulnerability

Please do not report security vulnerabilities in public issues, discussions or pull requests.

Use one of the following private channels:

- GitHub private vulnerability reporting: open the **Security** tab of https://github.com/lcgamboa/picsimlab and select **Report a vulnerability**.
- E-mail the maintainer: **lcgamboa@yahoo.com** (GPG not required; include "PICSimLab security" in the subject).

Please include:

- affected version (`Help -> About` or the release file name) and operating system;
- a description of the issue and its impact;
- steps to reproduce, proof-of-concept or a minimal workspace/firmware if available;
- any suggested mitigation.

The maintainer will acknowledge the report, investigate it and coordinate disclosure and a fix with the reporter. Please allow reasonable time for a fix before public disclosure.

## Scope

This policy covers the PICSimLab source code, build scripts, installers and release artifacts in this repository. Issues in upstream simulators or third-party libraries should also be reported to the respective upstream project; see [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md).

## Code signing and release integrity

For information about how PICSimLab release binaries are built and signed, see [CODE_SIGNING_POLICY.md](./CODE_SIGNING_POLICY.md).
