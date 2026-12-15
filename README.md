![Pace showing a highlighted letter between two guides, with page position, remaining time and playback controls](docs/pace.png)

# Pace

A native Omarchy reader for EPUB, TXT, Markdown and text-based PDF books. Pace uses [rapid serial visual presentation](https://www.sciencedirect.com/science/article/pii/S0747563214007663) to display one word at a time. The highlighted letter stays between the two guides. Pace picks a letter near the beginning of each word using its length, ignores surrounding punctuation and shrinks long words to fit.

## Install the reader on Omarchy

Pace is an independent community app. The reader works on its own. The optional **Pace Reader** bar widget adds a progress indicator and a shortcut back to your book.

On x86_64 with Qt 6.12 or later, download `pace-0.1.1-1-x86_64.pkg.tar.zst` and `SHA256SUMS` together. Look under **Releases** on the project's GitHub page or use the files shared directly by the maintainer. Open a terminal in the download folder and verify the checksum.

```sh
sha256sum --check --ignore-missing SHA256SUMS
```

Check for `pace-0.1.1-1-x86_64.pkg.tar.zst: OK`. This community build is unsigned. Install it with [pacman](https://man.archlinux.org/man/pacman.8.en) once you trust its origin.

```sh
sudo pacman -U ./pace-0.1.1-1-x86_64.pkg.tar.zst
```

To update a direct download, repeat these steps with the newer package. To build locally, see [Build and install](#build-and-install-on-omarchy).

## Start reading

Press **Super + Space** and search for **Pace**, or run `pace "/path/to/book.epub"`. A short original story is ready to try on the first launch.

1. Click **Open book** or drag a local file into the window.
2. Press **Space** to start and pause. Use **↑** and **↓** to change the rate from 50 to 1,200 words per minute. The initial setting is 300 WPM.
3. Click the page number or the surrounding text to see the current word in context. Choose any word to continue from it. The arrows in this view let you browse nearby pages without losing your place.
4. Use **Aa** to change typeface, text size, context visibility or punctuation pauses. With pauses enabled, commas and similar marks get half an extra beat and sentence endings get a full extra beat. Disable them for a steady rate.
5. The chapter menu jumps to an EPUB section. Drag the progress bar to move through the whole book. **Library** reopens the ten most recent files or the sample.

## Progress and formats

The page and word numbers locate the displayed word within the book and page. Percentage and estimated time remaining cover the whole book. **Words read** counts completed playback intervals for that book. Seeking does not add words. Playing a passage again counts it again. The last word stays visible at the end. Press Space to replay.

| Format | How Pace reads it |
| --- | --- |
| EPUB | Follows the book's spine, skipping navigation and non-linear entries. Each readable chapter file starts a new reading page. Use DRM-free books. |
| TXT | Reads plain text. UTF-8 is recommended. |
| Markdown | Reads the rendered text, including headings and link labels. Supports both `.md` and `.markdown`. |
| PDF | Uses Poppler to extract selectable text, preserving physical page numbers and skipping empty pages. Scans require OCR first. Multi-column text can come out of order. |

EPUB, TXT and Markdown use reading pages of up to 250 words. These numbers can differ from a printed edition. Word boundaries follow whitespace, so languages written without spaces may produce longer groups.

Everything stays local. Pace opens the originals read-only and stores preferences, recent paths, word counts and positions in `$XDG_DATA_HOME/pace/progress.ini` (usually `~/.local/share/pace/progress.ini`). A hash of the extracted words lets you reopen a renamed file at the same word. Pace pauses when the window loses focus, saves every three seconds during playback and restores the last book paused.

## Keyboard

| Key | Action |
| --- | --- |
| Space | Play, pause or replay at the end |
| ← / → | Back or forward one word |
| Shift + ← / → | Back or forward ten words |
| ↑ / ↓ | Increase or decrease speed by 25 WPM |
| Page Up / Page Down | Previous or next readable page |
| Home / End | First or last word |
| P | View the current page and choose a word |
| C | Show chapters |
| L | Open the library |
| Ctrl + O | Open a book |
| S | Reading settings |
| F11 | Toggle full screen |
| ? | Show shortcuts |
| Esc | Dismiss a panel or error, leave full screen or pause |
| Q | Quit |

## Optional Omarchy bar widget

The **Pace Reader** plugin uses Omarchy's built-in Quickshell bar. It requires the installed Pace desktop app 0.1.1 or later and Omarchy 4.5 with shell plugin support. It reads the saved percentage from the local progress file. The bar shows a book icon and progress line, with the percentage on hover. Click to focus an open reader or reopen the last book paused. If the desktop entry is missing, a click opens this guide. The widget never installs software.

When installing from GitHub, review the public repository before using the command below. [Omarchy shell plugins](https://omarchy.org/manual/shell-plugins/) run inside the desktop shell.

```sh
omarchy plugin add https://github.com/savroff/omarchy-pace.git --enable
```

For a local preview from the extracted source tree, run the following in a terminal **instead of** the GitHub command. The new directory must be unused.

```sh
plugins="$HOME/.config/omarchy/plugins"
target="$plugins/io.github.savroff.pace"
omarchy plugin validate . &&
  mkdir -p "$plugins" &&
  mkdir "$target" &&
  cp -R manifest.json plugin LICENSE README.md docs "$target/" &&
  omarchy-shell shell rescanPlugins &&
  omarchy plugin enable io.github.savroff.pace
```

## Removal

If you installed the widget, run `omarchy plugin remove io.github.savroff.pace`. To uninstall the reader run `sudo pacman -R pace`. Your books and saved reading positions stay on disk.

## Build and install on Omarchy

Pace uses C++17 and Qt Quick. Install missing dependencies with `omarchy-pkg-add base-devel qt6-base qt6-declarative qt6-wayland qt6-svg xdg-desktop-portal libzip libxml2 md4c poppler ttf-liberation adwaita-fonts`.

```sh
./bin/build
./bin/test
./build/pace
```

To add Pace to the app launcher, run `./bin/install` from an ordinary user account. This builds the Arch package and invokes pacman for installation. To build just the package, run `(cd pkgbuild && makepkg -f)`. The package includes the binary, desktop entry, file associations and icon.

The app follows the Omarchy accent and Hyprland rounding. English and Danish interface strings are bundled. On other desktops the accent defaults to yellow. The open dialog uses the desktop file chooser portal.

Tests run offscreen with temporary state. Set `PACE_TEST_PDF` to a multi-page text PDF if the Graphviz example PDF is unavailable. Run `PACE_SCREENSHOTS=1 ./bin/test window` to save window previews under `build/tests/`.

## Distribution

See [Distributing Pace](docs/release.md) for the local release build, GitHub release assets, native package proposal and optional marketplace submission.

## License

MIT. The theme and translation helpers use Omarchy app templates derived from Omacut and Monologue. See [LICENSE](LICENSE).
