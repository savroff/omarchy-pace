Pace reads EPUB, TXT, Markdown and text-based PDFs one word at a time. Press Space to pause or resume and use the arrow keys to change speed or revisit a passage.

## Install on Omarchy x86_64

Download `pace-0.1.1-1-x86_64.pkg.tar.zst` and `SHA256SUMS` to the same folder. Run the following commands from that folder.

```sh
sha256sum --check --ignore-missing SHA256SUMS &&
sudo pacman -U ./pace-0.1.1-1-x86_64.pkg.tar.zst
```

Check that the package filename shows `OK`. The package is unsigned. Only install it from a source you trust. Open Pace from the app launcher with **Super + Space**.

The optional Omarchy bar widget shows saved reading progress and opens or focuses the reader. See the [installation guide](https://github.com/savroff/omarchy-pace#optional-omarchy-bar-widget) for the plugin and the source build.
