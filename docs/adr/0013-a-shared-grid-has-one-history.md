# 13. A grid that shows the same page has one history

## Context

Each viewport has its own web view, and each web view has its own history. Viewports that are added later, or that showed different pages for a time, have histories that are different. If Back goes to each web view, the grid splits.

## Decision

- Each `Surface` has a list of addresses (`trail`) and a position (`step`). They apply only when "Same page in all viewports" is selected and the surface has more than one viewport.
- When a surface goes from one viewport to many, `retrace` copies the history of that web view into the list.
- `navigate()` and a navigation that the user starts in a viewport add an entry and remove the forward entries. When separate pages go back to one page, that page is added as an entry.
- Back and Forward change the position and send each viewport to that entry (`-[Tile follow:by:]`). A viewport does a real history step when its own adjacent entry has that address. If not, it loads the address.
- A redirect does not add an entry. The entry takes the address that the first viewport reports on arrival. An address change with no key press or mouse press since the entry was set replaces the entry.
- The swipe gesture of WebKit is off while the list applies, because it moves one web view with its own history.

## Consequences

- Do not select the destination of Back or Forward from a web view history.
- A viewport that loads an entry by its address sends a GET request. A page that came from a form post can be different in that viewport.
- With one viewport, or with separate pages, the web view history is used and the list does not change.
