#pragma once
#include "config.h"
#include "globals.h"
#include "model.h"
#include "artgrid.h"
#include "brackets.h"

namespace fb {

	// List view of a pane: the SDK list control (foobar2000 colours + dark mode) with the
	// folder marker and the dimmed count of the summary item drawn on top.
	class CPaneList : public CListControlFb2kColorsUIElem<CListControlOwnerData> {
	public:
		CPaneList(ui_element_instance_callback::ptr cb, IListControlOwnerDataSource* src)
			: CListControlFb2kColorsUIElem<CListControlOwnerData>(cb, src) {}
		std::function<bool(size_t)> hasChildren;   // draw "›" on row
		std::function<bool(size_t)> isSummary;     // row is the "All (...)" item
		std::function<bool(CPoint)> isSplitterZone;   // screen point is on/next to a pane divider
		std::function<void(int, int)> columnResized;   // the user dragged or double-clicked a column divider: column, its width before
		// cell text to draw with RenderMarkup, or "" to draw normally; sets markers (dim/highlight markers and
		// colour codes in the text) and brackets (text in brackets dimmed, as in Facets)
		std::function<pfc::string8(size_t, size_t, bool& markers, bool& brackets)> markupText;
		std::function<void(bool)> focusChanged;      // got (true) or lost (false) the keyboard focus
		std::function<void(size_t, size_t)> columnDragged;   // a column title was dragged from one position to another
		std::function<bool(size_t)> middleClick;     // middle click on a row; false: not used, the list scrolls by middle-dragging
		bool IsTypeFinding() const { return m_typeFinding; }   // the selection is changing because of type-to-find
		typedef CListControlFb2kColorsUIElem<CListControlOwnerData> TBase;
		BEGIN_MSG_MAP_EX(CPaneList)
			MSG_WM_NCHITTEST(OnNcHitTest)
			MSG_WM_ERASEBKGND(OnEraseBkgnd)
			NOTIFY_CODE_HANDLER_EX(HDN_BEGINTRACKW, OnHeaderTrackStart)
			NOTIFY_CODE_HANDLER_EX(HDN_ENDTRACKW, OnHeaderResized)
			NOTIFY_CODE_HANDLER_EX(HDN_DIVIDERDBLCLICKW, OnHeaderResized)
			NOTIFY_CODE_HANDLER_EX(NM_CUSTOMDRAW, OnHeaderDraw)
			MSG_WM_SETFOCUS(OnFocusIn)
			MSG_WM_KILLFOCUS(OnFocusOut)
			MSG_WM_CHAR(OnChar)
			MSG_WM_MBUTTONDOWN(OnMButtonDown)
			MSG_WM_MBUTTONDBLCLK(OnMButtonDown)
			CHAIN_MSG_MAP(TBase)
		END_MSG_MAP()
	protected:
		void RenderSubItemText(t_size item, t_size subItem, const CRect& rc, const CRect& update, CDCHandle dc, bool allowColors) override;
		// Let the parent handle the mouse right next to a divider, so the thin line is easy to grab.
		LRESULT OnNcHitTest(CPoint pt) { if (isSplitterZone && isSplitterZone(pt)) return HTTRANSPARENT; SetMsgHandled(FALSE); return 0; }
		LRESULT OnHeaderDraw(LPNMHDR hdr);
		// libPPUI erases the whole list to the background colour before every paint, so each resize
		// step showed an empty pane for a moment (flicker). Its WM_PAINT already fills the background
		// in an off-screen buffer, so the erase is skipped.
		BOOL OnEraseBkgnd(CDCHandle) { return TRUE; }
		void OnFocusIn(CWindow) { if (focusChanged) focusChanged(true); SetMsgHandled(FALSE); }
		void OnFocusOut(CWindow) { if (focusChanged) focusChanged(false); SetMsgHandled(FALSE); }
		// A width is only saved when a drag that really started on the divider (or a double-click) ends.
		// Wine's header can end a "drag" on a plain click near a divider; the host then sees an unchanged
		// width and saves nothing, so the column keeps sharing the pane's width.
		LRESULT OnHeaderTrackStart(LPNMHDR hdr) {
			m_trackColumn = reinterpret_cast<LPNMHEADER>(hdr)->iItem;
			m_trackWidth = m_trackColumn >= 0 ? GetHeaderItemWidth(m_trackColumn) : -1;
			SetMsgHandled(FALSE);
			return 0;
		}
		LRESULT OnHeaderResized(LPNMHDR hdr) {
			const auto* nm = reinterpret_cast<LPNMHEADER>(hdr);
			int before = -1;
			if (hdr->code == HDN_DIVIDERDBLCLICKW) before = nm->iItem >= 0 ? GetHeaderItemWidth(nm->iItem) : -1;
			else if (nm->iItem == m_trackColumn) before = m_trackWidth;
			m_trackColumn = -1;
			if (columnResized && before >= 0) columnResized(nm->iItem, before);
			SetMsgHandled(FALSE);   // libPPUI still applies the change
			return 0;
		}
		int m_trackColumn = -1, m_trackWidth = -1;
		void RenderMarkup(const pfc::string8& text, size_t subItem, const CRect& rc, CDCHandle dc, bool selected, bool markers, bool brackets);
		void OnMButtonDown(UINT flags, CPoint pt);
		// Type-to-find, done here instead of by libPPUI: the summary item is skipped, and the time between
		// keys is measured from when they were pressed, so a slow update of the other panes doesn't
		// start a new word.
		void OnChar(UINT ch, UINT, UINT);
		TypeFinder m_typeFind;
		bool m_typeFinding = false;
		// The header doesn't reorder its columns itself: the pane is rebuilt with its columns in the new order.
		bool OnColumnHeaderDrag(t_size index, t_size newOrder) override {
			if (columnDragged && index < GetColumnCount() && newOrder < GetColumnCount() && index != newOrder) columnDragged(index, newOrder);
			return true;   // HDN_ENDDRAG returns TRUE: the header keeps its order
		}
	};

