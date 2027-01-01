# Changelog

## Next version (not released yet)

### Changed

- When an item has no cover, album art panes show foobar2000's stub image, as the album art
  viewer does. Contributed by MathieuLalonde (#16)

### Fixed

- Clearing the search keeps the pane selection, as in Facets: the selected item stays selected
  and is scrolled to the top of the pane. With *Run on single click* and a *Send to selection
  playlist* action, the selection playlist is filled again with every track of that selection.
  Contributed by MathieuLalonde (#15)
- The text next to **Export...** / **Import...** on the Facet Browser preferences page was cut off
  at some display sizes. Reported by DClaville
- Albums can be dragged from album art panes to a playlist, as from list panes. Pressing the mouse
  button on one of several selected covers keeps them all selected, so they can be dragged
  together. Reported by omega-heiki

## 1.4.2 (2026-12-26)

### Fixed

- **Import** kept no column, filter or statistic whose name starts with `#` (it read those lines
  as comments). Reported by ASopH
- Scrolling an album art pane with the mouse wheel no longer drifts by a pixel per step at some
  pane sizes, so the rows stay lined up with the top edge. Reported by Stanislav (zrnovish-pixel)

## 1.4.1 (2026-12-17)

### Changed

- Text in brackets is drawn dimmed, as in Facets: *Song (Live)*, *Album [Deluxe Edition]*, and
  the count in *All (12 albums)*, in list panes and album art captions. Reported by Stanislav
  (zrnovish-pixel)

## 1.4.0 (2026-12-14)

### New

- **Export...** and **Import...** on the *Preferences › Media Library › Facet Browser* page save
  your columns, filters, custom statistics, selection playlist, sort pattern and statistics
  style to a text file and load them in another foobar2000 setup. Requested by ASopH

### Changed

- **Ctrl+Shift+mouse wheel** over an album art pane changes the art size in fine steps of 1%, so
  you can fit an exact number of columns. Ctrl+mouse wheel still changes it in steps of 10%.
  Requested by dreampillet
- A pane whose source is a playlist follows changes to that playlist at once. It used to wait
  0.4 s, which showed when one Facet Browser fills the playlist another one browses. Changes to
  the library still wait for a burst of edits to settle. Reported by dreampillet
- Faster start: album art is decoded on several threads, so a screenful of covers appears about
  twice as fast, and the panes are filled as soon as foobar2000 has loaded the library
- Clicking empty space in an album art pane clears its selection, so the pane passes on all its
  tracks, as clicking empty space in a list pane does. Requested by dreampillet

### Fixed

- With a *Random* or *Shuffle* playback order, starting playback from Facet Browser (double-click,
  Enter, or an action that starts playing) now starts on a random one of the tracks, as in
  Facets, instead of always the first. Reported by dreampillet
- Album art grids are centred in the visible part of the pane. They were centred on the width
  including the scrollbar, so they leaned slightly to the right. Reported by dreampillet
- After switching between light and dark mode, the toolbar buttons kept the old theme's colours
  until foobar2000 was restarted

## 1.3.6 (2026-12-10)

### New

- With *Run on single click* and *Send to selection playlist*, the selection playlist follows
  library changes, as in Facets: tracks that are added, deleted, moved, converted or retagged
  are added to or removed from it without a click. Only what changed is touched, so playback
  carries on. A playlist you've edited yourself is left alone. Requested by koupa

## 1.3.5 (2026-12-09)

### New

- **Play** action, as in Facets: plays what you pick without adding to, replacing or reordering
  any playlist. It starts at the first of the tracks in the active playlist (or the browsed
  playlist, with the *Playlist* source) and selects their entries there, like double-clicking
  in the playlist. Tracks that aren't in it play through the playback queue, ahead of anything
  already queued. A single click only selects, even with *Run on single click*. Requested by
  Satoo-8b-fp16 (issue #6)

## 1.3.4 (2026-12-07)

### Changed

- Built with foobar2000 SDK 2026-12-03 (was 2026-10-01), which fixes many bugs throughout the SDK,
  including its list control used by the panes

## 1.3.3 (2026-12-07)

### Changed

- The toolbar looks like Facets': its buttons and search box fill the framed bar edge to edge,
  separated by single lines, instead of floating with gaps around them
- The action button's **▾** sits right after the action's name, like *Library ▾* and *Filter ▾*,
  without a divider. Clicking the name runs the action; clicking the ▾ (or right of it) opens the menu

## 1.3.2 (2026-12-07)

### Changed

- Column titles use the *Default* font from Preferences, like the playlist's column titles
  (1.3.0 used the *Lists* font)
- When nothing is to the right of the search box, it reaches the toolbar's right edge, so its
  drop-down arrow lines up with the panes' scrollbar arrows

### Fixed

- A click on the line between two column titles saved that column's width even when the width
  didn't change. From then on the column kept that width instead of sharing the pane's width
  when the window was resized. Only a drag or double-click that changes the width saves it now;
  *Columns › Reset column widths* clears widths saved before

## 1.3.1 (2026-12-04)

### Changed

- Right-clicking an item (a cover or a list row) shows the actions (*Send to...*, *Add to...*)
  again, above foobar2000's track commands, as in Facets. The current action is in bold

### Fixed

- Enter did nothing in album art panes: the host window took the key before the pane saw it.
  It now runs the action, like a double-click
- A pane restored at startup could open one row higher than it was left, when the top row was
  only partly in view

## 1.3.0 (2026-12-04)

Settings from 1.2.x carry over. Going back to 1.2.x afterwards starts each Facet Browser panel
with the default layout; the Preferences settings (columns, filters, statistics) are kept.

### New

- Facet Browser starts where you left it: each pane's selection and scroll position, and the
  search text, come back when foobar2000 starts. While the library is still loading, the selection
  is applied as soon as its items are there
- Faster start: the panes fill as soon as foobar2000 has loaded the library, instead of waiting
  another 0.4 s, and reading the library is about 15% faster. With an 18,000-track library the
  panes and covers are there about 0.24 s after foobar2000 starts (was about 0.64 s)
- `$stripbranchprefix{...}` and `$swapbranchprefix{...}` for column patterns: remove *The* / *A*
  from, or move it to the end of, every value of a multi-value tag (`$stripprefix()` only changes
  the first). Autoplaylists made from such an item still find the tracks
- Colours in column patterns, as in foobar2000's playlist view: `$rgb()`, `$hsl()`, `$blend()`
  and `$transition()`, with a second colour for selected rows. A colour before a multi-value field
  applies to each value
- Statistics can be dimmed, highlighted or coloured: *Preferences › Facet Browser › Statistics ›
  Style*, a pattern with `%value%` and `%statistic%`, e.g. `<%value%>` dims them all
- A **×** in the search box clears the search, like Esc
- Type-to-find also works in album art panes, by the first label line
- *Middle click* action, chosen in the action button's **▾** menu, separate from the double-click
  action (e.g. double-click adds, middle-click sends). It acts on the clicked item, or on the
  selection when a selected item is clicked. *Nothing* by default, which keeps middle-drag
  scrolling

### Fixed

- Statistic columns were sized for the longest value the statistic could ever have (e.g. Duration
  for "00d 00:00:00"), so they were much wider than their values. They now fit their widest value
  in the pane, or their title. Columns you resize yourself keep your width
- Column titles used the small default Windows font instead of the list font from Preferences, so
  the headers were shorter than the playlist's
- Typing to find an item: the summary item (*All (...)*) no longer catches every word starting
  with A, and typing more than two letters works again. Keys typed in a row are measured from when
  they were pressed, and the panes to the right update once typing pauses instead of after every
  key

## 1.2.1 (2026-12-03)

Settings from 1.2.0 carry over.

### Fixed

- `%<album artist>%` only read the *album artist* tag, so tracks without one (e.g. cue sheets with
  only an album performer) were missing from such columns. Like `%album artist%`, it now falls back
  to *artist*, *composer* and *performer*

## 1.2.0 (2026-12-01)

Settings from 1.1.0 carry over.

### New

- Column titles can be dragged to change the order of the columns (statistics stay after the
  pane's own columns)
- *Sort by* lists every defined column, not only the pane's own, so a pane can be sorted by a
  column it doesn't show (no more hidden sorting columns)
- *Sort by › Sort by...* sorts a pane by any title formatting pattern, like the playlist's *Sort by*
  dialog

### Changed

- *Multiple columns* is a setting of its own: it stays on when the pane is down to one column, and
  turning it on no longer adds a column
- Tracks with an empty value (e.g. no album in a `[%album%]` column) are no longer listed or
  counted as a blank item, as in Facets; they still reach the panes to the right
- The toolbar has a frame like other Default UI elements
- *Show now playing* carries on past a pane where the playing track has no entry

### Fixed

- Filters and searches using `DURING LAST` (e.g. *Recently added*, `%added% DURING LAST 1 WEEK`)
  found nothing. They now work and stay current as time passes
- Dim/highlight markers around a multi-value field (`<<<%<album artist>%>>>`) only applied to the
  first value, so an artist could be listed twice, dimmed and not dimmed
- Under Wine, column headers and the search box's drop-down button were light in dark mode

## 1.1.0 (2026-11-27)

Settings from 1.0.3 carry over.

### New

- Several columns can have the same name, as in Facets (e.g. three *A-Z* columns for albums,
  artists and titles). Panes and the *Columns* menu keep them apart, also when columns are
  reordered, renamed or removed in Preferences
- Layout editing mode and scratchboxes: right-clicking a pane adds its options (*Columns*,
  *Statistics*, *Sort by*, *Display*, *Selection logic*, *Pane*, *Show toolbar*) to
  foobar2000's layout menu, so Facet Browser can be set up there
- Album art views show a tooltip with the full name when a label is cut off

### Changed

- Much faster when a pane's columns change on large libraries: only the panes that changed
  are read again, the others and all statistics are kept, and panes are grouped in parallel.
  With 230,000 tracks a column change takes about 0.15 s instead of about 1 s, and selecting
  an item updates the other panes about four times faster
- Uses about 30% less memory with large libraries (about 350 MB instead of 510 MB with
  230,000 tracks)
- The summary item shows its *All (n ...)* label in every column of a multi-column pane, each
  counting that column's own values, so it stays visible when the first column is hidden
- Album art views load the covers on screen first; covers scrolled past are no longer loaded
  before them
- Labels under album art are centred, as in Facets

### Fixed

- Statistic columns were wider than needed: their title was measured with the list's font
  instead of the header's smaller one
- The drop-down arrows on the Source and Filter buttons showed as boxes under Wine; they are
  now drawn instead of using a text character
- A column removed in Preferences stayed behind in panes as a hidden placeholder: *Multiple
  columns* stayed ticked and sorting by a statistic could pick the column next to it
- Summary item labels no longer double a final "s" ("All (19 letters)", not "letterss")
- Changing one pane's columns, statistics or display no longer sends the other panes back to the
  top: they keep their scroll position, and album art panes keep the covers already loaded
  instead of loading them all again
- In album art panes the column header cut off statistic titles in narrow panes; each title now
  gets the room it needs
- Changing the album art size (Ctrl+mouse wheel, Larger/Smaller art) no longer shows the covers
  stretched and then sharpening a moment later: the covers on screen are redrawn sharp at the
  new size right away
## 1.0.3 (2026-11-26)

Settings from 1.0.2 carry over.

### New

- Custom statistics: define your own in *Preferences › Media Library › Facet Browser ›
  Statistics* with a name, a title formatting pattern that gives a number per track (e.g.
  `$max(%play_count%,%lastfm_play_count%)`) and how to combine the numbers: Total, Average,
  Lowest or Highest. They are listed under the header menu's *Statistics* and *Sort by*, and
  work like the built-in statistics
- Album art size per pane: *Display › Larger art / Smaller art / Reset art size*, or
  Ctrl+mouse wheel over an album art pane
- Toolbar items can be hidden one by one: right-click the toolbar and untick Source button,
  Filter button, Search box, Action button or Help button
- With the *Playlist* source, selecting items in a pane selects the matching tracks in the
  playlist and scrolls to the first one; *All* clears the playlist selection

### Changed

- The Preferences page is split up: *Facet Browser* keeps the Library selection settings,
  and Columns, Filters and Statistics have a page each below it, with room for longer lists.
  *Columns › Preferences* and *Filter › Preferences* open their own page

### Fixed

- Flicker while the panel or window is resized: the list panes were wiped to an empty
  background before every repaint
- Album art panes keep their cover size when the panel is resized, as in Facets: the columns
  reflow and the grid is centred, so covers show at once instead of loading again

## 1.0.2 (2026-11-24)

Settings from 1.0.1 carry over.

### New

- Show now playing: selects the playing track pane by pane and scrolls to it. Where a track
  has several entries in a pane, the most specific one is picked. A search that hides the
  track is cleared; filters are left alone. In the column header's right-click menu
- Panels that follow the selection, such as Album Art and Properties, now show what is
  selected in Facet Browser, even when nothing is playing
- With "Run on single click" on, a double-click or Enter starts playback: single clicks
  browse, double-click plays

### Changed

- All of Facet Browser's own commands are in the column header's right-click menu: the
  actions (for the pane's selection), Show now playing, Columns, Statistics, Sort by,
  Display, Selection logic, Pane and Show toolbar. Right-clicking an item shows
  foobar2000's track commands only

## 1.0.1 (2026-11-22)

Fixes and features from the feedback on Hydrogenaudio. Settings from 1.0.0 carry over.

### New

- Run on single click (bottom of the action button's ▾ menu): the action runs on every
  selection change. Not used for the new playlist / new autoplaylist actions
- `|` in column patterns, like Facets: `A|B` lists each track under A and under B
- foobar2000's `<dim>` and `>highlight<` markers in column patterns are drawn as in the
  playlist view, and ignored for sorting
- Column widths are remembered per pane; *Header › Columns › Reset column widths* returns
  to automatic widths

### Fixed

- Clicking a column header now sorts; click again to reverse
- Sort, statistics and display changes no longer reload the whole library
- "Send to selection playlist, keep playing playlist": if the selection playlist is the one
  playing, it's kept as "Library selection (playing)" and a fresh selection playlist is made
- Album art views: the header spans the pane again after resizing
- Narrow panels: the action button shrinks instead of covering the search box
- The search history drop-down follows dark mode, fits its entries, and doesn't open when
  the history is empty

## 1.0.0 (2026-11-20)

First public release.

- Linked panes with summary items, multi-select and OR / AND selection logic
- Folder column (one folder level per pane, relative to the Media Library folder)
- Columns, multiple columns, statistics and "Sort by" any column or statistic
- Album art views (bottom labels, right labels, no labels)
- Toolbar with Source, Filter, Search with history, and the action button
- Send to / add to playlists, new autoplaylist with an exact query
- Preferences page for shared column and filter definitions
- 64-bit and 32-bit foobar2000 2.x, follows foobar2000's dark mode
