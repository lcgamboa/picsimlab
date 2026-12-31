# Contributing to PICSimLab

Thank you for your interest in contributing to PICSimLab.

## Reporting issues

- Use the GitHub issue tracker and the provided bug report template.
- Include the PICSimLab version, operating system, steps to reproduce and, when possible, the firmware source and workspace (`.pzw`) file.
- For security issues, follow [SECURITY.md](./SECURITY.md) instead of opening a public issue.

## Pull requests

- All changes proposed by people who are not committers must be reviewed and approved by a project team member before being merged.
- Keep pull requests focused and describe what was changed and why.
- Build and test your changes locally before submitting. Build instructions are in [README.md](./README.md); automated tests are described in [tests/README.md](./tests/README.md).
- Changes to build scripts, workflows and packaging are security-sensitive because they affect released and code-signed binaries; explain them clearly and expect a careful review.
- Do not commit build outputs, binaries, installers, release folders or downloaded dependencies.
- By contributing, you agree that your contributions are licensed under GPL-2.0-or-later, the license of this project.

## Code signing and releases

Only maintainers/approvers configured in [CODE_SIGNING_POLICY.md](./CODE_SIGNING_POLICY.md) can approve signing requests and publish releases. Contributors must not create release tags or upload binaries to official release pages.

## Development environment

- Use multi-factor authentication (MFA) on your GitHub account.
- Follow the existing code style and naming conventions in the surrounding files.
- For changes to third-party code or bundled assets, update [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md) when necessary.
