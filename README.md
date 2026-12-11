<img src="assets/icon.svg" width="64" alt="">

# Brow

Brow is a macOS browser for presenting interactive prototypes. Set the window to the size you designed for, show one page in many views side by side, choose WebKit or Chromium for each tab, and hide the controls when you’re ready to present.

![The Counterform prototype in a rounded Brow window. The floating pill below it shows Back, Forward, Reload, the page address, and window controls.](assets/screenshots/window.jpg)

## Install

Ask your agent to install Brow. Copy the prompt below and paste it into Claude Code or another coding agent.

<details>
<summary>Prompt to install Brow</summary>

```text
Install the Brow browser on this Mac by building it from source. Follow these steps in order, and stop and tell me if a step fails.

1. Check the machine. Run `uname -m` and `sw_vers -productVersion`. Brow needs an Apple silicon Mac (arm64) and macOS 14 or later. If either check fails, stop and tell me.

2. Install the Xcode command line tools. Run `xcode-select -p`. If it fails, run `xcode-select --install`, tell me to finish the installer window that opens, and wait until `xcode-select -p` succeeds. Then confirm that `clang --version`, `git --version` and `curl --version` work.

3. Install Rust. Brow uses the Rust 2024 edition, so it needs Rust 1.85 or later. If `cargo --version` fails, install rustup with:
   curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
   then run `source "$HOME/.cargo/env"`. If Rust is already installed but older than 1.85, run `rustup update stable`.

4. Get the code. Clone https://github.com/joehornby/brow into ~/Developer/brow, or run `git pull` there if it already exists.

5. Build the app. From the repository root, run `scripts/build-app`. The first build downloads the Chromium distribution and checks its digest, so it takes a few minutes. The script prints the path to target/Brow.app when it succeeds.

6. Install the app. Quit Brow if it is running, then replace any copy in Applications:
   rm -rf /Applications/Brow.app && ditto target/Brow.app /Applications/Brow.app
   If /Applications is not writable without admin rights, use ~/Applications instead.

7. Open it with `open /Applications/Brow.app` (or the ~/Applications path) and tell me where it was installed. The app has a local ad hoc signature. Because it was built on this Mac and not downloaded, Gatekeeper does not quarantine it.

To update Brow later, repeat steps 4 to 6.
```

</details>

## Navigate from the pill

The address field shows the current hostname, including the port for local demos. Click it to select the full URL. Type an address or search term and press **Return** to navigate, or **Esc** to cancel. Back, Forward, and Reload sit beside the field. The history arrows dim when there’s nowhere to go in that direction.

Press **⌘L** to open the larger address and tab palette, even while the pill is hidden. Type part of an open tab’s title or URL, then use the arrow keys and Return to switch to it.

## Set the frame

Brow opens centred at **1200 × 800 points**, or as large as the display allows. Click the resize icon in the floating toolbar to set the width, height, and position. Drag the **Width** and **Height** sliders, or click a slider to jump near a tenth of the range. You can also type a number, and a number that is larger than the screen snaps to the screen size. Edits take effect as you type, so you can find a responsive breakpoint while the prototype is running. Press **⌥⌘C** to centre the result. To move the window, drag near the top edge, or hold **Option** and drag anywhere on the page. These controls apply to one page. With two or more views, the canvas sets the size.

## Present at that size

Press **⇧⌘F** for **Focus mode**. Brow gives the presentation its own full-screen Space while keeping the page centred at your chosen dimensions. A gradient drawn from the visible page slowly settles around it. For a consistent background across demos, choose a solid colour in **Settings → Window**. Press **⌘ + backslash** to hide the toolbar, and **⇧⌘F** again to return to your original window.

![The same prototype in Focus mode, centred at its original size against Brow’s page-coloured backdrop with the toolbar hidden.](assets/screenshots/focus.jpg)

## Show one page in many views

A view shows the page at a fixed layout size, its viewport. Click the devices icon in the floating toolbar to open **Views**.

### Add and change views

