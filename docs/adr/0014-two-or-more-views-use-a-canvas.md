# 14. Two or more views use a canvas

## Context

A view shows a page at a fixed layout size (its viewport). With equal row widths, each view had its own scale. Sizes were hard to compare, and the user could not put a view in a position of their choice.

## Decision

- `app.viewports` is a list of `Viewport` records. Each record is one view. It has an identity (`ident`), a name, a layout size, a position on the canvas (`at`, `placed`) and a stack position (`stack`). A preset only supplies the initial name and size, so the same preset can give more than one view. All tabs use the same records and the same positions.
- The Views popover (`showViewports:`, `drawViews:`) shows one row for each record, in order. A row has width and height fields and a remove button. The fields apply during editing, with the rules of ADR 11: a number below 200 is ignored and the text stays, and a number above 4000 becomes 4000. A row also has a rotate button. It exchanges the width and the height of the record (`rotate:`), and the caption of each view has a rotate mark that does the same (`turnRect:`). In a manual layout, the centre of the view stays in its position. A record with the size of a preset, in portrait or landscape, takes the name of that preset. A record with a different size is named "Custom". "Add View" adds a preset or a Custom record of 800 × 600. There can be 8 views at most, because `tidyViews` tries each division into rows. The popover draws its rows again, and changes its size, when a view is added or removed.
- With two or more views, `fitCanvas` makes the window the canvas: its frame is the visible frame of its display, and the user cannot move or resize it. `fitCanvas` keeps the frame of the system window in `systemFrame` and puts it back when fewer than two views show. It also runs when the display changes. With one view, the window stays the system window.
- `canvasRect` is the surface bounds less the `canvasMargin` default (24 points, 0 to 200) on each edge, less the space for the pill at the bottom. The margin slider in the popover sets this default.
- All views have one scale (`viewScale`). `tidyViews` tries each division of the views into rows, in their order, and keeps the division that permits the largest scale. The scale is not more than 1. Each row and the block are centred.
- The layout is automatic until the user moves a view (`manualLayout`). An automatic layout runs Tidy again after each change. In a manual layout, a new view goes to a free place at the current scale, and the canvas keeps each view inside. If a view cannot fit, Tidy runs. `tidy:` (⌥⌘T and the Tidy button) makes the layout automatic again. When fewer than two views show, the layout becomes automatic.
- A drag of a caption moves the view. The drop position stays, inside the canvas. When the `snapViews` default is on, the top-left corner of the view goes to a 24 point grid from the top-left corner of the canvas. When the user turns snap on in a manual layout, `toggleSnap:` also moves each view to the grid.
- Views can overlap. The view that the user clicked or moved last is in front. The order of the tiles in the surface does not change. The layer `zPosition` and `-[Surface hitTest:]` use the stack position.
- While the window is the canvas, the window drag (ADR 7), the geometry fields (ADR 11), Centre and Fill do nothing.
- `saveViews` writes the layout to the `viewLayout` default after each `placeViews` and `syncViewports`. The value is a dictionary: `views` (an array of dictionaries with `name`, `width`, `height`, `x`, `y`, `placed` and `stack`), `manual` and `scale`. `restoreViews` reads it at launch, before the first tab opens. It limits each size to 200 to 4000 and the count to 8. `placeViews` then keeps each restored view inside the canvas, or runs Tidy if the views do not fit at the saved scale. The UI-test build removes `viewLayout` at launch, so each check starts with no views.

## Consequences

- The empty part of the canvas draws nothing, so clicks go to the windows behind it.
- A change to `canvasMargin` applies at the next `syncViewports` or `arrange`. The popover calls `syncViewports` after each change.
- A margin change keeps the arrangement. In an automatic layout, `tidyViews` keeps the division into rows (`rows`) and only the scale changes. A change to the list of views, a change to a layout size, or Tidy releases the rows.
- In a manual layout, `applyMargin:` keeps a copy of the positions and the scale (`base`) before the first change. `refit` calculates each layout from that copy: the views stay at their place on the screen until the margin gets to them, then they move as one block, then they become smaller. When the margin goes back, the layout goes back. A drag, snap, Tidy or a change to the views discards the copy.
- A pill change in a manual layout can move views to keep them inside. The new positions are saved.
- Brow opens one page for each view, so a restored layout with many views opens many pages at launch.
