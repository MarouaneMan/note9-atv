# Build the image

At the end you get a file you can flash: `lineage-20.0-<date>-UNOFFICIAL-crownlte.zip`, plus `recovery.img`.

## What you need

- A Linux PC with Docker.
- **32 GB RAM** recommended (the build alone peaks around 20 GB).
- **About 250 GB free disk**: ~100 GB of source code, ~95 GB of build output, plus a build cache.
- A good internet connection: downloading the source takes a few hours.

## 1. Open the build environment

```bash
scripts/docker-shell.sh ~/los20-src ~/ccache-los20
```

The first time, this creates the build environment (an Ubuntu 22.04 container with all the tools). Then it
opens a shell inside it. In that shell:

- `/src` is where the source code goes (`~/los20-src` on your PC),
- `/note9-atv` is this repo.

The container is limited to 24 GB of RAM so the build can't freeze your PC.

## 2. Download the source

Inside the container:

```bash
/note9-atv/scripts/sync.sh
```

This downloads LineageOS 20, the Note 9 device files, the kernel and the Samsung drivers, each at the exact
version my build used (the list is in `manifest/note9-atv-pinned.xml`).

If the download stops on an error (Google's servers sometimes refuse too many requests at once), just run it
again: it continues where it stopped.

## 3. Apply the changes

```bash
/note9-atv/scripts/apply-patches.sh /src
```

This first checks the source is at the expected version, then applies the patches in `patches/` and copies the
new files from `tree/`. It stops with an error if anything doesn't match, so you never build a half-patched tree.

## 4. Build

```bash
/note9-atv/scripts/build.sh
```

The first build takes 2–3 hours. Later builds are much faster thanks to cache.

The result is in `/src/out/target/product/crownlte/`:

- `lineage-20.0-<date>-UNOFFICIAL-crownlte.zip` — the system to install
- `recovery.img` — the recovery used to install it

Next step: [FLASH.md](FLASH.md).