- **Add:** click **Add View** and select a preset: **iPhone**, **iPhone Duo**, **iPhone Duo, open**, **iPad** or **Desktop**. Select **Custom Size…** for a view of 800 × 600 points. You can add the same preset more than one time, up to 8 views.
- **Resize:** type a width and a height, from 200 to 4000 points, in the row of the view. The view changes while you type. A preset with a different size gets the name **Custom**.
- **Rotate:** click the rotate button in the row, or the rotate mark at the end of the label below the view. The width and the height change places, and the view keeps its name.
- **Remove:** click the remove button at the end of the row.

With one view, Brow keeps the usual window. The page lays out at the size of the view, then scales to fit the window. Remove all the views to go back to one page that fills the window.

### Arrange views on the canvas

With two or more views, the Brow window becomes the canvas. The canvas fills the usable area of the display, and you cannot move or resize it. Each view looks like a separate window, with a label below it that gives its name and its size. All views show at the same scale, so you can compare their sizes. A view does not show larger than its layout size.

At first, Brow arranges the views automatically, in rows, at the largest scale that fits. To move a view, drag its label. The labels hide with the toolbar, so show the toolbar first. The view stays where you release it and comes to the front. Views can overlap. After you move a view, the layout stays as you made it.

- **Snap to grid** puts the top-left corner of a view on a 24 point grid when you release it.
- **Margin** sets the empty space at each edge of the canvas, from 0 to 200 points. Views cannot go into the margins. When you drag the slider, the arrangement stays the same. If the views do not fit, they become smaller together.
- **Tidy**, or **⌥⌘T**, arranges the views automatically again.

Brow keeps the views, their sizes and your layout when you quit. If a saved view is outside the canvas, for example on a smaller display, Brow moves it inside.

### Same page or different pages

Each view scrolls independently. When you follow a link in one view, the other views go to the same address. The address field, Back, Forward and Reload apply to all the views.

To show a different page in each view, clear **Same page in all views**. An address bar then shows below each label. Type an address or a search term in it and press **Return** to change that view only. A link changes only its own view. Click a view to select it. Its label turns blue, and the toolbar controls apply only to that view. Press **⌘ + backslash** to hide the toolbar, the labels and the address bars together before you present, so that only the views show. The views do not move or change size. When you select **Same page in all views** again, all the views go to the page in the selected view.

Apple does not publish the point sizes of the iPhone Duo displays, so those two sizes are estimates from its pixel sizes.

## Copy a view as an image

Click the camera icon in the floating toolbar to copy a view to the clipboard. The image shows only the page, at the layout size of the view and at the resolution of the display. It has no label, no rounded corners, no shadow and no background. The view flashes when the image is on the clipboard.

With one view, or with no views, Brow copies the page immediately. With two or more views, the pointer becomes a crosshair. Click the view that you want. To stop without a copy, press **Esc** or click the camera icon again.

## Compare WebKit and Chromium, tab by tab

Open the same prototype in two tabs. In **Settings → Browser**, set **Current tab** to Chromium for one and WebKit for the other. Use **⌘1** and **⌘2** to switch between them at the same window size. Changing engines reopens the URL. Each engine has its own cookies and site storage, so a signed-in demo may need signing in twice.

WebKit is the default for new tabs. You can change that default in the same panel. Brow loads its bundled Chromium Embedded Framework when you first open a Chromium tab.

## Keyboard controls

| Action | Shortcut |
| --- | --- |
| Open the address and tab palette | ⌘L |
| Choose a matching tab in the palette | ↑ or ↓, then Return |
| Cancel an address edit or dismiss the palette | Esc |
| Open or close a tab | ⌘T / ⌘W |
| Switch to a numbered tab | ⌘1–9 |
| Go back / forward | ⌘[ / ⌘] |
| Reload | ⌘R |
| Toggle the toolbar | ⌘ + backslash |
| Centre the window / fill the usable screen | ⌥⌘C / ⌥⌘F |
| Arrange the views automatically (Tidy) | ⌥⌘T |
| Toggle Focus mode / regular full screen | ⇧⌘F / ⌃⌘F |
| Open Settings | ⌘, |

