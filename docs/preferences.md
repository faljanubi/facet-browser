---
title: Preferences
nav_order: 7
---

# Preferences
{: .no_toc }

Open *File › Preferences › Media Library › Facet Browser*. It has three pages below it:
**Columns**, **Filters** and **Statistics**. *Header menu › Columns › Preferences*,
*header menu › Statistics › Preferences* and *Filter › Preferences* open the matching page
directly. These settings are shared by every Facet Browser panel.

1. TOC
{:toc}

## Columns

*Preferences › Media Library › Facet Browser › Columns*. The list on the left holds the column
definitions shown in *header menu › Columns*.

- Select a column to edit its **Name** and **Pattern**.
- **Add new** creates a column, **Remove** deletes the selected one.
- If you rename a column, panes that use it switch to the new name automatically.
- Several columns may have the same name. Panes keep them apart, also when you reorder,
  rename or remove them.

The **pattern** is foobar2000
[title formatting](https://wiki.hydrogenaud.io/index.php?title=Foobar2000:Title_Formatting_Reference).
Tracks that produce the same text are grouped into one row.

### Useful patterns

| Name | Pattern | Lists |
|:--|:--|:--|
| Year | `$year(%date%)` | Release years |
| Decade | `$left($year(%date%),3)0s` | 1970s, 1980s... |
| Album (with year) | `[%date% - ]%album%` | 1973 - The Dark Side of the Moon |
| Composer | `%<composer>%` | Each composer, multi-value |
| Codec | `$info(codec)` | FLAC, MP3, AAC... |
| Rating | `$if2(%rating%,Unrated)` | 1–5 or Unrated |
| Artist initial | `$upper($left($stripprefix(%album artist%),1))` | A, B, C... |
| Mood | `$if2(%<mood>%,'('Unknown')')` | Each mood; untagged tracks under (Unknown) |

{: .tip }
Write a field as `%<field>%` to list each value of a multi-value tag on its own. Wrap it in
`$if2(...)` to give tracks without the tag a name, like the built-in Genre column does.

**Folder** is built in and can't be edited. See [Folder column](panes#folder-column).

## Filters

*Preferences › Media Library › Facet Browser › Filters*. This list holds the saved filters shown
under the toolbar's **Filter** button.

- Each filter has a **Name** and a **Query** in
  [foobar2000 query syntax](https://wiki.hydrogenaud.io/index.php?title=Foobar2000:Query_syntax),
  for example `%rating% IS 5` or `%added% DURING LAST 1 WEEK`.
- **Add new** and **Remove** work as they do for columns. Renamed filters stay active.

More example queries:

| Name | Query |
|:--|:--|
| Hi-res | `%samplerate% GREATER 48000` |
| Long tracks | `%length_seconds% GREATER 600` |
| This year | `%date% IS 2026` |
| Unrated | `%rating% MISSING` |
| FLAC only | `%codec% IS FLAC` |

## Statistics

*Preferences › Media Library › Facet Browser › Statistics* holds your **custom statistics**.
They appear in *header menu › Statistics* and *Sort by*, below the built-in ones.

- **Name**: the column title.
- **Pattern**: title formatting that gives a number for each track. Tracks without a number
  (empty, or text) are skipped.
- **Combine**: how the numbers of a row's tracks become one value: **Total**, **Average**,
  **Lowest** or **Highest**.

Renaming a statistic keeps it in the panes that show it; removing it removes its column.
See [Custom statistics](statistics#custom-statistics) for examples.

## Library selection

The *Facet Browser* page itself.

| Setting | Default | Meaning |
|:--|:--|:--|
| **Playlist** | `Library selection` | Name of the playlist the *selection playlist* actions use. It's created when needed. |
| **Sort pattern** | `%path_sort%` | Title formatting used to sort tracks before they're added to a playlist. Leave it empty to keep library order. |
| **Statistics › Style** | *(empty)* | How statistic columns look: title formatting with `%value%` and `%statistic%`. See [Statistics › Colours](statistics#colours). |

For example, `%album artist% | %date% | %album% | %discnumber% | %tracknumber%` sorts by artist,
then by album release date, then by track order.

**Reset page** at the bottom of the window restores the defaults of the page you're on (custom
statistics: none).

## Settings file

**Export...** and **Import...** on the *Facet Browser* page move your settings to another
foobar2000 setup, or keep a copy of them.

- **Export...** saves the column definitions, filters, custom statistics, the selection playlist
  name, the sort pattern and the statistics style to a text file. The three fields on the page
  go in as they're shown, applied or not.
- **Import...** loads such a file. It shows what the file holds and asks before replacing
  anything; open panels follow at once. Settings the file doesn't have stay as they are.

The file is plain text you can edit: one `[Section]` per setting, and in the lists one
definition per line as `name<TAB>pattern` (custom statistics: `name<TAB>Total<TAB>pattern`,
with *Total*, *Average*, *Lowest* or *Highest*). Lines starting with `#` are ignored.

What each panel shows (its panes, their columns, statistics, sorting and display) isn't in the
file: it's stored with the panel in foobar2000's layout. To move it too, use foobar2000's own
theme files: *Preferences › Display › Default User Interface › Export Theme* on one setup and
*Import Theme* on the other. Import the settings file as well, so the panes find the columns
they use.
