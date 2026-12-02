# 13. Brow installs itself in the home Applications folder and updates itself with Sparkle

## Context

A browser engine with known security faults is a risk, and a user does not build Brow again to get a new engine. The app must thus replace itself without help. A silent replacement is possible only where the user can write without an administrator password.

A disk image lets the user drag the app to any folder, but it cannot open the app after the drag. An app that runs from a disk image or from a translocated path is on a read-only volume, so it cannot update itself.

## Decision

- The release is a disk image that contains only `Brow.app`. It has no link to `/Applications`.
- `offerInstall` runs before the window opens. It makes its offer only when the bundle is on a read-only volume, on a translocated path, or in the Downloads folder. A copy in any other folder is where the user put it, so Brow does not ask.
- The install copies the bundle to `~/Applications/Brow.app`, moves an older copy to the Trash, and starts a shell that waits for this process to end. The shell then removes the quarantine attribute from the new copy, opens it, and ejects the disk image.
- The offer is the only window at that time. `applicationShouldTerminateAfterLastWindowClosed:` thus returns NO until the main window exists, and the install does not run the run loop between the offer and the exit. Without these two rules, the close of the offer terminates the app before the copy is in place.
- Sparkle loads at run time from `Frameworks`, as the Chromium plugin does. `browser.m` declares the two Sparkle methods that it calls, so `cargo run` and the UI test bundle need no Sparkle files.
- The updater starts only when `Info.plist` has `SUFeedURL`, and `scripts/build-app` writes that key only when `assets/sparkle-public-key` exists. Automatic checks and automatic installs are on, so Sparkle does not ask the user for permission.
- The feed is the file `appcast.xml` on the latest GitHub release. Each release replaces it, so the feed has one item and no delta updates.
- The EdDSA key of Sparkle is the only proof that an update is genuine while the app has an ad hoc signature.

## Consequences

Do not start the updater when `runsFromDownload` is true. A change of the EdDSA key pair stops updates for each installed copy. When the project has a Developer ID, `scripts/build-app` must sign each nested bundle with it and the release workflow must notarise the disk image, but the feed and the install step do not change.