## Build and run

Brow runs on Apple silicon Macs with macOS 14 or later. Install Rust and the Xcode command line tools, then run the following from the repository root.

```sh
scripts/build-app
open target/Brow.app
```

The first build downloads the pinned Chromium distribution and verifies its digest. Later builds reuse the local copy until the pin changes. You can move the self-contained app bundle to Applications. For a WebKit-only development run, use `cargo run`.

Rust manages tabs and navigation. AppKit draws the window, palette, and toolbar. The [Gecko experiment](experiments/gecko) tracks work on Firefox engine integration.

### Native integration checks

```sh
BROW_UI_TEST=1 scripts/build-app
target/ui-test/Brow.app/Contents/MacOS/Brow --use-mock-keychain
target/ui-test/Brow.app/Contents/MacOS/Brow --use-mock-keychain -TestReduceMotion YES
target/ui-test/Brow.app/Contents/MacOS/Brow --use-mock-keychain -TestViewports webkit
target/ui-test/Brow.app/Contents/MacOS/Brow --use-mock-keychain -TestViewports chromium
```

The checks use a separate app bundle and exercise page loading in both engines, keyboard navigation, interrupted tab transitions, and shutdown.

### Versions and releases

The version in `Cargo.toml` is the only source. `scripts/build-app` writes it into the app bundle, so Finder shows it in **Get Info**. To make a release, give the new version to the release script.

```sh
scripts/release 0.2.0
git push origin HEAD v0.2.0
```

The script sets the version in `Cargo.toml` and `Cargo.lock`, commits the change, and adds the annotated tag `v0.2.0`. When you push the tag, the **Release** workflow builds `Brow.dmg` and attaches it to a GitHub release.

### Installer and updates

`scripts/build-dmg` makes `target/Brow.dmg`, a disk image that contains the app. A user can drag Brow from the disk image to any folder. If the user opens Brow from the disk image or from the Downloads folder, Brow offers to install itself. It copies itself to `~/Applications`, opens from there, and ejects the disk image. A copy that is already in `~/Applications` goes to the Trash.

Brow updates itself with [Sparkle](https://sparkle-project.org). It reads the feed `appcast.xml` from the latest GitHub release, downloads a new version in the background, and installs it when the user quits. The updater is on only when the build has a public update key. To set up the keys one time, do these steps.

```sh
sparkle="$(scripts/fetch-sparkle)"
"$sparkle/bin/generate_keys"
"$sparkle/bin/generate_keys" -p > assets/sparkle-public-key
"$sparkle/bin/generate_keys" -x sparkle-private-key
gh secret set SPARKLE_PRIVATE_KEY < sparkle-private-key
rm sparkle-private-key
```

The private key stays in your login Keychain and in the repository secret. Commit `assets/sparkle-public-key`. If you lose the private key, installed copies cannot accept an update.

The app has an ad hoc signature until the project has a Developer ID. macOS blocks a downloaded app that has an ad hoc signature. To open it the first time, the user must go to **System Settings → Privacy & Security** and click **Open Anyway**.

### Browser engine versions

WebKit is the macOS system framework, so macOS updates keep it current. Chromium is a CEF build that `scripts/fetch-cef` pins by version and SHA-256 digest. Each Monday, the **Update Chromium** workflow looks for a newer stable CEF build. If it finds one, it builds the app and opens a pull request. The pull request is a draft if the build fails. Do the native integration checks before you merge it.

To do the same update by hand, run the update script, then build the app.

```sh
scripts/update-cef
scripts/build-app
```

The workflow needs the repository setting **Settings → Actions → General → Allow GitHub Actions to create and approve pull requests**.

### No code comments

Code comments are not permitted. `cargo test --test no_comments` fails when a tracked source file has more comment lines than `tests/comment-baseline.txt` allows. Decisions that the code cannot show are in [docs/adr](docs/adr).
