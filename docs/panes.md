---
title: Panes
nav_order: 4
---

# Panes
{: .no_toc }

Each pane lists the values of one or more columns, for the tracks left over after the panes to
its left. Right-click a pane's column header for the header menu.

Facet Browser starts where you left it: when foobar2000 starts, each pane has the same items
selected and is scrolled to the same place as when you closed it, and the search box has the same
text.

1. TOC
{:toc}

## Columns

*Header menu › Columns* lists every column definition. The built-in ones are:

| Column | Shows |
|:--|:--|
| Genre | Each genre; tracks without a genre are listed as *(Unknown)* |
| Album artist | Album artist |
| Artist | Artist |
| Date | Date tag |
| Album | Album |
| Track | Track number and title |
| Title | Title |
| Filename | File name without extension |
| Filename.ext | File name with extension |
| Folder | One folder level, see [Folder column](#folder-column) |

You can edit these and add your own in [Preferences](preferences#columns).
**Columns › Preferences** opens that page.

Tracks whose value is empty, for example tracks without an album in a `[%album%]` column, aren't
listed in that pane, as in Facets. They still reach the panes to the right.

### Multiple columns

Normally, picking a column replaces the pane's column. Tick **Columns › Multiple columns** to
show several columns side by side, for example *Album artist* and *Album*: picking a column then
adds it, or takes it out again. The setting stays on even when the pane is down to one column.
The pane lists each unique combination.

To change the order of the columns, drag a column title to its new place. The summary item shows its *All (n ...)* label in every column, each
counting that column's own values, so it stays visible even when you shrink the first column to
nothing (handy for a hidden sorting column).

Several columns may share a name, for example three *A-Z* columns for albums, artists and
titles. The *Columns* menu lists each one and keeps them apart.

### Multi-value tags

A column written with `%<field>%`, like Genre's `%<genre>%`, lists each value of a multi-value
tag separately. A track tagged *Jazz; Soul* appears under both *Jazz* and *Soul*.

Like foobar2000's `%album artist%`, `%<album artist>%` uses the *artist* tag (then *composer*,
then *performer*) for tracks that have no *album artist* tag, such as cue sheets with only an album
performer.

### "The" and "A" in multi-value tags

foobar2000's `$stripprefix()` and `$swapprefix()` only change the first value of a multi-value tag.
Use these instead, with curly brackets, to change every value:

{% raw %}

| Pattern | *The Beatles; The Who* becomes |
|---|---|
| `$stripbranchprefix{%<artist>%}` | *Beatles* and *Who* |
| `$swapbranchprefix{%<artist>%}` | *Beatles, The* and *Who, The* |

Like `$stripprefix()`, they handle *A* and *The* unless you list the prefixes yourself:
`$stripbranchprefix{%<artist>%,The,A,Die}`. A prefix only counts as a whole word, so *Theatre of
Tragedy* stays as it is. Sending the item to a new autoplaylist still finds the tracks tagged
*The Beatles*.
{% endraw %}

### Several values in one column: `|`

A `|` in a column pattern lists every track under each part. `A|%<album artist>%` puts a track
under its letter *and* under its album artist, so the pane shows group entries mixed in with
the artists. Selecting a group entry selects everything under it. Examples:

```
<$upper($left($stripprefix(%album artist%),1))>|%<album artist>%
    A, Abba, Adele, ... B, Beck, ...
<$cut(%date%,3)0s>|[$year(%date%)]
    1990, 1990s, 1991, ... 2000, 2000s, 2001, ...
```

A `|` inside a function's brackets or in `'quoted'` text is plain text.

### Dim and highlight

As in Facets, text in brackets is drawn dimmed: *Song (Live)*, *Album [Deluxe Edition]*,
*{Bonus}*, and the count in *All (12 albums)*. This works in every column and in album art
captions; nothing needs to be set up.

As in foobar2000's playlist view, text between `<` and `>` is drawn dimmed and text between
`>` and `<` highlighted. Repeat them for a stronger effect (`<<<very dim>>>`). The markers are
ignored when sorting, so the group entries above sort among the values they stand for.

Markers around a multi-value field, like `<<<%<album artist>%>>>`, apply to each value, so every
artist is listed once, dimmed.

### Colours

Colours work as in foobar2000's playlist view: `$rgb(r,g,b)` colours the text after it, and
`$rgb()` goes back to the normal colour. Give a second colour for selected rows with
`$rgb(r,g,b,r2,g2,b2)`. `$hsl()`, `$blend()` and `$transition()` work too; give `$blend()` and
`$transition()` their colours with `$rgb()` (plain hex like `FF0000` gives nothing). Examples:

```
$rgb(230,120,60)%<album artist>%
    every album artist in orange
$if($strstr(%genre%,Rock),$rgb(80,160,255))%<genre>%
    Rock in blue, other genres in the normal colour
$blend($rgb(255,0,0),$rgb(0,120,255),1,2)%<artist>%
    halfway between red and blue: purple
$transition(%genre%,$rgb(255,60,60),$rgb(60,120,255))
    each genre fading from red to blue, letter by letter
```

A colour before a multi-value field applies to each value, like the markers above. Colours and
markers can be mixed. Album art labels are shown without them. To colour statistic columns,
see [Statistics › Colours](statistics#colours).

## Folder column

The **Folder** column shows one folder level per pane, starting from your Media Library folders.
Put several Folder panes next to each other to walk down your folder tree:

```
Folder        | Folder           | Folder                  | Filename
Rock >        | Pink Floyd >     | 1973 - The Dark Side... | 01 Speak to Me
Jazz >        | Radiohead >      | 1975 - Wish You Were... | 02 Breathe
```

- Folders that contain more folders are marked with **›**.
- The first Folder pane shows the first level inside your Media Library folder, the next Folder
  pane the level below that, and so on.

## Statistics

*Header menu › Statistics* adds number columns such as Items, Duration or Rating, calculated over
each row's tracks. See [Statistics](statistics) for the full list.

Click a column title to sort by it; click again to reverse the order. Drag a title to move the
column; statistics stay after the pane's own columns.

Drag the line between two column titles to change a column's width. The pane remembers it;
columns you haven't resized share the space left over. *Header menu › Columns › Reset column
widths* goes back to automatic widths.

## Sort by

*Header menu › Sort by* sorts the pane by:

- any of its columns,
- **any other column you have defined**, without showing it. For example, sort albums by a
  column `%album artist% %date%`, so you don't need a hidden sorting column,
- **any statistic, even one that isn't shown**. For example, sort albums by *Last added* without
  showing the date, or
- **Sort by...**: a title formatting pattern you type in, as in the playlist's *Sort by* dialog.

When the pattern or other column gives a row's tracks different values, the lowest one counts.

Pick **Ascending** or **Descending** at the bottom of the menu. Descending puts the newest dates
first. Text is sorted naturally, so *Disc 2* comes before *Disc 10*.

## Display

*Header menu › Display*:

| Option | Effect |
|:--|:--|
| **Columns** | A normal list (default) |
| **Album art (bottom labels)** | A grid of covers with the name centred under each one |
| **Album art (right labels)** | Covers with the name to the right |
| **Album art (no labels)** | Covers only |
| **Summary item** | Show or hide the *All (n ...)* row |
| **Front / Back / Disc / Artist** | Which picture the album art views use. If an item has no picture of that type, the pane shows foobar2000's stub image |
| **Larger art / Smaller art** | Album art size for this pane; Ctrl+mouse wheel over the pane does the same. Ctrl+Shift+mouse wheel changes it in fine steps of 1%, to fit an exact number of columns |
| **Reset art size** | Back to the default size |

Each pane remembers its own size. Changing it redraws the covers on screen sharp at the new
size straight away. Resizing the pane keeps the covers' size, as in Facets: the columns reflow
and the grid is centred.

Changing one pane's columns, statistics or display doesn't send the other panes back to the
top: they keep their scroll position, and album art panes keep the covers already loaded.

In album art views, use the arrow keys, Page Up / Page Down, Home and End to move,
Ctrl / Shift to select several, and Enter or double-click to run the action. Covers load in the
background, the ones on screen first, so after a long scroll they appear without waiting for
the rows you scrolled past. Hover over a name cut off with "..." to see all of it.

In list and album art views, **type the start of a name** to jump to it (in album art views, the
first label line). Type quickly to go further than the
first letter (*bl* for *Blur*), or type the same letter again to step through the items starting
with it. The summary item (*All (...)*) is skipped, and the panes to the right follow once you
stop typing, so they don't slow the typing down.

## Selection logic

*Header menu › Selection logic*:

- **OR (default):** tracks matching *any* selected item. Selecting *Jazz* and *Blues* shows
  both genres.
- **AND:** tracks matching *all* selected items. This is useful with multi-value tags: selecting
  *Jazz* and *Live* in a tag pane shows only tracks tagged with both.

## Managing panes

*Header menu › Pane*:

| Command | Shortcut | Effect |
|:--|:--|:--|
| Insert new pane | | New pane before this one |
| Append new pane | | New pane after this one |
| Remove pane | | Removes this pane (not possible for the last one) |
| Cut pane | Ctrl+X | Copies the pane to the clipboard and removes it |
| Copy pane | Ctrl+C | Copies the pane with all its settings |
| Paste pane | Ctrl+V | Inserts the copied pane before this one; hold **Shift** to insert it after |

Cut and paste is how you **move** a pane. Copy and paste also works between different Facet
Browser panels.

To resize panes, drag the line between them.
