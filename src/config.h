#pragma once

// Per-panel settings of a Facet Browser element (each pane's columns, statistics and display,
// plus the toolbar state). Column and filter *definitions* are global, see globals.h.

namespace fb {

	// Statistics, in the order Facets lists them.
	enum class Stat : uint32_t {
		Bitrate, Duration, FirstAdded, FirstPlayed, FirstRelease, Index, Items, LastAdded,
		LastModified, LastPlayed, LastRelease, LosslessRatio, Played, PlayedDuration, Rating,
		Subitems, TotalPeak, TotalSize,
		FileCreated,   // appended later; keeps stored values of the others stable
		Count
	};
	const char* statName(Stat s);
	const char* statDescription(Stat s);
	// Name of a statistic id: a built-in Stat or a custom statistic (kCustomStatBase + index).
	pfc::string8 statLabel(uint32_t id);
	const std::vector<uint32_t>& statMenuOrder();   // all stats, alphabetical

	enum class Display : uint32_t { Columns = 0, ArtBottom = 1, ArtRight = 2, ArtNone = 3 };
	enum class ArtType : uint32_t { Front = 0, Back = 1, Disc = 2, Artist = 3 };
	enum class Source : uint32_t { Library = 0, Playlist = 1, Automatic = 2 };

	enum class Action : uint32_t {
		SendToSelectionKeepPlaying = 0,
		SendToSelection = 1,
		SendToCurrent = 2,
		SendToNew = 3,
		SendToNewAutoplaylist = 4,
		AddToSelection = 5,
		AddToCurrent = 6,
		Play = 7,
		Count
	};
	const char* actionName(Action a);
	const char* actionDescription(Action a);

	struct PaneConfig {
		std::vector<pfc::string8> columns;   // column names (global definitions or "Folder")
		std::vector<uint32_t> stats;         // Stat values, in display order
		Display display = Display::Columns;
		ArtType artType = ArtType::Front;
		bool summary = true;                 // "All (n ...)" item
		bool andLogic = false;               // selection logic; OR is the default
		int32_t sortColumn = 0;              // index into columns followed by stats
		bool sortDescending = false;
		int32_t sortStat = -1;               // >= 0: sort by this Stat (shown or not), overrides sortColumn
		uint32_t weight = 1000;              // relative width
		// column widths set by the user, in 96-DPI pixels; key: column name, or "stat:<n>" for a statistic.
		// Columns without an entry share the free width.
		std::vector<std::pair<pfc::string8, uint32_t>> widths;
		uint32_t artScale = 100;             // album art size, percent of the default
		bool multiColumns = false;           // "Multiple columns": ticking a column adds it instead of replacing the column
		// Sorting by something that isn't one of the pane's columns or statistics (overrides sortStat and sortColumn):
		pfc::string8 sortKey;                // another defined column (its column key), or
		pfc::string8 sortPattern;            // a title formatting pattern ("Sort by...")
		bool sortsByPattern() const { return !sortKey.is_empty() || !sortPattern.is_empty(); }
		void clearSortPattern() { sortKey.reset(); sortPattern.reset(); }
		// Where the pane was when the layout was saved, so the next session starts there:
		std::vector<pfc::string8> selected;  // value keys of the selected items; empty = the summary item ("All")
		pfc::string8 topKey;                 // value key of the item at the top of the view
	};
	const uint32_t kArtScaleMin = 40, kArtScaleMax = 300;

	// Toolbar items that can be hidden (BrowserConfig::toolbarItems bits).
	enum ToolbarItem : uint32_t { TB_SOURCE = 1, TB_FILTER = 2, TB_SEARCH = 4, TB_ACTION = 8, TB_HELP = 16, TB_ALL = 31 };

	struct BrowserConfig {
		std::vector<PaneConfig> panes;
		Source source = Source::Library;
		std::vector<pfc::string8> filters;   // active filter names
		bool multipleFilters = false;
		Action action = Action::SendToSelection;
		bool showToolbar = true;
		bool toolbarBottom = true;
		bool actionOnSelect = false;         // run the action whenever the selection changes (single click)
		uint32_t toolbarItems = TB_ALL;      // ToolbarItem bits of the items shown
		int32_t middleAction = -1;           // Action run by a middle click on an item; -1: none (middle-drag scrolls the list)
		pfc::string8 search;                 // search box text when the layout was saved

		static BrowserConfig makeDefault();
		static PaneConfig makePane(const char* column);

		void write(stream_writer_formatter<>& out) const;
		void read(stream_reader_formatter<>& in);
		static void writePane(stream_writer_formatter<>& out, const PaneConfig& p);
		static PaneConfig readPane(stream_reader_formatter<>& in, uint32_t version);
		static const uint32_t kVersion;
	};
}
