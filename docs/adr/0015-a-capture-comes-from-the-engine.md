# 15. A capture comes from the engine

## Context

The user wants an image of one view for a document or a design tool. A screen capture of the window includes the scaled tile, its rounded corners, its shadow and the windows behind the canvas.

## Decision

- `capturePage:` in the `BrowPage` protocol asks the engine for an image of the visible page. WebKit uses `takeSnapshotWithConfiguration:`. Chromium uses `Page.captureScreenshot` in PNG format through the in-process DevTools observer of ADR 2.
- The image has the layout size of the view in points, at the backing scale of the display. It does not depend on the scale of the tile. Chromium ignores the scale of `Emulation.setDeviceMetricsOverride` for a screenshot, and the bounds of a WebKit tile are the layout size (ADR 12).
- `ChromiumPage` keeps one reply for each DevTools message identifier (`captureReplies`), so a capture can run while a page sample for the Focus backdrop is not complete. A page sample does not start while a reply is pending.
- `capture:` writes PNG and TIFF data to the general pasteboard, then `-[Surface flash:]` shows a short white layer on the tile.
- `captureView:` captures immediately when the surface has fewer than two tiles. With two or more, it puts a `Picker` view on the content view of the window. The picker shows a mark on the view below the pointer, and a click on a view captures it. Escape, a click on the camera button, a tab change, the palette, a hidden toolbar or a window that is not key ends the selection.

## Consequences

- The capture shows only the visible part of the page, not the full scroll height.
- The empty part of the canvas does not receive clicks (ADR 14), so a click there goes to a different app and ends the selection.
- The check for a capture calls `capturePage:` directly, so it does not change the clipboard of the user.
