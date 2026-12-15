# Distributing Pace

The reader is an Arch package. The optional bar widget is an Omarchy shell plugin. One public source repository can host both. This guide uses the proposed repository `savroff/omarchy-pace`. Before publishing under another name, update the URL in `pkgbuild/PKGBUILD`, the watch in `pkgbuild/.omarchy/package.json`, and the links and commands in the documentation.

## Prepare a release

Use an up-to-date Omarchy system with the [build dependencies](../README.md#build-and-install-on-omarchy), `jq`, `desktop-file-utils`, GNU tar and gzip. Keep the version in `manifest.json`, `src/main.cpp`, `pkgbuild/PKGBUILD` and the installation examples in sync. For a new upstream version start with `pkgrel=1`.

Run `./bin/release` from the project root. It creates a source tarball, generates a standalone package recipe, builds the binary from that archive with checksum verification, runs tests, validates the extracted launcher and plugin, and checks the binary version. It does not publish or install anything. Use the following commands to inspect the release.

```sh
cd dist/v0.1.1
sha256sum --check SHA256SUMS
tar -tzf pace-0.1.1.tar.gz
pacman -Qip ./pace-0.1.1-1-x86_64.pkg.tar.zst
pacman -Qlp ./pace-0.1.1-1-x86_64.pkg.tar.zst
```

The x86_64 package can be shared directly. The checksums detect corrupt downloads. They do not authenticate the publisher. This script produces unsigned packages. Keep published assets immutable and use a new version or package release for later builds. The source recipe declares aarch64 as well. Only advertise binaries that have been built and tested on the corresponding architecture.

## Publish the download

Create a public GitHub repository under the chosen name with the source files at its root. If starting without Git history, extract the reviewed source archive and use its top-level folder as the repository. Keep the build directories and generated assets out of Git. After reviewing and pushing the release commit, create and push the matching tag. From that checkout, with the three reviewed assets in `dist/v0.1.1`, create a draft with GitHub CLI.

```sh
gh release create v0.1.1 --repo savroff/omarchy-pace --draft --verify-tag \
  --title 'Pace 0.1.1' --notes-file docs/notes.md \
  dist/v0.1.1/pace-0.1.1-1-x86_64.pkg.tar.zst \
  dist/v0.1.1/pace-0.1.1.tar.gz dist/v0.1.1/SHA256SUMS
```

Review the draft before publishing. The upstream recipe uses the uploaded `pace-0.1.1.tar.gz` asset. GitHub's generated source archives can have different names, paths and hashes. Once public, download the assets into a fresh directory, verify both hashes, install with pacman and try opening a book from the launcher.

## Propose the native package

Follow [Omarchy's package contribution guide](https://github.com/omacom/omarchy-pkgs#contribute-a-package). In a fork branched from `master`, copy the generated `dist/omarchy-pkgs/pkgbuilds/pace` directory into `pkgbuilds/`, including the hidden `.omarchy/package.json`. Check for a name conflict before copying. Run the following commands from the fork root.

```sh
bin/release-owners pace
python helpers/upstream-watch.py check pkgbuilds/pace
bin/build --package pace
```

Review the owners file and recipe changes, install the resulting package to test, then open a one-package pull request describing test results. A local makepkg build does not replace the repository's own container build. Users can run `omarchy pkg add pace` only after acceptance and publication to their configured channel.

## Submit the optional widget

The [marketplace guide](https://plugins.omarchy.org/publish.html) covers shell plugins. Check that the ID `io.github.savroff.pace` is available. Verify the public repository has the manifest, README and license at the root. Run `omarchy plugin validate .` and check that `./bin/release` passes Qt 6 lint against your installed shell modules. On an Omarchy desktop, install the native package and try the plugin install and removal steps in the README. Check both bar orientations, focus an existing window and resume a closed book.

Use the [official submission form](https://github.com/omacom/omarchy-plugin-marketplace/issues/new/choose) and review every ownership and permission statement. These details describe the widget.

- **Name** — Pace Reader
- **Repository** — the public root URL
- **Category** — Productivity
- **Tags** — bar, education, launcher
- **Maintainer notes** — The bar shows the last saved percentage and opens or focuses Pace. The native reader is a separate dependency available from the release page. The plugin reads local progress, displays no book titles and installs no packages.

Marketplace review and the native package pull request are independent. Follow the [update process](https://github.com/omacom/omarchy-plugin-marketplace/blob/main/SUBMISSION.md) after changing the listed commit.
