# LabelForge

LabelForge is a Qt 6 label editor for Linux Wayland desktops. Design labels with text, images, barcodes and Wi-Fi QR codes, export a PDF, or print through an existing CUPS queue. It works locally and doesn’t need an account.

**Current release: 0.1.3 beta.** [Downloads and release notes](https://github.com/peterfixit/labelforge/releases/tag/v0.1.3).

## Install the Debian 13 amd64 package

Download `labelforge_0.1.3-1_amd64.deb`, open a terminal in its directory, and run:

```sh
sudo apt install ./labelforge_0.1.3-1_amd64.deb
```

Open **LabelForge** from the application menu in a Wayland session. To remove the package, run `sudo apt remove labelforge`; this keeps saved designs. The package is built for Debian 13 (amd64), not Fedora or Arch.

## Build and install from source (Fedora / Arch / Debian)


Extract the archive and run `bash install.sh`. The script installs build dependencies, compiles, runs tests, and installs to `~/.local/bin`. It does not alter CUPS queues or send a print job. Use `bash install.sh --no-deps` if dependencies are already installed. Native Wayland launcher only; no X11-specific code. Package names may vary by distro repository. If Zint is not packaged, install its CLI separately and use `--no-deps` after installing the other dependencies.

## First launch

The default is DK-22210, 29 mm white continuous stock, 75 mm cut length (a provisional editable length, not a recovered last print length). Select your installed CUPS queue. The app prefers `QL-800` when present. Last editor contents, media, printer, copies and cutter checkbox persist between sessions. Generic templates: blank, identification, address, equipment/serial, service/date, warning. No company branding.

Create objects, drag to position, edit dimensions and content in the property panel, then click Apply properties. Save label files into the default library folder to list them in the library. Open external `.lbf` files or import images. The QR/barcode feature invokes Zint locally. The history tracks accepted CUPS submissions, not verified physical output. The QR preview is generated from the entered data; scan the first physical test before batch printing.

## Print safety and limits

The app creates a PDF in the roll-feed orientation and submits it to CUPS asynchronously using `lp`, a custom page size and fit-to-page. Match the installed roll and the queue's supported media option before printing; not all CUPS drivers accept custom dimensions or Brother cutter options. Export PDF for inspection and manually select stock in the system print dialog if the custom option is unsupported. Use one test copy before larger batches. Red/black DK-22251 is included in the catalog and supports two-colour design/PDF export; physical two-colour printing is deliberately blocked in this preview until a Brother raster backend can be verified. Round media preview clips to the outer circular boundary; CD/DVD centre-hole layout is not automatically masked. Other printers use custom media with their own CUPS drivers. No automatic media detection, calibration, queue deduplication, cancellation, CSV batch import, or direct raster backend in this preview. No claim of physical printing support beyond what the installed driver accepts. The editor does not migrate historical print files automatically; historical roll formats are included, not prior designs. 

## Catalog source

Brother Australia QL-800 consumables list: https://support.brother.com/g/b/colist.aspx?c=au&cao=roll&lang=en&prod=lpql800eas

The 24 named presets cover the listed QL-800 roll family plus custom stock. Wide 102/103 mm QL-1100-series media is not a QL-800 preset. Regional roll codes may differ. Catalog and printer-driver support are distinct.

## Verification status

The Debian 13 amd64 Qt 6 build, packaged executable startup, Wi-Fi payload unit tests, QR generation and decoding, and a sample 29 mm PDF render passed. Startup tests used Qt’s offscreen test platform. Physical printing, real phone Wi-Fi onboarding, and a native desktop session were not tested for this release. The installer records build errors with timestamps in `~/Downloads/logs`. Runtime logs use the same directory. Wi-Fi QR credentials are contained in saved designs, autosave and print history; they are not deliberately written to diagnostic logs. Treat exported QR images and PDFs as sensitive.

## Remove a source installation

Remove `~/.local/bin/labelforge`, `~/.local/share/applications/labelforge.desktop` and `~/.local/share/icons/hicolor/scalable/apps/labelforge.svg`. Saved labels remain in the application data directory, typically `~/.local/share/LabelForge/LabelForge`; remove only if you intend to delete your designs.

## 0.1.1 changes

Capture the local media-list widget by value in the Qt signal callback; block redundant signals during media-list synchronization and initialize the selected row from restored media. No other feature changes. Native compilation remains unverified in the packaging environment.

## 0.1.2 changes

For a QL-800/QL800 queue with 29 mm continuous media, render the label to a 300 DPI bitmap, pack a monochrome 306-dot active area into a one-page PDF centered on 29 mm physical stock, and use the previous known-good CUPS submission options without forcing a custom media size. The queue must already be configured for the loaded roll and desired cut length. Labels that would clip at the roll edges or have no black pixels are rejected before submission. The Export PDF action produces the same print-ready PDF for this profile. Other stock uses the previous generic PDF path. No PMHS integration, printer queue changes, or automatic print jobs. Existing designs and preferences are retained. The 1-bit PDF encoder was independently compiled and rendered; full Qt integration and physical output remain unverified.


## 0.1.3 changes — Wi-Fi QR generator

Click **Wi-Fi QR** in the editor toolbar. Enter the exact SSID, select security, enter the password if needed, optionally tick Hidden network, and click Insert QR code. The code is inserted as a normal movable, resizable QR object; the current design and label media are not replaced. No new dependencies, online services, or Home Assistant configuration are needed. WPA/WPA2 Personal is the default; compatible WPA3 transition networks can use WPA, while WPA3-only SAE has a separate option (phone support varies). Open networks omit the password. WEP is offered for legacy compatibility, not recommended for new networks. Special characters are escaped according to the ZXing Wi-Fi QR convention. Wi-Fi payloads are passed to Zint via a private temporary file rather than command-line arguments. Saved designs and history contain the password and a scannable QR image; do not share them unintentionally. Existing saved labels and printing code are unchanged. Automated checks cover compilation, startup and Zint QR generation. Scan a test label before sharing it. Run `g++ -std=c++17 tests/wifi_payload_test.cpp -o /tmp/labelforge-wifi-test && /tmp/labelforge-wifi-test` to test the standalone encoder.

References: https://github.com/zxing/zxing/wiki/Barcode-Contents and https://zint.org.uk/manual/chapter/4/.