	// Repaints the dividers between column titles in foobar2000's dark frame colour (#646464).
	void paintHeaderDividers(HWND header, HDC dc);
	bool needsOwnDarkDrawing();                    // no dark window themes (Wine)
	LRESULT customDrawDarkHeader(LPNMCUSTOMDRAW cd);   // dark header items drawn by us, for those systems

	class CFacetBrowser :
		public CWindowImpl<CFacetBrowser>,
		public ui_element_instance,
		private IListControlOwnerDataSource,
		private library_callback_dynamic,
		private playlist_callback_single_impl_base,
		private IGlobalsListener
	{
	public:
		// libPPUI's IListControlOwnerDataSource has its own Action (since SDK 2026-12-03); here Action is ours
		using Action = fb::Action;
		DECLARE_WND_CLASS_EX(L"FacetBrowser", 0, -1);

		CFacetBrowser(ui_element_config::ptr cfg, ui_element_instance_callback::ptr callback);
		~CFacetBrowser();

		static GUID g_get_guid();
		static GUID g_get_subclass() { return ui_element_subclass_media_library_viewers; }
		static void g_get_name(pfc::string_base& out) { out = "Facet Browser"; }
		static const char* g_get_description() { return "Gives quick access to Media Library content with customizable list views."; }
		static ui_element_config::ptr g_get_default_configuration();
		static ui_element_config::ptr makeConfig(const BrowserConfig& cfg);
		static BrowserConfig parseConfig(ui_element_config::ptr cfg);

		void initialize_window(HWND parent);
		HWND get_wnd() override { return m_hWnd; }
		void set_configuration(ui_element_config::ptr cfg) override;
		ui_element_config::ptr get_configuration() override { return makeConfig(SessionConfig()); }
		void notify(const GUID& what, t_size p1, const void* p2, t_size p2size) override;
		// layout editing mode (scratchbox): the pane's options in foobar2000's layout menu
		bool edit_mode_context_menu_test(const POINT& pt, bool fromKeyboard) override;
		void edit_mode_context_menu_build(const POINT& pt, bool fromKeyboard, HMENU menu, unsigned idBase) override;
		void edit_mode_context_menu_command(const POINT& pt, bool fromKeyboard, unsigned id, unsigned idBase) override;
		bool edit_mode_context_menu_get_description(unsigned id, unsigned idBase, pfc::string_base& out) override;

		// Selects the playing track's entries pane by pane (item menu command).
		bool ShowNowPlaying();

		BEGIN_MSG_MAP_EX(CFacetBrowser)
			MSG_WM_CREATE(OnCreate)
			MSG_WM_DESTROY(OnDestroy)
			MSG_WM_SIZE(OnSize)
			MSG_WM_ERASEBKGND(OnEraseBkgnd)
			MSG_WM_PAINT(OnPaint)
			MSG_WM_TIMER(OnTimer)
			MSG_WM_CONTEXTMENU(OnContextMenu)
			MSG_WM_SETFOCUS(OnSetFocus)
			MSG_WM_LBUTTONDOWN(OnLButtonDown)
			MSG_WM_LBUTTONUP(OnLButtonUp)
			MSG_WM_MOUSEMOVE(OnMouseMove)
			MSG_WM_SETCURSOR(OnSetCursor)
			MSG_WM_CTLCOLOREDIT(OnCtlColorEdit)
			MSG_WM_CTLCOLORLISTBOX(OnCtlColorListBox)
			MESSAGE_HANDLER_EX(WM_FB_PANE_COMMAND, OnPaneCommand)
			MESSAGE_HANDLER_EX(WM_FB_COLUMN_RESIZED, OnColumnResized)
			MESSAGE_HANDLER_EX(WM_FB_COLUMN_DRAGGED, OnColumnDragged)
			MESSAGE_HANDLER_EX(WM_FB_REBUILD_NOW, OnRebuildNow)
			COMMAND_HANDLER_EX(IDC_SOURCE, BN_CLICKED, OnSourceButton)
			COMMAND_HANDLER_EX(IDC_FILTER, BN_CLICKED, OnFilterButton)
			COMMAND_HANDLER_EX(IDC_ACTION, BN_CLICKED, OnActionButton)
			COMMAND_HANDLER_EX(IDC_HELPBTN, BN_CLICKED, OnHelpButton)
			COMMAND_HANDLER_EX(IDC_SEARCH, CBN_EDITCHANGE, OnSearchChange)
			COMMAND_HANDLER_EX(IDC_SEARCH, CBN_SELENDOK, OnSearchPick)
			COMMAND_HANDLER_EX(IDC_SEARCH, CBN_DROPDOWN, OnSearchDropDown)
			NOTIFY_HANDLER_EX(IDC_ACTION, BCN_DROPDOWN, OnActionDropDown)
			NOTIFY_CODE_HANDLER_EX(NM_CUSTOMDRAW, OnButtonCustomDraw)
		ALT_MSG_MAP(3) // action button: a press on the triangle (or right of it) opens the menu
			MSG_WM_LBUTTONDOWN(OnActionLButtonDown)
			MSG_WM_LBUTTONDBLCLK(OnActionLButtonDown)
		ALT_MSG_MAP(2) // search combo: repaint its frame in the border colour
			MESSAGE_HANDLER_EX(WM_PAINT, OnSearchComboPaint)
			MESSAGE_HANDLER_EX(WM_COMMAND, OnSearchComboCommand)
		ALT_MSG_MAP(1) // search edit
			MESSAGE_HANDLER_EX(WM_PAINT, OnSearchEditPaint)
			MSG_WM_LBUTTONDOWN(OnSearchEditLButtonDown)
			MSG_WM_LBUTTONDBLCLK(OnSearchEditLButtonDown)
			MSG_WM_SETCURSOR(OnSearchEditSetCursor)
			MSG_WM_KEYDOWN(OnSearchKeyDown)
			MSG_WM_CHAR(OnSearchChar)
			MSG_WM_GETDLGCODE(OnSearchGetDlgCode)
		END_MSG_MAP()

	private:
		friend class FacetBrowserElement;
		enum { IDC_SOURCE = 1001, IDC_FILTER, IDC_SEARCH, IDC_ACTION, IDC_HELPBTN, IDC_PANE0 = 1100 };
		enum { TIMER_REBUILD = 1, TIMER_SEARCH = 2, TIMER_SELECT_ACTION = 3, TIMER_TYPED_SELECTION = 4 };
		// Pane shortcuts (Ctrl+X/C/V) run from a posted message, after the pane's own WM_KEYDOWN has returned.
		enum { WM_FB_PANE_COMMAND = WM_APP + 42 };
		// A column divider was dragged (wParam: column, lParam: the pane's list); read the width once libPPUI has applied it.
		enum { WM_FB_COLUMN_RESIZED = WM_APP + 43 };
		LRESULT OnColumnResized(UINT, WPARAM col, LPARAM list);
		// A column title was dragged to a new place (wParam: pane, lParam: MAKELPARAM(from, to)); posted, so
		// the panes are rebuilt after the header's own notification has returned.
		enum { WM_FB_COLUMN_DRAGGED = WM_APP + 44 };
		LRESULT OnColumnDragged(UINT, WPARAM pane, LPARAM fromTo);
		// The first tracks (the library at startup): rebuild as soon as the current message returns. A timer
		// would wait behind everything else foobar2000 has queued while it starts up. The panel and its panes
		// are painted first, empty, in the theme's colours: a window that hasn't painted yet shows white, and
		// a posted message comes before painting.
		enum { WM_FB_REBUILD_NOW = WM_APP + 45 };
		bool m_rebuildPosted = false;
		LRESULT OnRebuildNow(UINT, WPARAM, LPARAM) {
			if (!m_rebuildPosted) return 0;
			RedrawWindow(nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
			KillTimer(TIMER_REBUILD);
			RebuildSource();
			return 0;
		}
		static pfc::string8 WidthKey(const PaneConfig& pc, const PaneSpec& spec, size_t col);
		int SavedWidth(size_t pane, size_t col) const;   // pixels at the list's DPI, 0 = not set
		bool PaneKeyDown(size_t pane, UINT ch);
		LRESULT OnPaneCommand(UINT, WPARAM cmd, LPARAM pane);

		struct ArtAdapter : IArtGridHost {
			CFacetBrowser* owner = nullptr; size_t pane = 0;
			bool dead = false;   // set when its pane was removed; the grid may still be unwinding a message
			size_t artCount() override { return dead ? 0 : owner->RowCount(pane); }
			std::vector<pfc::string8> artLines(size_t i) override { if (dead) return {}; return owner->ArtLines(pane, i); }
			size_t artKeyLines() override { return dead || pane >= owner->m_panes.size() ? 0 : owner->m_panes[pane].spec.columns.size(); }
			metadb_handle_ptr artTrack(size_t i) override { if (dead) return nullptr; return owner->ArtTrack(pane, i); }
			bool artIsSummary(size_t i) override { return !dead && owner->IsSummaryRow(pane, i); }
			void artSelectionChanged() override { if (!dead) owner->OnPaneSelectionChanged(pane); }
			void artAction(size_t) override { if (!dead) owner->RunItemAction(pane); }
			bool artMiddleClick(size_t idx) override { return !dead && owner->OnPaneMiddleClick(pane, idx); }
			pfc::com_ptr_t<IDataObject> artDataObject() override { if (dead) return nullptr; return owner->ArtDataObject(pane); }
			void artTypedSelection() override { if (!dead) owner->OnPaneTypedSelection(pane); }
			void artContextMenu(HWND w, CPoint pt, bool onHeader) override { if (!dead) owner->ShowPaneMenu(pane, w, pt, onHeader); }
			void artHeaderClick(size_t col) override { if (!dead) owner->OnHeaderClick(pane, col); }
			void artHeaderDrag(size_t from, size_t to) override { if (!dead) owner->PostMessage(WM_FB_COLUMN_DRAGGED, (WPARAM)pane, MAKELPARAM(from, to)); }
			ui_element_instance_callback::ptr artCallback() override { return owner->m_callback; }
			bool artKeyDown(UINT ch) override { return !dead && owner->PaneKeyDown(pane, ch); }
			void artZoom(int steps, bool fine) override { if (!dead) owner->ZoomArt(pane, steps, fine); }
			void artFocusChanged(bool got) override { if (!dead) owner->OnPaneFocus(pane, got); }
		};

		struct Pane {
			std::unique_ptr<CPaneList> list;
			std::unique_ptr<ArtAdapter> art;
			std::unique_ptr<CArtGrid> grid;
			PaneSpec spec;
			std::vector<FacetItem> items;
			FacetItem total;
			std::vector<size_t> distinct;          // per key column: distinct values (only when a pane has several)
			std::vector<uint32_t> input, output;
			std::vector<pfc::string8> selected;   // value keys; empty = everything
			CRect rect;
			CWindow wnd() const { return list ? CWindow(*list) : CWindow(grid ? grid->m_hWnd : NULL); }
		};
		// Panes removed while one of their own messages (menu, click) is still on the
		// call stack. Their windows are destroyed at once, the C++ objects are freed
		// later from WM_FB_FREE_PANES once that message has returned.
		std::vector<Pane> m_graveyard;
		// ATL keeps m_hWnd set until the window's outermost message has returned, so an
		// object is only safe to delete once its m_hWnd is NULL. Checked on a timer, so a
		// modal loop (message box, menu) inside that message can't free it early.
		static constexpr UINT_PTR kFreePanesTimer = 0xFB01;
		void FreeDeadPanes();
		LRESULT OnButtonCustomDraw(LPNMHDR hdr);
		COLORREF LineColor() const;

		// window
		int OnCreate(LPCREATESTRUCT);
		void OnDestroy();
		void OnSize(UINT, CSize) {
			Layout();
			if (m_restore.active) ApplyRestore(false);   // the panes have their size now: scroll them
		}
		BOOL OnEraseBkgnd(CDCHandle dc);
		void OnPaint(CDCHandle);
		void OnTimer(UINT_PTR id);
		void OnContextMenu(CWindow wnd, CPoint pt);
		void OnSetFocus(CWindow);
		void OnLButtonDown(UINT, CPoint pt);
		void OnLButtonUp(UINT, CPoint);
		void OnMouseMove(UINT, CPoint pt);
		BOOL OnSetCursor(CWindow wnd, UINT hit, UINT msg);
		HBRUSH OnCtlColorEdit(CDCHandle dc, CEdit);
		HBRUSH OnCtlColorListBox(CDCHandle dc, CListBox);
		int SearchDropHeight(int editH);
		void OnSearchDropDown(UINT, int, CWindow);

		// toolbar
		void OnSourceButton(UINT, int, CWindow);
		void OnFilterButton(UINT, int, CWindow);
		void OnActionButton(UINT, int, CWindow) { RunToolbarAction(m_lastPane); }
		LRESULT OnActionDropDown(LPNMHDR);
		void OnHelpButton(UINT, int, CWindow);
		void OnSearchChange(UINT, int, CWindow) { SetTimer(TIMER_SEARCH, 300); }
		void OnSearchPick(UINT, int, CWindow);
		void OnSearchKeyDown(UINT ch, UINT rep, UINT flags);
		void OnSearchChar(UINT ch, UINT rep, UINT flags);
		// Claim Enter and Esc, or the host's dialog navigation swallows them before the edit sees them.
		UINT OnSearchGetDlgCode(LPMSG msg) {
			UINT code = (UINT)m_searchEdit.DefWindowProc();
			if (msg && msg->message == WM_KEYDOWN && (msg->wParam == VK_RETURN || msg->wParam == VK_ESCAPE)) code |= DLGC_WANTMESSAGE;
			return code;
		}
		void UpdateToolbarText();
		void FillSearchHistory();
		pfc::string8 SearchText() const;
		void ShowToolbarMenu(CPoint pt);
		bool ToolbarShown() const { return m_cfg.showToolbar && (m_cfg.toolbarItems & TB_ALL) != 0; }
		void ShowToolbarControls();   // shows the toolbar items that are switched on

		// building
		void CreatePanes();
		void DestroyPanes();
		void ApplyConfig();
		void ApplyFonts();
		void ApplyColors();
		void Layout();
		int SplitterAt(CPoint pt) const;
		std::vector<PaneSpec> ResolveSpecs() const;
		Source EffectiveSource() const;
		void RebuildSource();
		void ScrollSelectionToTop();
		pfc::string8 m_builtSearch;   // search text the current model was built from
		// Source = Playlist: the playlist the model was built from, and each model track's position in it
		size_t m_sourcePlaylist = pfc_infinite;
		std::vector<size_t> m_sourcePositions;
		void SyncPlaylistSelection(size_t pane);
		// "Run on single click" + "Send to selection playlist": the selection playlist follows library
		// changes, and search changes when a pane item is selected, like Facets. Before a rebuild, find
		// the pane whose tracks the playlist still holds exactly; after it, bring the playlist up to date
		// with that pane's new tracks.
		struct LiveSync { size_t pane = SIZE_MAX; size_t playlist = pfc_infinite; std::vector<char> hadSelection; };
		LiveSync FindLiveSync() const;
		void ApplyLiveSync(const LiveSync& live);
		bool m_libraryChanged = false;   // a library change is waiting for the next rebuild
		// custom statistics the model was built with / the pane settings' ids refer to
		std::vector<StatDef> m_modelCustoms;
		std::vector<pfc::string8> m_customNames;
		void TakeCustomNames();
		void RemapCustomStats(const RenameList& renames);
		void ZoomArt(size_t pane, int steps, bool fine = false);   // steps > 0: larger; 0: reset; fine: 1% steps
		void Cascade(size_t fromPane, bool regroupFirst = true);
		void RefreshPaneUI(size_t i);
		void UpdateColumns(size_t i);
		void FitKeyColumns(size_t i);
		void ReadSelectionFromUI(size_t i);
		void OnPaneSelectionChanged(size_t i);
		// foobar2000's selection (Album Art panel, Properties, ...) follows the focused pane
		void OnPaneFocus(size_t i, bool got);
		void PublishSelection(size_t i);
		ui_selection_holder::ptr m_selHolder;
		size_t m_focusPane = SIZE_MAX;
		void OnHeaderClick(size_t pane, size_t col);
		metadb_handle_list PaneTracks(size_t i) const;
		pfc::com_ptr_t<IDataObject> PaneDataObject(size_t i);   // drag & drop: the tracks of the pane's selection
		pfc::com_ptr_t<IDataObject> ArtDataObject(size_t i);
		size_t PaneIndex(const void* ctx) const;
		size_t PaneIndexFromWnd(HWND wnd) const;

		// rows: the summary item (if shown) comes first
		size_t RowCount(size_t pane) const;
		bool IsSummaryRow(size_t pane, size_t row) const;
		const FacetItem* RowItem(size_t pane, size_t row) const;
		pfc::string8 CellText(size_t pane, size_t row, size_t col) const;
		// What a list cell draws when it has markers, colours or brackets ("" = its plain text): key columns
		// whose pattern uses markers or whose text has brackets (dimmed, as in Facets), and statistics
		// with a Statistics style (Preferences).
		pfc::string8 MarkupText(size_t pane, size_t row, size_t col, bool& markers, bool& brackets);
		pfc::string8 StyledStat(size_t pane, size_t row, size_t col);
		void LoadStatStyle();
		titleformat_object::ptr m_statStyle;
		std::unordered_map<std::string, std::string> m_statStyleCache;   // statistic + value -> styled text
		pfc::string8 RowKey(size_t pane, size_t row) const;
		std::unordered_map<std::string, size_t> RowsByKey(size_t pane) const;
		pfc::string8 TopRowKey(size_t pane) const;    // key of the item at the top of the view, "" at the very top
		void ScrollToRow(size_t pane, size_t row);    // puts the row at the top of the view
		// The settings plus where the panes are now (selection, top item, search), as saved with the layout.
		BrowserConfig SessionConfig() const;
		// Last session's selections and top items, applied when the source is loaded. At startup the
		// library may still be loading: what isn't found yet is tried again on the next rebuild, until
		// everything is found or the library is ready. Any selection made meanwhile cancels it.
		struct Restore {
			bool active = false;
			std::vector<std::vector<pfc::string8>> selected;
			std::vector<pfc::string8> top;
		} m_restore;
		bool SourceReady() const;
		void ApplyRestore(bool sourceReady);
		pfc::string8 SummaryLabel(size_t pane, size_t col) const;
		void CountDistinct(size_t pane);
		std::vector<pfc::string8> ArtLines(size_t pane, size_t row);
		metadb_handle_ptr ArtTrack(size_t pane, size_t row);

		// menus
		void ShowPaneMenu(size_t pane, CWindow wnd, CPoint pt, bool onHeader);
		void BuildHeaderMenu(size_t pane, CMenu& menu, CMenuDescriptionHybrid& desc);
		bool RunHeaderCommand(size_t pane, int cmd);
		void BuildPaneOptions(size_t pane, CMenu& menu, CMenuDescriptionHybrid& desc);
		void RunPaneCommand(size_t pane, int cmd);
		size_t PaneAtScreenPoint(const POINT& pt, bool fromKeyboard) const;

		// panes
		void InsertPane(size_t at, const PaneConfig& p);
		void RemovePane(size_t i);
		void CopyPane(size_t i);
		bool PastePane(size_t at);

		// actions
		void RunToolbarAction(size_t pane);
		void RunItemAction(size_t pane);   // double-click / Enter on an item
		bool OnPaneMiddleClick(size_t pane, size_t row);   // runs the middle-click action; false when there is none
		// Type-to-find selections update the other panes once typing pauses, not on every key.
		void OnPaneTypedSelection(size_t i);
		size_t m_typedPane = SIZE_MAX;     // pane whose typed selection hasn't been applied yet
		void FlushTypedSelection();
		void PlayFrom(size_t playlist, size_t item);
		void PlayInPlace(metadb_handle_list_cref tracks);
		bool m_selectActionPending = false;
		void RunAction(Action a, metadb_handle_list tracks, size_t pane);
		void SortTracks(metadb_handle_list& tracks);
		pfc::string8 SelectionLabel(size_t pane) const;
		pfc::string8 SelectionQuery(size_t upToPane) const;

		// IListControlOwnerDataSource
		size_t listGetItemCount(ctx_t) override;
		pfc::string8 listGetSubItemText(ctx_t, size_t item, size_t sub) override;
		void listSelChanged(ctx_t) override;
		void listItemAction(ctx_t, size_t item) override;
		void listColumnHeaderClick(ctx_t, size_t sub) override;
		bool listAllowTypeFindHere(ctx_t, size_t, size_t sub) override { return sub == 0; }
		uint32_t listQueryDragDropTypes(ctx_t) const override { return 2; /* dragDrop_external */ }
		pfc::com_ptr_t<IDataObject> listMakeDataObject(ctx_t ctx) override;
		DWORD listDragDropSourceEffects(ctx_t) override { return DROPEFFECT_COPY; }
		bool listKeyDown(ctx_t ctx, UINT ch, UINT, UINT) override { return PaneKeyDown(PaneIndex(ctx), ch); }

		// notifications
		void on_items_added(metadb_handle_list_cref) override { LibraryChanged(); }
		void on_items_removed(metadb_handle_list_cref) override { LibraryChanged(); }
		void on_items_modified(metadb_handle_list_cref) override { LibraryChanged(); }
		void LibraryChanged() { if (EffectiveSource() == Source::Library) { m_libraryChanged = true; ScheduleRebuild(); } }
		void on_items_added(t_size, metadb_handle_list_cref, const bit_array&) override { PlaylistChanged(); }
		void on_items_removed(const bit_array&, t_size, t_size) override { PlaylistChanged(); }
		void on_items_modified(const bit_array&) override { PlaylistChanged(); }
		void on_items_replaced(const bit_array&, const pfc::list_base_const_t<playlist_callback::t_on_items_replaced_entry>&) override { PlaylistChanged(); }
		void on_playlist_switch() override { if (m_cfg.source != Source::Library && !m_sending) ScheduleRebuild(kPlaylistRebuildDelay); }
		void PlaylistChanged() { if (EffectiveSource() == Source::Playlist && !m_sending) ScheduleRebuild(kPlaylistRebuildDelay); }
		// Library changes come in bursts (tag edits, scans), so a rebuild waits for them to settle. Playlist
		// changes are mostly one edit made of a few calls (another panel replacing a playlist: clear, then
		// add), so they only wait long enough to come together and the panes follow at once. Nothing waits
		// while the panes are still empty: at startup the library arrives after the panel is created, and
		// showing it at once matters more than saving a second rebuild.
		static constexpr UINT kLibraryRebuildDelay = 400, kPlaylistRebuildDelay = 30;
		void ScheduleRebuild(UINT delay = kLibraryRebuildDelay) {
			if (!m_hWnd) return;
			if (m_model.trackCount() > 0) SetTimer(TIMER_REBUILD, delay);
			else if (!m_rebuildPosted) m_rebuildPosted = PostMessage(WM_FB_REBUILD_NOW) != FALSE;
		}
		static pfc::string8 SortPatternOf(const PaneConfig& pc);
		// Filters and search of the current source, kept alive so time-dependent queries (DURING LAST ...)
		// can tell us when their result changes; m_alive lets their callback ignore a closed panel.
		std::vector<search_filter::ptr> m_liveFilters;
		std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);
		void globalsChanged(const GlobalsChange& change) override;
		void CreatePanesKeepSelection();
		bool m_modelHasCreated = false;   // the model was built with file creation times
		size_t m_selectActionPane = 0;

		ui_element_instance_callback::ptr m_callback;
		BrowserConfig m_cfg;
		FacetModel m_model;
		std::vector<Pane> m_panes;
		CButton m_btnSource, m_btnFilter, m_btnAction, m_btnHelp;
		CComboBox m_search;
		CContainedWindowT<CEdit> m_searchEdit;
		CContainedWindow m_searchCombo;
		CContainedWindow m_actionSub;
		void OnActionLButtonDown(UINT flags, CPoint pt);
		LRESULT OnSearchComboPaint(UINT msg, WPARAM wp, LPARAM lp);
		// The x at the right end of the search box, shown while it has text: clears it, like Esc.
		CRect SearchClearRect() const;
		bool SearchClearShown() const { return m_searchEdit.m_hWnd && m_searchEdit.GetWindowTextLength() > 0; }
		void SetSearchMargin();
		void ClearSearch();
		LRESULT OnSearchComboCommand(UINT msg, WPARAM wp, LPARAM lp);
		LRESULT OnSearchEditPaint(UINT msg, WPARAM wp, LPARAM lp);
		void OnSearchEditLButtonDown(UINT flags, CPoint pt);
		BOOL OnSearchEditSetCursor(CWindow wnd, UINT hit, UINT msg);
		bool InSplitterZone(CPoint screenPt) const;
		int m_grab = 3;
		fb2k::CDarkModeHooks m_dark;
		CBrush m_editBrush;
		pfc::string8 m_error;
		size_t m_lastPane = 0;
		size_t m_editPane = 0;                               // pane of the open layout-editing menu
		std::unique_ptr<CMenuDescriptionHybrid> m_editDesc;  // its status bar descriptions
		bool m_updating = false;
		bool m_sending = false;
		int m_drag = -1;
		CPoint m_dragStart;
		std::vector<uint32_t> m_dragWeights;
		int m_toolbarH = 0, m_gap = 4, m_border = 1;
		CRect m_frameRect;
		CRect m_toolbarRect;
	};
}
