# Code signing policy

Free code signing provided by [SignPath.io](https://about.signpath.io), certificate by [SignPath Foundation](https://signpath.org).

PICSimLab Windows releases are built automatically from the source code in this repository using GitHub Actions and signed through SignPath.io. Each signing request is reviewed and manually approved by a project approver before the signed artifacts are published.

## Scope of signed artifacts

The following Windows artifacts built from source code in this repository are submitted for signing:

- the PICSimLab Windows installers (32-bit and 64-bit, Inno Setup);
- the PICSimLab executables and tools built from this repository (`picsimlab.exe`, `psterm.exe`, `srtank.exe`, `espmsim.exe`, `PinViewer.exe`, and `picsimlab_tool.exe`).

Shared libraries built from separate upstream projects (`lxrad.dll`, `picsim.dll`, `simavr.dll`, `libgpsim.dll`, `ucsim.dll`, and third-party runtime DLLs) are included in the packages as upstream open-source components and keep their own licenses; they are listed in [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md).

## Build and verification

- Tagged releases are built by the workflow in `.github/workflows/tagged-release.yml`, triggered by pushing a `v*` tag.
- The workflow checks out the tagged commit, builds the packages from source, uploads the unsigned artifacts as a GitHub Actions artifact, and submits a signing request to SignPath.io.
- Signing requests use the SignPath GitHub Actions integration and are approved manually by an approver.
- The source code for every signed release is available in this repository at the corresponding Git tag.
- Upstream dependency revisions used by the Windows builds are pinned in `bscripts/deps.lock`.

### Repository configuration for SignPath

Before creating a tag, configure the following in the GitHub repository settings:

- Secret `SIGNPATH_API_TOKEN`: SignPath API token for the trusted build connector.
- Variable `SIGNPATH_ORGANIZATION_ID`: SignPath organization ID.
- Variable `SIGNPATH_PROJECT_SLUG`: SignPath project slug (`picsimlab`).
- Variable `SIGNPATH_SIGNING_POLICY_SLUG`: signing policy slug configured for manual approval.
- Variable `SIGNPATH_ARTIFACT_CONFIGURATION_SLUG`: artifact configuration slug for the Windows installers/packages.

The SignPath artifact configuration must enforce `ProductName = PICSimLab` and the matching `ProductVersion` for all signed project binaries, and preserve the artifact file names so they can be published with the release.

## Team roles

- **Authors (committers):** [Luis Claudio Gambôa Lopes (@lcgamboa)](https://github.com/lcgamboa)
- **Reviewers:** [Luis Claudio Gambôa Lopes (@lcgamboa)](https://github.com/lcgamboa); all changes proposed by people who are not committers must be reviewed by a project team member before being merged.
- **Approvers (code signing requests):** [Luis Claudio Gambôa Lopes (@lcgamboa)](https://github.com/lcgamboa)

Repository contributors are listed on the [GitHub contributors page](https://github.com/lcgamboa/picsimlab/graphs/contributors). All team members with access to the repository and to SignPath.io are required to use multi-factor authentication (MFA).

## Privacy policy

PICSimLab does not collect user data, does not include telemetry and does not require registration. See [PRIVACY.md](./PRIVACY.md) for the complete privacy policy.
