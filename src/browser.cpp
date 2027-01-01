#include "stdafx.h"
#include "browser.h"
#include "resource.h"
#include <random>

namespace fb {


	// {F3AE6A91-882B-4737-B944-2D787217AF90}
	static const GUID guid_element = { 0xf3ae6a91, 0x882b, 0x4737, { 0xb9, 0x44, 0x2d, 0x78, 0x72, 0x17, 0xaf, 0x90 } };
	static const wchar_t* const kHelpUrl = L"https://wiki.hydrogenaud.io/index.php?title=Foobar2000:Query_syntax";

	// ================================================================ pane list

	void paintHeaderDividers(HWND header, HDC dc) {
		CHeaderCtrl hdr(header);
		CRect client; hdr.GetClientRect(client);
		const int n = hdr.GetItemCount();
		CDCHandle d(dc);
		const COLORREF line = ::GetSysColor(COLOR_WINDOWFRAME);
		for (int i = 0; i < n; ++i) {
			CRect r; if (!hdr.GetItemRect(i, r)) continue;
			d.FillSolidRect(CRect(r.right - 1, client.top, r.right, client.bottom), line);
		}
	}

	// libPPUI's dark window themes need Windows 10 1809 or newer and are off under Wine; there a header
	// (and the search box's drop-down button) would keep its light classic look in dark mode.
	bool needsOwnDarkDrawing() {
#ifdef FB_TEST_NO_DARK_THEMES
		return true;   // test build: draw as under Wine
#else
		return !DarkMode::IsSupportedSystem();
#endif
	}

	// Header items drawn completely, in the colours of foobar2000's dark headers, for systems without
	// dark themes (needsOwnDarkDrawing). Returns the custom draw result.
	LRESULT customDrawDarkHeader(LPNMCUSTOMDRAW cd) {
		CHeaderCtrl hdr(cd->hdr.hwndFrom);
		CDCHandle dc(cd->hdc);
		const COLORREF bk = RGB(0x19, 0x19, 0x19), hot = RGB(0x2B, 0x2B, 0x2B), pressed = RGB(0x36, 0x36, 0x36);
		const COLORREF text = RGB(0xDE, 0xDE, 0xDE), arrow = RGB(0x9A, 0x9A, 0x9A);
		switch (cd->dwDrawStage) {
		case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
		case CDDS_ITEMPREPAINT: {
			const CRect rc = cd->rc;
			dc.FillSolidRect(rc, (cd->uItemState & CDIS_SELECTED) ? pressed : (cd->uItemState & CDIS_HOT) ? hot : bk);
			wchar_t buf[512] = {};
			HDITEM it = {}; it.mask = HDI_TEXT | HDI_FORMAT; it.pszText = buf; it.cchTextMax = _countof(buf) - 1;
			hdr.GetItem((int)cd->dwItemSpec, &it);
			const int dpi = QueryScreenDPI(hdr);
			const int pad = MulDiv(6, dpi, 96);
			CRect tr(rc.left + pad, rc.top, rc.right - pad, rc.bottom);
			HFONT old = dc.SelectFont(hdr.GetFont());
			dc.SetBkMode(TRANSPARENT);
			dc.SetTextColor(text);
			const int just = it.fmt & HDF_JUSTIFYMASK;
			dc.DrawText(buf, -1, tr, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX | (just == HDF_RIGHT ? DT_RIGHT : just == HDF_CENTER ? DT_CENTER : DT_LEFT));
			dc.SelectFont(old);
			if (it.fmt & (HDF_SORTUP | HDF_SORTDOWN)) {
				// a small chevron at the top centre, as Windows 10/11 headers show it
				const int w = std::max(2, MulDiv(4, dpi, 96)), cx = (rc.left + rc.right) / 2, top = rc.top + 1;
				const bool up = (it.fmt & HDF_SORTUP) != 0;
				POINT pts[3] = { { cx - w, up ? top + w : top }, { cx, up ? top : top + w }, { cx + w + 1, up ? top + w + 1 : top - 1 } };
				CPen pen; pen.CreatePen(PS_SOLID, 1, arrow);
				HPEN op = dc.SelectPen(pen);
				dc.Polyline(pts, 3);
				dc.SelectPen(op);
			}
			return CDRF_SKIPDEFAULT;
		}
		case CDDS_POSTPAINT: {
			// the empty part right of the last column
			CRect client; hdr.GetClientRect(client);
			int right = client.left;
			for (int i = 0; i < hdr.GetItemCount(); ++i) { CRect r; if (hdr.GetItemRect(i, r)) right = std::max(right, (int)r.right); }
			if (right < client.right) dc.FillSolidRect(CRect(right, client.top, client.right, client.bottom), bk);
			paintHeaderDividers(hdr, dc);
			return CDRF_DODEFAULT;
		}
		default: return CDRF_DODEFAULT;
		}
	}

	LRESULT CPaneList::OnHeaderDraw(LPNMHDR hdr) {
		if (hdr->hwndFrom != GetHeaderCtrl().m_hWnd || !GetDarkMode()) { SetMsgHandled(FALSE); return 0; }
		auto cd = reinterpret_cast<LPNMCUSTOMDRAW>(hdr);
		if (needsOwnDarkDrawing()) return customDrawDarkHeader(cd);
		switch (cd->dwDrawStage) {
		case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
		case CDDS_ITEMPREPAINT: return DarkMode::CustomDrawHeader(hdr, GetDarkModeParam());   // light label text, as libPPUI does
		case CDDS_POSTPAINT: paintHeaderDividers(hdr->hwndFrom, cd->hdc); return CDRF_DODEFAULT;
		default: return CDRF_DODEFAULT;
		}
	}

	void CPaneList::RenderSubItemText(t_size item, t_size subItem, const CRect& rc, const CRect& update, CDCHandle dc, bool allowColors) {
		const bool arrow = subItem == 0 && hasChildren && hasChildren(item);
		CRect textRc = rc;
		if (arrow) textRc.right = std::max(textRc.left, textRc.right - MulDiv(14, GetDPI().cx, 96));
		bool markers = false, brackets = false;
		const pfc::string8 markup = markupText ? markupText(item, subItem, markers, brackets) : pfc::string8();
		if (!markup.is_empty()) RenderMarkup(markup, subItem, GetItemTextRectHook(item, subItem, textRc), dc, IsItemSelected(item), markers, brackets);
		else __super::RenderSubItemText(item, subItem, textRc, update, dc, allowColors);
		if (arrow) {
			CRect a(textRc.right, rc.top, rc.right, rc.bottom);
			dc.SetBkMode(TRANSPARENT);
			dc.DrawText(L"›", 1, a, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		}
	}

	// Text with Default UI style markers, as in the playlist view: <dim> and >highlight<,
	// stacked up to three levels (<<<very dim>>>).
	void CPaneList::OnMButtonDown(UINT, CPoint pt) {
		size_t item;
		if (middleClick && ItemFromPoint(pt, item) && item < GetItemCount()) {
			SetFocus();
			if (middleClick(item)) return;
		}
		SetMsgHandled(FALSE);   // no middle-click action: libPPUI's middle-drag scrolling
	}

	void CPaneList::OnChar(UINT ch, UINT, UINT) {
		size_t row = SIZE_MAX;
		const auto r = m_typeFind.OnChar(ch, GetItemCount(), GetFocusItem(),
			[this](size_t i) { return isSummary && isSummary(i); },
			[this](size_t i, pfc::string8& out) { GetSubItemText(i, 0, out); }, row);
		if (r == TypeFinder::Ignored) { SetMsgHandled(FALSE); return; }
		if (r == TypeFinder::NotFound) { MessageBeep(0); return; }
		if (r != TypeFinder::Found) return;
		m_typeFinding = true;
		SetFocusItem(row);
		SetSelection(pfc::bit_array_true(), pfc::bit_array_one(row));
		m_typeFinding = false;
	}

	// foobar2000 colour code text ("BBGGRR"), or CLR_INVALID
	static COLORREF parseColourCode(const char* s, size_t len) {
		if (len < 6) return CLR_INVALID;
		unsigned v = 0;
		for (size_t k = 0; k < 6; ++k) {
			const char ch = s[k];
			const int d = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1;
			if (d < 0) return CLR_INVALID;
			v = v * 16 + (unsigned)d;
		}
		return RGB(v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF);
	}

	// markers: the text has dim/highlight markers and colour codes; brackets: text in brackets is dimmed (Facets).
	void CPaneList::RenderMarkup(const pfc::string8& text, size_t subItem, const CRect& rc, CDCHandle dc, bool selected, bool markers, bool brackets) {
		struct Seg { std::wstring s; int level; COLORREF colour; bool bracket; int width; };
		std::vector<Seg> segs;
		int level = 0;
		int depth = 0;   // brackets open
		COLORREF colour = CLR_INVALID;   // from $rgb() and the like; CLR_INVALID: the normal text colour
		std::string cur;
		auto flush = [&] {
			if (cur.empty()) return;
			segs.push_back({ std::wstring(pfc::stringcvt::string_wide_from_utf8(cur.c_str()).get_ptr()), level, colour, depth > 0, 0 });
			cur.clear();
		};
		for (const char* c = text.c_str(); *c; ++c) {
			if (brackets && (*c == '(' || *c == '[' || *c == '{')) {
				if (depth == 0) flush();
				++depth;
				cur.push_back(*c);
			}
			else if (brackets && depth > 0 && (*c == ')' || *c == ']' || *c == '}')) {
				cur.push_back(*c);
				if (depth == 1) flush();
				--depth;
			}
			else if (!markers) cur.push_back(*c);
			else if (*c == '\x03') {
				// \x03BBGGRR\x03, \x03BBGGRR|BBGGRR\x03 (the second for selected rows), \x03\x03 = normal again
				flush();
				const char* e = strchr(c + 1, '\x03');
				if (!e) break;
				const char* code = c + 1;
				const size_t len = (size_t)(e - code);
				const char* bar = (const char*)memchr(code, '|', len);
				if (len == 0) colour = CLR_INVALID;
				else if (selected && bar) colour = parseColourCode(bar + 1, (size_t)(e - bar - 1));
				else colour = parseColourCode(code, bar ? (size_t)(bar - code) : len);
				c = e;
			}
			else if (*c == '<') { flush(); level--; }
			else if (*c == '>') { flush(); level++; }
			else cur.push_back(*c);
		}
		flush();
		const COLORREF tx = dc.GetTextColor(), bk = dc.GetBkColor(), hl = GetSysColorHook(colorHighlight);
		auto blend = [](COLORREF a, COLORREF b, int pct) {
			return RGB((GetRValue(a) * (100 - pct) + GetRValue(b) * pct) / 100, (GetGValue(a) * (100 - pct) + GetGValue(b) * pct) / 100, (GetBValue(a) * (100 - pct) + GetBValue(b) * pct) / 100);
		};
		static const int dimPct[] = { 0, 30, 50, 65 }, hlPct[] = { 0, 45, 70, 100 };
		auto colorFor = [&](const Seg& sg) {
			const COLORREF base = sg.colour != CLR_INVALID ? sg.colour : tx;
			const int l = sg.level;
			if (sg.bracket) return blend(base, bk, std::max(kBracketDimPct, l < 0 ? dimPct[std::min(3, -l)] : 0));
			return l < 0 ? blend(base, bk, dimPct[std::min(3, -l)]) : l > 0 ? blend(base, hl, hlPct[std::min(3, l)]) : base;
		};
		int total = 0;
		for (auto& sg : segs) { CSize sz; dc.GetTextExtent(sg.s.c_str(), (int)sg.s.size(), &sz); sg.width = sz.cx; total += sz.cx; }
		int x = rc.left;
		if ((GetColumnFormat(subItem) & HDF_JUSTIFYMASK) == HDF_RIGHT && total < rc.Width()) x = rc.right - total;
		dc.SetBkMode(TRANSPARENT);
		for (auto& sg : segs) {
			if (x >= rc.right) break;
			dc.SetTextColor(colorFor(sg));
			CRect r(x, rc.top, rc.right, rc.bottom);
			dc.DrawText(sg.s.c_str(), (int)sg.s.size(), r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
			x += sg.width;
		}
		dc.SetTextColor(tx);
	}

	// ================================================================ element glue

	GUID CFacetBrowser::g_get_guid() { return guid_element; }

	ui_element_config::ptr CFacetBrowser::makeConfig(const BrowserConfig& cfg) {
		ui_element_config_builder out;
		cfg.write(out);
		return out.finish(guid_element);
	}

	BrowserConfig CFacetBrowser::parseConfig(ui_element_config::ptr cfg) {
		BrowserConfig c = BrowserConfig::makeDefault();
		try {
			ui_element_config_parser in(cfg);
			if (in.get_remaining() > 0) c.read(in);
		} catch (...) {
			c = BrowserConfig::makeDefault();
		}
		return c;
	}

	ui_element_config::ptr CFacetBrowser::g_get_default_configuration() { return makeConfig(BrowserConfig::makeDefault()); }

	CFacetBrowser::CFacetBrowser(ui_element_config::ptr cfg, ui_element_instance_callback::ptr callback)
		: playlist_callback_single_impl_base(flag_on_items_added | flag_on_items_removed | flag_on_items_modified | flag_on_items_replaced | flag_on_playlist_switch),
		m_callback(callback), m_cfg(parseConfig(cfg)), m_searchEdit(this, 1), m_searchCombo(this, 2), m_actionSub(this, 3) { TakeCustomNames(); }

	CFacetBrowser::~CFacetBrowser() {}

	void CFacetBrowser::initialize_window(HWND parent) {
		WIN32_OP(Create(parent, nullptr, nullptr, WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0) != NULL);
	}

	void CFacetBrowser::set_configuration(ui_element_config::ptr cfg) {
		m_cfg = parseConfig(cfg);
		TakeCustomNames();
		if (m_hWnd) ApplyConfig();
	}

	void CFacetBrowser::notify(const GUID& what, t_size, const void*, t_size) {
		if (!m_hWnd) return;
		if (what == ui_element_notify_colors_changed) ApplyColors();
		else if (what == ui_element_notify_font_changed) { ApplyFonts(); Layout(); }
	}

	// ================================================================ window

	int CFacetBrowser::OnCreate(LPCREATESTRUCT) {
		CRect rc(0, 0, 10, 10), rcCombo(0, 0, 10, 300);
		m_btnSource.Create(*this, rc, L"Library", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_SOURCE);
		m_btnFilter.Create(*this, rc, L"Filter", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_FILTER);
		m_search.Create(*this, rcCombo, nullptr, WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, 0, IDC_SEARCH);
		m_btnAction.Create(*this, rc, L"", WS_CHILD | WS_TABSTOP | BS_SPLITBUTTON, 0, IDC_ACTION);
		m_btnHelp.Create(*this, rc, L"?", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_HELPBTN);
		COMBOBOXINFO info = { sizeof(info) };
		if (m_search.GetComboBoxInfo(&info) && info.hwndItem) {
			m_searchEdit.SubclassWindow(info.hwndItem);
		m_searchCombo.SubclassWindow(m_search);
		m_actionSub.SubclassWindow(m_btnAction);
			CEdit(info.hwndItem).SetCueBannerText(L"Search", TRUE);
		}
		// toolbar buttons are drawn by OnButtonCustomDraw (the themed ones have a white edge in dark mode)
		m_dark.AddComboBox(m_search);
		library_manager_v3::get()->register_callback(this);
		registerListener(this);
		LoadStatStyle();
		FillSearchHistory();
		ApplyConfig();
		return 0;
	}

	void CFacetBrowser::OnDestroy() {
		m_alive.reset();
		m_liveFilters.clear();
		m_selHolder.release();
		m_focusPane = SIZE_MAX;
		unregisterListener(this);
		library_manager_v3::get()->unregister_callback(this);
		DestroyPanes();
	}

	void CFacetBrowser::DestroyPanes() {
		for (auto& p : m_panes) {
			if (p.art) p.art->dead = true;
			if (p.list && p.list->m_hWnd) p.list->DestroyWindow();
			if (p.grid && p.grid->m_hWnd) p.grid->DestroyWindow();
			m_graveyard.push_back(std::move(p));
		}
		m_panes.clear();
		if (m_hWnd && !m_graveyard.empty()) SetTimer(kFreePanesTimer, 50);
	}

	void CFacetBrowser::ApplyConfig() {
		DestroyPanes();
		CreatePanes();
		// start where the last session left off
		m_restore.active = false;
		m_restore.selected.clear(); m_restore.top.clear();
		for (auto& pc : m_cfg.panes) {
			m_restore.selected.push_back(pc.selected);
			m_restore.top.push_back(pc.topKey);
			m_restore.active |= !pc.selected.empty() || !pc.topKey.is_empty();
		}
		if (m_search.m_hWnd && SearchText() != m_cfg.search) {
			m_search.SetWindowText(pfc::stringcvt::string_wide_from_utf8(m_cfg.search));
			KillTimer(TIMER_SEARCH);
		}
		ShowToolbarControls();
		UpdateToolbarText();
		ApplyFonts();
		ApplyColors();
		Layout();   // the panes get their size before the last session's scroll positions are applied
		RebuildSource();
		Layout();
	}

	void CFacetBrowser::TakeCustomNames() {
		m_customNames.clear();
		for (auto& d : getCustomStats()) m_customNames.push_back(d.name);
	}

	// The custom statistics list changed on the Preferences page: point the panes' statistic ids
	// at the same statistics again (by name, following renames); drop the ones that were removed.
	void CFacetBrowser::RemapCustomStats(const RenameList& renames) {
		const auto defs = getCustomStats();
		auto remap = [&](uint32_t id, uint32_t& out) -> bool {
			const size_t k = id - kCustomStatBase;
			if (k >= m_customNames.size()) return false;
			const pfc::string8 name = applyRenames(renames, m_customNames[k]);
			for (size_t j = 0; j < defs.size(); ++j) if (defs[j].name == name) { out = kCustomStatBase + (uint32_t)j; return true; }
			return false;
		};
		for (auto& pc : m_cfg.panes) {
			const int keys = (int)pc.columns.size();
			for (size_t s = 0; s < pc.stats.size();) {
				uint32_t id = pc.stats[s];
				if (!isCustomStat(id)) { ++s; continue; }
				const pfc::string8 oldKey = PFC_string_formatter() << "cstat:" << (id - kCustomStatBase < m_customNames.size() ? m_customNames[id - kCustomStatBase].c_str() : "");
				if (remap(id, id)) {
					pc.stats[s] = id;
					for (auto& w : pc.widths) if (w.first == oldKey) w.first = PFC_string_formatter() << "cstat:" << defs[id - kCustomStatBase].name;
					++s;
				} else {
					const int removed = keys + (int)s;
					pc.stats.erase(pc.stats.begin() + s);
					if (pc.sortStat < 0 && pc.sortColumn == removed) pc.sortColumn = 0;
					else if (pc.sortStat < 0 && pc.sortColumn > removed) pc.sortColumn--;
				}
			}
			if (pc.sortStat >= 0 && isCustomStat((uint32_t)pc.sortStat)) {
				uint32_t id;
				pc.sortStat = remap((uint32_t)pc.sortStat, id) ? (int32_t)id : -1;
			}
		}
		TakeCustomNames();
	}

	static bool sameCustoms(const std::vector<StatDef>& a, const std::vector<StatDef>& b) {
		if (a.size() != b.size()) return false;
		for (size_t i = 0; i < a.size(); ++i) if (a[i].pattern != b[i].pattern || a[i].combine != b[i].combine) return false;
		return true;
	}

	void CFacetBrowser::globalsChanged(const GlobalsChange& change) {
		LoadStatStyle();
		// follow columns, filters and statistics renamed on the Preferences page
		for (auto& pc : m_cfg.panes) {
			for (auto& c : pc.columns) c = applyRenames(change.columns, c);
			if (!pc.sortKey.is_empty()) {
				ColumnDef def;
				pc.sortKey = applyRenames(change.columns, pc.sortKey);
				if (!findColumn(pc.sortKey, def)) { pc.sortKey.reset(); pc.sortColumn = 0; }
			}
			// saved widths are keyed by column key too (statistics have their own "stat:" keys)
			for (auto& w : pc.widths) if (strncmp(w.first, "stat:", 5) && strncmp(w.first, "cstat:", 6)) w.first = applyRenames(change.columns, w.first);
			// Forget columns removed in Preferences (one is kept, so the pane still has a column). Left in,
			// they would still count as columns: "Multiple columns" would stay ticked and the sort
			// column, which counts key columns, would point one place off.
			ColumnDef unused;
			for (size_t c = 0; c < pc.columns.size() && pc.columns.size() > 1;) {
				if (pc.columns[c] == kFolderColumn || findColumn(pc.columns[c], unused)) { ++c; continue; }
				pc.columns.erase(pc.columns.begin() + c);
				if (pc.sortStat < 0) {
					if (pc.sortColumn > (int32_t)c) pc.sortColumn--;
					else if (pc.sortColumn == (int32_t)c) pc.sortColumn = 0;
				}
			}
			pc.widths.erase(std::remove_if(pc.widths.begin(), pc.widths.end(), [](const std::pair<pfc::string8, uint32_t>& w) { return w.first.find_first('\t') != pfc_infinite && columnKeyName(w.first).is_empty(); }), pc.widths.end());
		}
		for (auto& f : m_cfg.filters) f = applyRenames(change.filters, f);
		RemapCustomStats(change.stats);
		if (!m_hWnd) return;
		UpdateToolbarText();
		CreatePanesKeepSelection();
	}

	static bool paneUsesStat(const PaneConfig& pc, Stat s);

	static bool sameSpecs(const std::vector<PaneSpec>& a, const std::vector<PaneSpec>& b) {
		if (a.size() != b.size()) return false;
		for (size_t i = 0; i < a.size(); ++i) {
			if (a[i].columns.size() != b[i].columns.size()) return false;
			for (size_t c = 0; c < a[i].columns.size(); ++c) {
				const auto& x = a[i].columns[c], & y = b[i].columns[c];
				if (x.folder != y.folder || x.depth != y.depth || x.pattern != y.pattern || x.markers != y.markers) return false;
			}
		}
		return true;
	}

	// A row's identity that survives rebuilding the panes: its value key, or a marker for the summary item.
	pfc::string8 CFacetBrowser::RowKey(size_t pane, size_t row) const {
		if (IsSummaryRow(pane, row)) return "\x01summary";
		const FacetItem* it = RowItem(pane, row);
		return it ? m_model.valueKey(pane, it->valueId) : pfc::string8();
	}

	std::unordered_map<std::string, size_t> CFacetBrowser::RowsByKey(size_t pane) const {
		std::unordered_map<std::string, size_t> rows;
		const size_t n = RowCount(pane);
		rows.reserve(n);
		for (size_t r = 0; r < n; ++r) { const pfc::string8 k = RowKey(pane, r); rows.emplace(std::string(k.c_str(), k.length()), r); }
		return rows;
	}

	pfc::string8 CFacetBrowser::TopRowKey(size_t i) const {
		if (i >= m_panes.size()) return "";
		const auto& p = m_panes[i];
		if (p.list && p.list->m_hWnd) {
			const size_t n = std::min(RowCount(i), p.list->GetItemCount());
			const int ih = n > 0 ? p.list->GetItemRectAbs(0).Height() : 0;   // rows are all the same height
			const int y = p.list->GetViewOrigin().y - (n > 0 ? p.list->GetItemRectAbs(0).top : 0);
			// the top row that is at least half in view: restoring a row barely in view would scroll up by a row
			if (ih > 0 && y > 0) { const size_t r = (size_t)((y + ih / 2) / ih); if (r > 0) return RowKey(i, std::min(n - 1, r)); }
		}
		if (p.grid && p.grid->m_hWnd) {
			const int first = p.grid->TopItem();
			if (first > 0) return RowKey(i, (size_t)first);
		}
		return "";
	}

	void CFacetBrowser::ScrollToRow(size_t i, size_t r) {
		if (i >= m_panes.size()) return;
		auto& p = m_panes[i];
		if (p.grid) p.grid->ScrollToItem(r);
		else if (p.list && r < p.list->GetItemCount()) p.list->MoveViewOrigin(CPoint(p.list->GetViewOrigin().x, p.list->GetItemRectAbs(r).top));
	}

	BrowserConfig CFacetBrowser::SessionConfig() const {
		BrowserConfig c = m_cfg;
		if (!m_hWnd || m_panes.size() != c.panes.size()) return c;
		c.search = SearchText();
		for (size_t i = 0; i < m_panes.size(); ++i) {
			auto& pc = c.panes[i];
			if (m_restore.active && i < m_restore.selected.size()) {
				// still waiting for the library: keep what was saved
				pc.selected = m_restore.selected[i];
				pc.topKey = m_restore.top[i];
			} else {
				pc.selected = m_panes[i].selected;
				pc.topKey = TopRowKey(i);
			}
		}
		return c;
	}

	bool CFacetBrowser::SourceReady() const {
		if (EffectiveSource() == Source::Playlist) return true;
		auto lm = library_manager::get();
		if (!lm->is_library_enabled()) return true;
		library_manager_v4::ptr v4;
		if (!lm->service_query_t(v4)) return true;
		return v4->is_initialized();
	}

	// Called around Cascade(0) of a rebuild while a restore is pending: before it with the saved
	// selections in place (Cascade drops keys it doesn't find), after it to scroll and to decide whether
	// the restore is done.
	void CFacetBrowser::ApplyRestore(bool sourceReady) {
		// Scrolling needs the panes' real size; at startup the panel can still be empty. OnSize tries again.
		CRect rc;
		if (!m_hWnd || !GetClientRect(rc) || rc.Height() < 80 || m_panes.empty()) return;
		bool complete = true;
		for (size_t i = 0; i < m_panes.size() && i < m_restore.selected.size(); ++i) {
			if (m_panes[i].selected.size() != m_restore.selected[i].size()) complete = false;
			const auto& top = m_restore.top[i];
			if (!top.is_empty()) {
				const auto rows = RowsByKey(i);
				auto it = rows.find(std::string(top.c_str(), top.length()));
				if (it == rows.end()) complete = false;
				else ScrollToRow(i, it->second);
			}
			// the top item comes back whole, which can leave the selection half out of view
			auto& p = m_panes[i];
			if (p.selected.empty()) continue;
			if (p.list) {
				const size_t f = p.list->GetFocusItem();
				if (f < p.list->GetItemCount()) p.list->EnsureItemVisible(f);
			} else if (p.grid) {
				const auto sel = p.grid->GetSelection();
				if (!sel.empty()) p.grid->EnsureVisible(sel.front());
			}
		}
		if (complete || sourceReady) m_restore.active = false;
	}

	void CFacetBrowser::CreatePanesKeepSelection() {
		FlushTypedSelection();
		std::vector<std::vector<pfc::string8>> sel;
		std::vector<PaneSpec> oldSpecs;
		for (auto& p : m_panes) { sel.push_back(p.selected); oldSpecs.push_back(p.spec); }
		// The panes are created again below. Keep what each one showed: the item at its top and, for album
		// art, the covers already loaded, so unchanged panes don't jump to the top or load every cover again.
		struct Kept { pfc::string8 top; CArtGrid::Covers covers; std::vector<pfc::string8> coverKeys; };
		std::vector<Kept> kept(m_panes.size());
		for (size_t i = 0; i < m_panes.size(); ++i) {
			auto& p = m_panes[i];
			kept[i].top = TopRowKey(i);
			if (p.grid && p.grid->m_hWnd) {
				kept[i].covers = p.grid->DetachCovers();
				for (auto& c : kept[i].covers.items) kept[i].coverKeys.push_back(c.first < RowCount(i) ? RowKey(i, c.first) : pfc::string8());
			}
		}
		DestroyPanes();
		CreatePanes();
		for (size_t i = 0; i < m_panes.size() && i < sel.size(); ++i) m_panes[i].selected = sel[i];
		ApplyFonts();
		ApplyColors();
		// Sorting, statistics and display changes keep the same values: regroup from the
		// formatted model instead of reading the whole library again.
		std::vector<PaneSpec> specs;
		for (auto& p : m_panes) specs.push_back(p.spec);
		bool wantCreated = false;
		for (auto& pc : m_cfg.panes) wantCreated |= paneUsesStat(pc, Stat::FileCreated);
		const bool reusable = m_error.is_empty() && m_model.paneCount() == m_panes.size() && oldSpecs.size() == specs.size()
			&& (!wantCreated || m_modelHasCreated) && sameCustoms(m_modelCustoms, getCustomStats());
		if (reusable && sameSpecs(oldSpecs, specs)) Cascade(0);
		else if (reusable) {
			// New columns in some panes (e.g. Date -> Genre): read just those columns again and keep
			// everything else, instead of reading the whole library (slow on very large libraries).
			std::vector<char> changed(specs.size(), 0);
			for (size_t i = 0; i < specs.size(); ++i) changed[i] = sameSpecs({ oldSpecs[i] }, { specs[i] }) ? 0 : 1;
			if (m_model.rebuildPanes(specs, changed, m_error)) Cascade(0);
			else if (!m_error.is_empty()) {
				for (size_t i = 0; i < m_panes.size(); ++i) { m_panes[i].items.clear(); m_panes[i].input.clear(); m_panes[i].output.clear(); RefreshPaneUI(i); }
				Invalidate();
			} else RebuildSource();
		}
		else RebuildSource();
		Layout();
		// give the new panes back their top item and loaded covers (matched by value, so a pane whose own
		// columns changed simply starts at the top)
		for (size_t i = 0; i < kept.size(); ++i) {
			Kept& k = kept[i];
			Pane* p = i < m_panes.size() ? &m_panes[i] : nullptr;
			std::unordered_map<std::string, size_t> rows;
			if (p && (!k.top.is_empty() || !k.covers.items.empty())) rows = RowsByKey(i);
			auto rowOf = [&](const pfc::string8& key) -> size_t {
				auto it = rows.find(std::string(key.c_str(), key.length()));
				return it == rows.end() ? SIZE_MAX : it->second;
			};
			// scroll first, so covers that need decoding again at a new size are the ones on screen
			if (p && !k.top.is_empty()) {
				const size_t r = rowOf(k.top);
				if (r != SIZE_MAX) ScrollToRow(i, r);
			}
			if (!k.covers.items.empty()) {
				if (p && p->grid) {
					CArtGrid::Covers mapped = k.covers;
					for (size_t c = 0; c < mapped.items.size(); ++c) mapped.items[c].first = k.coverKeys[c].is_empty() ? SIZE_MAX : rowOf(k.coverKeys[c]);
					p->grid->AdoptCovers(mapped);
				} else CArtGrid::FreeCovers(k.covers);
			}
		}
	}

	std::vector<PaneSpec> CFacetBrowser::ResolveSpecs() const {
		std::vector<PaneSpec> specs;
		uint32_t depth = 0;
		for (auto& pc : m_cfg.panes) {
			PaneSpec spec;
			bool folderHere = false;
			for (auto& key : pc.columns) {
				ColumnSpec cs;
				cs.key = key;
				cs.name = columnKeyName(key);
				if (key == kFolderColumn) {
					if (folderHere) continue;   // one folder level per pane
					folderHere = true;
					cs.folder = true;
					cs.depth = depth + 1;
				} else {
					ColumnDef def;
					if (!findColumn(key, def)) continue;   // column was removed in Preferences
					cs.pattern = def.pattern;
					cs.markers = patternHasMarkers(def.pattern);
				}
				spec.columns.push_back(cs);
			}
			if (folderHere) depth++;
			if (spec.columns.empty()) {
				ColumnSpec cs; cs.name = cs.key = "Title"; cs.pattern = "%title%";
				spec.columns.push_back(cs);
			}
			specs.push_back(spec);
		}
		return specs;
	}

	void CFacetBrowser::CreatePanes() {
		auto specs = ResolveSpecs();
		m_panes.resize(m_cfg.panes.size());
		CRect rc0(0, 0, 10, 10);
		for (size_t i = 0; i < m_panes.size(); ++i) {
			auto& pane = m_panes[i];
			pane.spec = specs[i];
			const auto& pc = m_cfg.panes[i];
			if (pc.display != Display::Columns) {
				pane.art = std::make_unique<ArtAdapter>();
				pane.art->owner = this; pane.art->pane = i;
				pane.grid = std::make_unique<CArtGrid>(pane.art.get());
				pane.grid->SetMode(pc.display);
				pane.grid->SetArtType(pc.artType);
				pane.grid->SetArtScale(pc.artScale);
				pane.grid->Create(*this, rc0, nullptr, WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0, IDC_PANE0 + (UINT)i);
				m_dark.AddGeneric(*pane.grid);
				m_dark.AddHeader(pane.grid->GetHeader());
				pane.grid->isSplitterZone = [this](CPoint pt) { return InSplitterZone(pt); };
			} else {
				pane.list = std::make_unique<CPaneList>(m_callback, static_cast<IListControlOwnerDataSource*>(this));
				pane.list->Create(*this, rc0, nullptr, 0, 0, IDC_PANE0 + (UINT)i);
				pane.list->SetSelectionModeMulti();
				pane.list->hasChildren = [this, i](size_t row) { const FacetItem* it = RowItem(i, row); return it && it->hasChildren; };
				pane.list->isSplitterZone = [this](CPoint pt) { return InSplitterZone(pt); };
				pane.list->focusChanged = [this, i](bool got) { OnPaneFocus(i, got); };
				CPaneList* list = pane.list.get();
				pane.list->columnResized = [this, list](int col, int before) { if (col >= 0) PostMessage(WM_FB_COLUMN_RESIZED, MAKEWPARAM(col, std::min(before, 0xFFFF)), (LPARAM)list); };
				pane.list->columnDragged = [this, i](size_t from, size_t to) { PostMessage(WM_FB_COLUMN_DRAGGED, (WPARAM)i, MAKELPARAM(from, to)); };
				pane.list->middleClick = [this, i](size_t row) { return OnPaneMiddleClick(i, row); };
				pane.list->isSummary = [this, i](size_t row) { return IsSummaryRow(i, row); };
				pane.list->markupText = [this, i](size_t row, size_t col, bool& markers, bool& brackets) { return MarkupText(i, row, col, markers, brackets); };
			}
			UpdateColumns(i);
		}
	}

	// Column that shows the sort indicator: the sorted column, or the column of the sort statistic
	// when it is displayed; -1 when the sort statistic is hidden.
	static int sortIndicatorColumn(const PaneConfig& pc, size_t keyColumns) {
		if (pc.sortsByPattern()) return -1;
		if (pc.sortStat < 0) return pc.sortColumn;
		auto it = std::find(pc.stats.begin(), pc.stats.end(), (uint32_t)pc.sortStat);
		return it == pc.stats.end() ? -1 : (int)(keyColumns + (it - pc.stats.begin()));
	}

	static bool paneUsesStat(const PaneConfig& pc, Stat s) {
		return pc.sortStat == (int32_t)s || std::find(pc.stats.begin(), pc.stats.end(), (uint32_t)s) != pc.stats.end();
	}

	// Width a column needs for its title: measured in the header's own font (not the list's), plus the
	// header's text margins.
	static uint32_t HeaderTextWidth(CListControl& list, const char* title) {
		CHeaderCtrl hdr = list.GetHeaderCtrl();
		if (!hdr.m_hWnd) return list.GetOptimalColumnWidthFixed(title);
		CClientDC dc(hdr);
		HFONT f = hdr.GetFont();
		HFONT old = dc.SelectFont(f ? f : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
		pfc::stringcvt::string_wide_from_utf8 w(title);
		CSize sz; dc.GetTextExtent(w, (int)wcslen(w), &sz);
		dc.SelectFont(old);
		return (uint32_t)(sz.cx + MulDiv(14, list.GetDPI().cx, 96));
	}

	void CFacetBrowser::UpdateColumns(size_t i) {
		auto& pane = m_panes[i];
		const auto& pc = m_cfg.panes[i];
		std::vector<std::pair<pfc::string8, bool>> cols;
		for (auto& c : pane.spec.columns) cols.emplace_back(c.name, false);
		for (auto s : pc.stats) cols.emplace_back(statLabel(s), true);
		const int sortCol = sortIndicatorColumn(pc, pane.spec.columns.size());
		if (pane.grid) { pane.grid->SetColumns(cols, sortCol, pc.sortDescending); return; }
		if (!pane.list) return;
		auto& list = *pane.list;
		if (list.IsHeaderEnabled()) list.ResetColumns(false);
		else {
			list.InitializeHeaderCtrl(HDS_FULLDRAG | HDS_BUTTONS | HDS_DRAGDROP);   // HDS_BUTTONS: without it the header sends no clicks; HDS_DRAGDROP: titles can be dragged to reorder the columns
			// libPPUI gives the header the list's WM_GETFONT, which is nothing (the default Windows font, too
			// small): use the Default font from Preferences, like the playlist's column titles
			list.SetHeaderFont(m_callback->query_font_ex(ui_font_default));
		}
		for (size_t c = 0; c < cols.size(); ++c) {
			uint32_t w = 100;
			if (int saved = SavedWidth(i, c)) w = (uint32_t)saved;
			else if (cols[c].second) {
				const Stat st = (Stat)pc.stats[c - pane.spec.columns.size()];
				const char* sample = "00000";
				switch (st) {
				case Stat::FirstAdded: case Stat::LastAdded: case Stat::FirstPlayed: case Stat::LastPlayed: case Stat::LastModified: case Stat::FileCreated:
					sample = "0000-00-00 00:00:00"; break;
				case Stat::FirstRelease: case Stat::LastRelease: sample = "0000-00-00"; break;
				case Stat::Duration: case Stat::PlayedDuration: sample = "00d 00:00:00"; break;
				case Stat::TotalSize: sample = "000.00 GB"; break;
				case Stat::Bitrate: sample = "0000 kbps"; break;
				case Stat::TotalPeak: sample = "0.000000"; break;
				default: break;
				}
				// the title is drawn in the header's font, which is usually smaller than the list's
				w = std::max(list.GetOptimalColumnWidthFixed(sample), HeaderTextWidth(list, cols[c].first));
			}
			list.AddColumn(cols[c].first, w, cols[c].second ? HDF_RIGHT : HDF_LEFT, false);
		}
		if (sortCol >= 0 && sortCol < (int)cols.size()) list.SetSortIndicator(sortCol, !pc.sortDescending);
		list.ReloadData();
	}

	void CFacetBrowser::ApplyFonts() {
		HFONT listFont = m_callback->query_font_ex(ui_font_lists);
		HFONT uiFont = m_callback->query_font_ex(ui_font_default);
		for (CWindow w : { (CWindow)m_btnSource, (CWindow)m_btnFilter, (CWindow)m_search, (CWindow)m_btnAction, (CWindow)m_btnHelp }) w.SetFont(uiFont);
		SetSearchMargin();   // a new font resets the edit's margins
		for (size_t i = 0; i < m_panes.size(); ++i) {
			auto& p = m_panes[i];
			if (p.list) { p.list->SetFont(listFont); p.list->SetHeaderFont(uiFont); UpdateColumns(i); }
			if (p.grid) {
				p.grid->SetFont(listFont);
				p.grid->SetHeaderFont(uiFont);   // column titles in the Default font, like the playlist's header
			}
		}
		CClientDC dc(*this);
		HFONT old = dc.SelectFont(uiFont);
		TEXTMETRIC tm = {}; dc.GetTextMetrics(&tm);
		dc.SelectFont(old);
		const int dpi = QueryScreenDPI(*this);
		m_toolbarH = tm.tmHeight + MulDiv(8, dpi, 96);
		// The bar is exactly as high as the search box, which gets its height from its font (a taller
		// edit would show the text at the top), so all items share the bar's top and bottom lines.
		// The bar's top (or bottom) line is the panes' frame line, hence one line less.
		if (m_search.m_hWnd) {
			CRect cr; m_search.GetWindowRect(cr);
			if (cr.Height() > 0) m_toolbarH = cr.Height() - 1;   // frame lines are 1px (m_border)
		}
		m_gap = MulDiv(4, dpi, 96);
		m_border = 1;                         // foobar2000's own frames are 1px at any scaling
		m_grab = MulDiv(3, dpi, 96);          // extra pixels either side of a divider that still grab it
	}

	void CFacetBrowser::ApplyColors() {
		if (!m_editBrush.IsNull()) m_editBrush.DeleteObject();
		m_editBrush.CreateSolidBrush(m_callback->query_std_color(ui_color_background));
		for (auto& p : m_panes) {
			if (p.list) p.list->ui_colors_changed();
			if (p.grid) p.grid->ColorsChanged();
		}
		// the toolbar buttons and search box are child windows, which Invalidate() alone leaves with
		// the old theme's colours until something repaints them (e.g. hovering a button)
		RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	}

	HBRUSH CFacetBrowser::OnCtlColorEdit(CDCHandle dc, CEdit) {
		dc.SetTextColor(m_callback->query_std_color(ui_color_text));
		dc.SetBkColor(m_callback->query_std_color(ui_color_background));
		return m_editBrush;
	}

	// The search history drop-down (the combo's list box) asks its parent for colours too.
	HBRUSH CFacetBrowser::OnCtlColorListBox(CDCHandle dc, CListBox) {
		dc.SetTextColor(m_callback->query_std_color(ui_color_text));
		dc.SetBkColor(m_callback->query_std_color(ui_color_background));
		return m_editBrush;
	}

	// Height of the search combo including its drop-down: as many rows as the history has
	// (at most 12), so the list never opens as a big empty box.
	int CFacetBrowser::SearchDropHeight(int editH) {
		const int count = m_search.m_hWnd ? m_search.GetCount() : 0;
		const int rows = std::min(count, 12);
		if (m_search.m_hWnd) m_search.SetMinVisible(std::max(1, rows));
		const int itemH = m_search.m_hWnd ? std::max(1, (int)m_search.GetItemHeight(0)) : editH;
		return editH + itemH * rows + 2;
	}

	void CFacetBrowser::OnSearchDropDown(UINT, int, CWindow) {
		// nothing in the history: don't show an empty list
		if (m_search.GetCount() == 0) m_search.PostMessage(CB_SHOWDROPDOWN, FALSE);
	}

	BOOL CFacetBrowser::OnEraseBkgnd(CDCHandle dc) {
		CRect rc; GetClientRect(rc);
		dc.FillSolidRect(rc, m_callback->query_std_color(ui_color_background));
		return TRUE;
	}

	void CFacetBrowser::OnPaint(CDCHandle) {
		CPaintDC dc(*this);
		{
			const COLORREF line = LineColor();
			// Outer frame around all panes.
			if (!m_panes.empty() && !m_frameRect.IsRectEmpty()) {
				const CRect& f = m_frameRect; const int w = m_border;
				dc.FillSolidRect(CRect(f.left, f.top, f.right, f.top + w), line);
				dc.FillSolidRect(CRect(f.left, f.bottom - w, f.right, f.bottom), line);
				dc.FillSolidRect(CRect(f.left, f.top, f.left + w, f.bottom), line);
				dc.FillSolidRect(CRect(f.right - w, f.top, f.right, f.bottom), line);
			}
			// A frame around the toolbar too, like other Default UI elements; it shares its line with the panes' frame.
			if (!m_toolbarRect.IsRectEmpty()) {
				CRect t = m_toolbarRect; const int w = m_border;
				if (!m_panes.empty() && !m_frameRect.IsRectEmpty()) { if (m_cfg.toolbarBottom) t.top -= w; else t.bottom += w; }
				dc.FillSolidRect(CRect(t.left, t.top, t.right, t.top + w), line);
				dc.FillSolidRect(CRect(t.left, t.bottom - w, t.right, t.bottom), line);
				dc.FillSolidRect(CRect(t.left, t.top, t.left + w, t.bottom), line);
				dc.FillSolidRect(CRect(t.right - w, t.top, t.right, t.bottom), line);
			}
			// One divider centred in each gap between neighbouring panes.
			for (size_t i = 0; i + 1 < m_panes.size(); ++i) {
				const CRect& a = m_panes[i].rect; const CRect& b = m_panes[i + 1].rect;
				if (a.IsRectEmpty() || b.IsRectEmpty()) continue;
				const int x = (a.right + b.left - m_border) / 2;
				dc.FillSolidRect(CRect(x, a.top, x + m_border, a.bottom), line);
			}
		}
		if (m_error.length() > 0) {
			CRect rc; GetClientRect(rc);
			rc.DeflateRect(m_gap * 3, m_gap * 3);
			dc.SetBkMode(TRANSPARENT);
			dc.SetTextColor(m_callback->query_std_color(ui_color_text));
			HFONT old = dc.SelectFont(m_callback->query_font_ex(ui_font_default));
			dc.DrawText(pfc::stringcvt::string_wide_from_utf8(m_error), -1, rc, DT_WORDBREAK | DT_NOPREFIX);
			dc.SelectFont(old);
		}
	}

	void CFacetBrowser::Layout() {
		if (!m_hWnd) return;
		CRect rc; GetClientRect(rc);
		CRect area = rc;
		m_toolbarRect.SetRectEmpty();
		if (ToolbarShown()) {
			const int dpi = QueryScreenDPI(*this);
			const uint32_t items = m_cfg.toolbarItems;
			if (m_cfg.toolbarBottom) { m_toolbarRect = CRect(rc.left, rc.bottom - m_toolbarH, rc.right, rc.bottom); area.bottom = m_toolbarRect.top; }
			else { m_toolbarRect = CRect(rc.left, rc.top, rc.right, rc.top + m_toolbarH); area.top = m_toolbarRect.bottom; }
			// Like Facets: the items fill the framed toolbar edge to edge. Each item draws a 1px frame in
			// the line colour; the items overlap the toolbar's frame (shared with the panes' frame) and
			// their neighbours by that line, so every edge is one single line.
			CRect bar = m_toolbarRect;
			if (!m_panes.empty()) { if (m_cfg.toolbarBottom) bar.top -= m_border; else bar.bottom += m_border; }
			CClientDC dc(*this);
			HFONT old = dc.SelectFont(m_callback->query_font_ex(ui_font_default));
			auto textW = [&](CWindow w, int extra) {
				CString s; w.GetWindowText(s);
				CSize sz; dc.GetTextExtent(s, s.GetLength(), &sz);
				return sz.cx + MulDiv(extra, dpi, 96);
			};
			const int wSource = (items & TB_SOURCE) ? textW(m_btnSource, 40) : 0, wFilter = (items & TB_FILTER) ? textW(m_btnFilter, 40) : 0;   // + room for the drawn triangle
			int wAction = (items & TB_ACTION) ? textW(m_btnAction, 40) : 0;   // like Source and Filter: label + drawn triangle
			const int wHelp = (items & TB_HELP) ? MulDiv(26, dpi, 96) : 0;
			const bool search = (items & TB_SEARCH) != 0;
			dc.SelectFont(old);
			int shown = 0;
			for (uint32_t b = TB_SOURCE; b <= TB_HELP; b <<= 1) if (items & b) ++shown;
			// Narrow panel: the action button gives up width first (its label gets an ellipsis),
			// so the search box keeps a usable size and nothing overlaps.
			if (wAction) {
				const int minSearch = search ? MulDiv(80, dpi, 96) : 0, minAction = MulDiv(44, dpi, 96);
				const int room = bar.Width() - wSource - wFilter - wHelp + (shown - 1) * m_border - minSearch;
				if (wAction > room) wAction = std::max(minAction, room);
			}
			// all toolbar items move in one go, so they repaint once
			HDWP tb = BeginDeferWindowPos(5);
			auto place = [&](CWindow w, int x, int y, int cx, int cy) { tb = ::DeferWindowPos(tb, w, NULL, x, y, cx, cy, SWP_NOZORDER | SWP_NOACTIVATE); };
			int x = bar.left;
			if (wSource) { place(m_btnSource, x, bar.top, wSource, bar.Height()); x += wSource - m_border; }
			if (wFilter) { place(m_btnFilter, x, bar.top, wFilter, bar.Height()); x += wFilter - m_border; }
			int right = bar.right;
			if (wHelp) { place(m_btnHelp, right - wHelp, bar.top, wHelp, bar.Height()); right -= wHelp - m_border; }
			if (wAction) { place(m_btnAction, right - wAction, bar.top, wAction, bar.Height()); right -= wAction - m_border; }
			// a drop-down combo's window height is its closed (edit) height; the height given here includes the drop-down
			if (search) place(m_search, x, bar.top, std::max(40, right - x), SearchDropHeight(bar.Height()));
			EndDeferWindowPos(tb);
		}

		const size_t n = m_panes.size();
		m_frameRect = area;
		area.DeflateRect(m_border, m_border); // outer frame, painted in OnPaint
		if (n == 0) return;
		uint64_t total = 0;
		for (auto& p : m_cfg.panes) total += p.weight;
		const int span = area.Width() - (int)(n - 1) * m_border;
		int pos = area.left;
		HDWP dwp = BeginDeferWindowPos((int)n);
		for (size_t i = 0; i < n; ++i) {
			int size = (i + 1 == n) ? (area.right - pos) : (int)((uint64_t)std::max(0, span) * m_cfg.panes[i].weight / std::max<uint64_t>(1, total));
			CRect r(pos, area.top, pos + size, area.bottom);
			m_panes[i].rect = r;
			if (CWindow w = m_panes[i].wnd()) dwp = ::DeferWindowPos(dwp, w, NULL, r.left, r.top, r.Width(), r.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
			pos += size + m_border;
		}
		EndDeferWindowPos(dwp);

		for (size_t i = 0; i < n; ++i) FitKeyColumns(i);
		Invalidate();
	}

	// Key columns share the width left over by the statistics columns. Called again after every
	// reload, since loading rows can add a vertical scrollbar and narrow the list.
	void CFacetBrowser::FitKeyColumns(size_t i) {
		auto& p = m_panes[i];
		if (!p.list) return;
		CRect lr; p.list->GetClientRect(lr);
		const size_t keys = p.spec.columns.size(), total = keys + m_cfg.panes[i].stats.size();
		// Statistics the user hasn't resized are as wide as their widest value in the pane (the summary
		// item's total included), or their title. They used to be sized for the longest value the
		// statistic could ever have, e.g. "00d 00:00:00" for a column of "3:45" durations.
		const size_t rowCount = std::min(RowCount(i), p.list->GetItemCount());
		for (size_t c = keys; c < total && c < p.list->GetColumnCount(); ++c) {
			if (SavedWidth(i, c)) continue;
			// digits are about equally wide in most fonts: measure only the few longest texts
			pfc::string8 longest[3];
			for (size_t r = 0; r < rowCount; ++r) {
				pfc::string8 t = CellText(i, r, c);
				if (m_statStyle.is_valid()) { pfc::string8 st = StyledStat(i, r, c); if (!st.is_empty()) t = stripMarkers(st); }
				if (t.length() <= longest[2].length()) continue;
				size_t k = 2;
				while (k > 0 && t.length() > longest[k - 1].length()) { longest[k] = longest[k - 1]; --k; }
				longest[k] = std::move(t);
			}
			uint32_t w = HeaderTextWidth(*p.list, statLabel(m_cfg.panes[i].stats[c - keys]));
			for (auto& t : longest) if (!t.is_empty()) w = std::max(w, p.list->GetOptimalColumnWidthFixed(t));
			if ((int)w != p.list->GetHeaderItemWidth((int)c)) p.list->ResizeColumn(c, w, false);
		}
		int fixed = 0;
		std::vector<size_t> free;
		for (size_t c = 0; c < total; ++c) {
			if (c < keys && SavedWidth(i, c) == 0) free.push_back(c);
			else fixed += p.list->GetHeaderItemWidth((int)c);
		}
		if (free.empty()) return;
		int each = (lr.Width() - fixed) / (int)free.size();
		if (each > 20) for (size_t k = 0; k < free.size(); ++k) p.list->ResizeColumn(free[k], each, k + 1 == free.size());
	}

	pfc::string8 CFacetBrowser::WidthKey(const PaneConfig& pc, const PaneSpec& spec, size_t col) {
		if (col < spec.columns.size()) return spec.columns[col].key;   // the name, unless several columns share it
		const size_t s = col - spec.columns.size();
		if (s >= pc.stats.size()) return pfc::string8();
		if (isCustomStat(pc.stats[s])) return PFC_string_formatter() << "cstat:" << statLabel(pc.stats[s]);
		return PFC_string_formatter() << "stat:" << pc.stats[s];
	}

	int CFacetBrowser::SavedWidth(size_t i, size_t col) const {
		if (i >= m_panes.size() || !m_panes[i].list) return 0;
		const auto& pc = m_cfg.panes[i];
		const pfc::string8 key = WidthKey(pc, m_panes[i].spec, col);
		for (auto& w : pc.widths) if (w.first == key) return MulDiv((int)w.second, m_panes[i].list->GetDPI().cx, 96);
		return 0;
	}

	LRESULT CFacetBrowser::OnColumnResized(UINT, WPARAM wp, LPARAM list) {
		const size_t i = PaneIndex(reinterpret_cast<const void*>(list));
		if (i >= m_panes.size() || !m_panes[i].list) return 0;
		const int col = LOWORD(wp), before = HIWORD(wp);
		auto& pc = m_cfg.panes[i];
		const pfc::string8 key = WidthKey(pc, m_panes[i].spec, (size_t)col);
		if (key.is_empty()) return 0;
		const int px = m_panes[i].list->GetHeaderItemWidth(col);
		if (px == before) return 0;   // a click on the divider that didn't change the width: keep sharing the pane's width
		const uint32_t w = (uint32_t)std::max(1, MulDiv(px, 96, m_panes[i].list->GetDPI().cx));
		bool found = false;
		for (auto& e : pc.widths) if (e.first == key) { e.second = w; found = true; }
		if (!found) pc.widths.emplace_back(key, w);
		return 0;
	}

	LRESULT CFacetBrowser::OnColumnDragged(UINT, WPARAM paneIndex, LPARAM fromTo) {
		const size_t i = (size_t)paneIndex;
		if (i >= m_panes.size()) return 0;
		auto& pc = m_cfg.panes[i];
		const auto& spec = m_panes[i].spec;
		const size_t keys = spec.columns.size(), total = keys + pc.stats.size();
		size_t from = LOWORD(fromTo), to = HIWORD(fromTo);
		if (from >= total || to >= total) return 0;
		// the pane's own columns stay in front of its statistics
		if (from < keys) to = std::min(to, keys - 1);
		else to = std::max(to, keys);
		if (from == to) return 0;
		const bool sortsByColumn = !pc.sortsByPattern() && pc.sortStat < 0;
		if (from < keys) {
			std::vector<pfc::string8> order;
			for (auto& cs : spec.columns) order.push_back(cs.key);
			std::vector<size_t> perm(keys);
			for (size_t k = 0; k < keys; ++k) perm[k] = k;
			const pfc::string8 sorted = sortsByColumn && pc.sortColumn >= 0 && (size_t)pc.sortColumn < keys ? order[pc.sortColumn] : pfc::string8();
			const pfc::string8 moved = order[from];
			order.erase(order.begin() + from); order.insert(order.begin() + to, moved);
			perm.erase(perm.begin() + from); perm.insert(perm.begin() + to, from);
			// columns the pane couldn't show (none, normally) stay behind the others
			for (auto& c : pc.columns) if (std::find(order.begin(), order.end(), c) == order.end()) order.push_back(c);
			pc.columns = order;
			if (!sorted.is_empty()) pc.sortColumn = (int32_t)(std::find(pc.columns.begin(), pc.columns.end(), sorted) - pc.columns.begin());
			// selected items are known by their value, whose columns are now in the new order
			for (auto& s : m_panes[i].selected) s = reorderKey(s, perm);
		} else {
			const uint32_t s = pc.stats[from - keys];
			pc.stats.erase(pc.stats.begin() + (from - keys));
			pc.stats.insert(pc.stats.begin() + (to - keys), s);
			if (sortsByColumn && pc.sortColumn >= (int32_t)keys) {
				const int32_t f = (int32_t)from, t = (int32_t)to;
				if (pc.sortColumn == f) pc.sortColumn = t;
				else if (f < pc.sortColumn && pc.sortColumn <= t) pc.sortColumn--;
				else if (t <= pc.sortColumn && pc.sortColumn < f) pc.sortColumn++;
			}
		}
		CreatePanesKeepSelection();
		return 0;
	}


	int CFacetBrowser::SplitterAt(CPoint pt) const {
		for (size_t i = 0; i + 1 < m_panes.size(); ++i) {
			const CRect& r = m_panes[i].rect;
			if (pt.x >= r.right - m_grab && pt.x < r.right + m_border + m_grab && pt.y >= r.top && pt.y < r.bottom) return (int)i;
		}
		return -1;
	}

	void CFacetBrowser::OnLButtonDown(UINT, CPoint pt) {
		m_drag = SplitterAt(pt);
		if (m_drag < 0) return;
		m_dragStart = pt;
		m_dragWeights.clear();
		for (auto& p : m_cfg.panes) m_dragWeights.push_back(p.weight);
		SetCapture();
	}

	void CFacetBrowser::OnMouseMove(UINT, CPoint pt) {
		if (m_drag < 0 || GetCapture() != m_hWnd) return;
		const size_t a = (size_t)m_drag, b = a + 1;
		uint64_t total = 0; for (auto w : m_dragWeights) total += w;
		CRect rc; GetClientRect(rc);
		const int span = rc.Width() - (int)(m_panes.size() - 1) * m_border;
		const double pxPerWeight = span > 0 ? (double)span / total : 1;
		const int delta = pt.x - m_dragStart.x;
		const double wa = m_dragWeights[a] + delta / pxPerWeight, wb = m_dragWeights[b] - delta / pxPerWeight;
		const double minW = 30 / pxPerWeight;
		if (wa < minW || wb < minW) return;
		m_cfg.panes[a].weight = (uint32_t)wa;
		m_cfg.panes[b].weight = (uint32_t)wb;
		Layout();
	}

	void CFacetBrowser::OnLButtonUp(UINT, CPoint) {
		if (m_drag >= 0) { m_drag = -1; ReleaseCapture(); }
	}

	BOOL CFacetBrowser::OnSetCursor(CWindow wnd, UINT hit, UINT) {
		if (wnd == m_hWnd && hit == HTCLIENT) {
			CPoint pt; GetCursorPos(&pt); ScreenToClient(&pt);
			if (SplitterAt(pt) >= 0 || m_drag >= 0) { SetCursor(LoadCursor(NULL, IDC_SIZEWE)); return TRUE; }
		}
		SetMsgHandled(FALSE);
		return FALSE;
	}

	void CFacetBrowser::OnSetFocus(CWindow) {
		if (!m_panes.empty()) {
			size_t i = std::min(m_lastPane, m_panes.size() - 1);
			if (CWindow w = m_panes[i].wnd()) w.SetFocus();
		}
	}

	void CFacetBrowser::OnTimer(UINT_PTR id) {
		if (id == kFreePanesTimer) { FreeDeadPanes(); return; }
		KillTimer(id);
		if (id == TIMER_REBUILD || id == TIMER_SEARCH) RebuildSource();
		else if (id == TIMER_TYPED_SELECTION) FlushTypedSelection();
		else if (id == TIMER_SELECT_ACTION) {
			if (m_selectActionPane < m_panes.size() && m_panes[m_selectActionPane].grid && m_panes[m_selectActionPane].grid->IsPressed()) {
				// the button is still down on a cover: a click or the start of a drag (ArtDataObject)
				SetTimer(TIMER_SELECT_ACTION, 50);
				return;
			}
			m_selectActionPending = false;
			if (m_selectActionPane < m_panes.size()) RunToolbarAction(m_selectActionPane);
		}
	}

	static COLORREF mixColor(COLORREF a, COLORREF b, int pct) {
		return RGB((GetRValue(a) * (100 - pct) + GetRValue(b) * pct) / 100, (GetGValue(a) * (100 - pct) + GetGValue(b) * pct) / 100, (GetBValue(a) * (100 - pct) + GetBValue(b) * pct) / 100);
	}

	COLORREF CFacetBrowser::LineColor() const {
		// Dark mode: the frame colour foobar2000's own controls use (tab control, headers): COLOR_WINDOWFRAME, #646464.
		if (m_callback->is_dark_mode()) return ::GetSysColor(COLOR_WINDOWFRAME);
		return mixColor(m_callback->query_std_color(ui_color_background), m_callback->query_std_color(ui_color_text), 12);
	}

	LRESULT CFacetBrowser::OnButtonCustomDraw(LPNMHDR hdr) {
		const HWND from = hdr->hwndFrom;
		if (from != m_btnSource && from != m_btnFilter && from != m_btnAction && from != m_btnHelp) { SetMsgHandled(FALSE); return CDRF_DODEFAULT; }
		auto cd = reinterpret_cast<LPNMCUSTOMDRAW>(hdr);
		if (cd->dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;

		CWindow btn(from);
		CDCHandle dc(cd->hdc);
		CRect rc = cd->rc;
		const COLORREF bg = m_callback->query_std_color(ui_color_background);
		const COLORREF tx = m_callback->query_std_color(ui_color_text);
		const bool dark = m_callback->is_dark_mode();
		const UINT st = cd->uItemState;
		const LRESULT bstate = btn.SendMessage(BM_GETSTATE);
		const bool pressed = (st & CDIS_SELECTED) || (bstate & (BST_PUSHED | BST_DROPDOWNPUSHED));
		const bool hot = (st & CDIS_HOT) != 0;
		const bool disabled = (st & CDIS_DISABLED) != 0;
		const COLORREF fill = pressed ? mixColor(bg, tx, dark ? 16 : 14) : hot ? mixColor(bg, tx, dark ? 9 : 7) : bg;

		dc.FillSolidRect(rc, fill);
		{ CBrush frame; frame.CreateSolidBrush(LineColor()); CRect f = rc; for (int k = 0; k < m_border; ++k) { dc.FrameRect(f, frame); f.DeflateRect(1, 1); } }

		// down-pointing triangle, drawn rather than a "▾" character (fonts without it, e.g. under Wine, show a box)
		const int dpi = QueryScreenDPI(*this);
		const int triH = std::max(2, MulDiv(3, dpi, 96));
		auto triangle = [&](int cx, int cy) {
			POINT tri[3] = { { cx - triH, cy - triH / 2 }, { cx + triH + 1, cy - triH / 2 }, { cx, cy + triH / 2 + 1 } };
			CBrush tb; tb.CreateSolidBrush(disabled ? mixColor(bg, tx, 45) : tx);
			CPen tp; tp.CreatePen(PS_SOLID, 1, disabled ? mixColor(bg, tx, 45) : tx);
			HBRUSH ob = dc.SelectBrush(tb); HPEN op = dc.SelectPen(tp);
			dc.Polygon(tri, 3);
			dc.SelectBrush(ob); dc.SelectPen(op);
		};

		CRect textRc = rc;
		// The action button is a split button drawn like the drop-down buttons: "Send to playlist ▾",
		// with no divider. Its drop-down part (set below) starts halfway between the label and the triangle.
		const bool split = from == m_btnAction;
		const bool drop = from == m_btnSource || from == m_btnFilter || split;

		CString text; btn.GetWindowText(text);
		HFONT old = dc.SelectFont(btn.GetFont());
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(disabled ? mixColor(bg, tx, 45) : tx);
		if (drop) {
			// label and triangle centred together: "Library ▾"
			const int gap = MulDiv(5, dpi, 96), triW = 2 * triH + 1;
			CSize sz; dc.GetTextExtent(text, text.GetLength(), &sz);
			const int avail = textRc.Width() - 2 * m_border - gap - triW;
			const int textW = std::min<int>(sz.cx, std::max(0, avail));
			const int left = textRc.left + (textRc.Width() - (textW + gap + triW)) / 2;
			CRect t(left, textRc.top, left + textW, textRc.bottom);
			dc.DrawText(text, text.GetLength(), t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
			triangle(t.right + gap + triH, (rc.top + rc.bottom) / 2);
			if (split) {
				// clicks on the triangle and to its right open the menu; on the label they run the action
				BUTTON_SPLITINFO si = {}; si.mask = BCSIF_SIZE;
				btn.SendMessage(BCM_GETSPLITINFO, 0, (LPARAM)&si);
				const int want = std::max(1, (int)(rc.right - (t.right + gap / 2)));
				if (si.size.cx != want) { si.mask = BCSIF_SIZE; si.size.cx = want; si.size.cy = 0; btn.SendMessage(BCM_SETSPLITINFO, 0, (LPARAM)&si); }
			}
		} else {
			dc.DrawText(text, text.GetLength(), textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
		}
		dc.SelectFont(old);
		if ((st & CDIS_FOCUS) && !(btn.SendMessage(WM_QUERYUISTATE) & UISF_HIDEFOCUS)) {
			CRect f = rc; f.DeflateRect(3, 3); dc.SetTextColor(tx); dc.DrawFocusRect(f);
		}
		return CDRF_SKIPDEFAULT;
	}

	bool CFacetBrowser::InSplitterZone(CPoint screenPt) const {
		if (!m_hWnd) return false;
		CPoint pt = screenPt; ScreenToClient(&pt);
		return SplitterAt(pt) >= 0;
	}

	LRESULT CFacetBrowser::OnSearchComboPaint(UINT msg, WPARAM wp, LPARAM lp) {
		const LRESULT r = m_searchCombo.DefWindowProc(msg, wp, lp);
		CClientDC dc(m_searchCombo);
		CRect rc; m_searchCombo.GetClientRect(rc);
		CBrush frame; frame.CreateSolidBrush(LineColor());
		dc.FrameRect(rc, frame);
		// the themed combo also draws an inner light ring; cover it so there is one line only
		CBrush fill; fill.CreateSolidBrush(m_callback->query_std_color(ui_color_background));
		CRect in = rc; in.DeflateRect(1, 1); dc.FrameRect(in, fill); in.DeflateRect(1, 1); dc.FrameRect(in, fill);
		if (m_callback->is_dark_mode() && needsOwnDarkDrawing()) {
			// no dark combo theme (Wine): the drop-down button would stay light, so draw it
			COMBOBOXINFO info = { sizeof(info) };
			if (m_searchCombo.SendMessage(CB_GETCOMBOBOXINFO, 0, (LPARAM)&info) && !IsRectEmpty(&info.rcButton)) {
				const COLORREF bg = m_callback->query_std_color(ui_color_background), tx = m_callback->query_std_color(ui_color_text);
				CRect b = info.rcButton;
				dc.FillSolidRect(b, (info.stateButton & STATE_SYSTEM_PRESSED) ? mixColor(bg, tx, 16) : bg);
				const int dpi = QueryScreenDPI(*this), triH = std::max(2, MulDiv(3, dpi, 96));
				const int cx = (b.left + b.right) / 2, cy = (b.top + b.bottom) / 2;
				const COLORREF col = m_searchCombo.IsWindowEnabled() ? tx : mixColor(bg, tx, 45);
				POINT tri[3] = { { cx - triH, cy - triH / 2 }, { cx + triH + 1, cy - triH / 2 }, { cx, cy + triH / 2 + 1 } };
				CBrush tb; tb.CreateSolidBrush(col);
				CPen tp; tp.CreatePen(PS_SOLID, 1, col);
				HBRUSH ob = dc.SelectBrush(tb); HPEN op = dc.SelectPen(tp);
				dc.Polygon(tri, 3);
				dc.SelectBrush(ob); dc.SelectPen(op);
			}
		}
		return r;
	}

	CRect CFacetBrowser::SearchClearRect() const {
		CRect rc;
		if (!m_searchEdit.m_hWnd) return rc;
		m_searchEdit.GetClientRect(rc);
		const int w = std::min(rc.Width() / 3, MulDiv(18, QueryScreenDPI(m_searchEdit), 96));
		rc.left = rc.right - w;
		return rc;
	}

	void CFacetBrowser::SetSearchMargin() {
		if (!m_searchEdit.m_hWnd) return;
		// left: a little space between the box's line and the text (the font-based default can be 0);
		// right: room for the x
		const int dpi = QueryScreenDPI(m_searchEdit);
		m_searchEdit.SetMargins(MulDiv(4, dpi, 96), MulDiv(18, dpi, 96));
	}

	void CFacetBrowser::ClearSearch() {
		m_search.SetWindowText(L"");
		KillTimer(TIMER_SEARCH);
		RebuildSource();
	}

	// EN_CHANGE from the edit, for typed and set text alike: show or hide the x
	LRESULT CFacetBrowser::OnSearchComboCommand(UINT, WPARAM wp, LPARAM lp) {
		if (HIWORD(wp) == EN_CHANGE && (HWND)lp == m_searchEdit.m_hWnd) m_searchEdit.InvalidateRect(SearchClearRect(), TRUE);
		SetMsgHandled(FALSE);
		return 0;
	}

	LRESULT CFacetBrowser::OnSearchEditPaint(UINT msg, WPARAM wp, LPARAM lp) {
		const LRESULT r = m_searchEdit.DefWindowProc(msg, wp, lp);
		if (!SearchClearShown()) return r;
		CClientDC dc(m_searchEdit);
		const CRect b = SearchClearRect();
		const COLORREF bg = m_callback->query_std_color(ui_color_background), tx = m_callback->query_std_color(ui_color_text);
		const COLORREF col = mixColor(bg, tx, 70);
		const int dpi = QueryScreenDPI(m_searchEdit), h = std::max(3, MulDiv(4, dpi, 96));
		const int cx = (b.left + b.right) / 2, cy = (b.top + b.bottom) / 2;
		CPen pen; pen.CreatePen(PS_SOLID, std::max(1, MulDiv(1, dpi, 96)), col);
		HPEN old = dc.SelectPen(pen);
		dc.MoveTo(cx - h, cy - h); dc.LineTo(cx + h + 1, cy + h + 1);
		dc.MoveTo(cx + h, cy - h); dc.LineTo(cx - h - 1, cy + h + 1);
		dc.SelectPen(old);
		return r;
	}

	void CFacetBrowser::OnSearchEditLButtonDown(UINT, CPoint pt) {
		if (SearchClearShown() && SearchClearRect().PtInRect(pt)) {
			m_searchEdit.SetFocus();
			ClearSearch();
			return;
		}
		SetMsgHandled(FALSE);
	}

	BOOL CFacetBrowser::OnSearchEditSetCursor(CWindow, UINT hit, UINT) {
		if (hit == HTCLIENT && SearchClearShown()) {
			CPoint pt; GetCursorPos(&pt); m_searchEdit.ScreenToClient(&pt);
			if (SearchClearRect().PtInRect(pt)) { SetCursor(LoadCursor(nullptr, IDC_ARROW)); return TRUE; }
		}
		SetMsgHandled(FALSE);
		return FALSE;
	}

	void CFacetBrowser::FreeDeadPanes() {
		auto busy = [](const Pane& p) {
			return (p.list && p.list->m_hWnd != NULL) || (p.grid && p.grid->m_hWnd != NULL);
		};
		m_graveyard.erase(std::remove_if(m_graveyard.begin(), m_graveyard.end(), [&](const Pane& p) { return !busy(p); }), m_graveyard.end());
		if (m_graveyard.empty()) KillTimer(kFreePanesTimer);
	}

	// ================================================================ toolbar

	void CFacetBrowser::UpdateToolbarText() {
		// the drop-down triangle after these labels is drawn by OnButtonCustomDraw
		const char* src = m_cfg.source == Source::Playlist ? "Playlist" : m_cfg.source == Source::Automatic ? "Automatic" : "Library";
		m_btnSource.SetWindowText(pfc::stringcvt::string_wide_from_utf8(src));
		pfc::string8 filt = "Filter";
		if (m_cfg.filters.size() == 1) filt = m_cfg.filters[0];
		else if (m_cfg.filters.size() > 1) filt = PFC_string_formatter() << m_cfg.filters.size() << " filters";
		m_btnFilter.SetWindowText(pfc::stringcvt::string_wide_from_utf8(filt));
		m_btnAction.SetWindowText(pfc::stringcvt::string_wide_from_utf8(actionName(m_cfg.action)));
		if (m_hWnd) Layout();
	}

	void CFacetBrowser::OnSourceButton(UINT, int, CWindow) {
		CRect r; m_btnSource.GetWindowRect(r);
		CMenu menu; menu.CreatePopupMenu();
		menu.AppendMenu(MF_STRING, 1, L"Library");
		menu.AppendMenu(MF_STRING, 2, L"Playlist");
		menu.AppendMenu(MF_STRING, 3, L"Automatic");
		menu.CheckMenuRadioItem(1, 3, 1 + (UINT)m_cfg.source, MF_BYCOMMAND);
		CMenuDescriptionMap desc(*this);
		desc.Set(1, "Activates \"Library\" source.");
		desc.Set(2, "Activates \"Playlist\" source.");
		desc.Set(3, "Automatically switches between library and playlist.");
		int cmd = menu.TrackPopupMenuEx(TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, r.left, m_cfg.toolbarBottom ? r.top : r.bottom, desc, nullptr);
		if (cmd <= 0) return;
		m_cfg.source = (Source)(cmd - 1);
		UpdateToolbarText();
		RebuildSource();
	}

	void CFacetBrowser::OnFilterButton(UINT, int, CWindow) {
		auto filters = getFilters();
		CRect r; m_btnFilter.GetWindowRect(r);
		CMenu menu; menu.CreatePopupMenu();
		CMenuDescriptionMap desc(*this);
		for (size_t i = 0; i < filters.size(); ++i) {
			bool on = std::find(m_cfg.filters.begin(), m_cfg.filters.end(), filters[i].name) != m_cfg.filters.end();
			menu.AppendMenu(MF_STRING | (on ? MF_CHECKED : 0), 100 + (UINT)i, pfc::stringcvt::string_wide_from_utf8(filters[i].name));
			desc.Set(100 + (UINT)i, PFC_string_formatter() << "Toggles \"" << filters[i].name << "\" filter with query: " << filters[i].query);
		}
		if (!filters.empty()) menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING | (m_cfg.multipleFilters ? MF_CHECKED : 0), 1, L"Multiple filters");
		desc.Set(1, "Toggles multiple filters.");
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, 2, L"Preferences");
		desc.Set(2, "Opens filters preferences page.");
		int cmd = menu.TrackPopupMenuEx(TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, r.left, m_cfg.toolbarBottom ? r.top : r.bottom, desc, nullptr);
		if (cmd <= 0) return;
		if (cmd == 1) {
			m_cfg.multipleFilters = !m_cfg.multipleFilters;
			if (!m_cfg.multipleFilters && m_cfg.filters.size() > 1) m_cfg.filters.resize(1);
		} else if (cmd == 2) {
			showPreferences(PrefsPage::Filters);
			return;
		} else if (cmd >= 100 && cmd - 100 < (int)filters.size()) {
			const auto& name = filters[cmd - 100].name;
			auto it = std::find(m_cfg.filters.begin(), m_cfg.filters.end(), name);
			if (it != m_cfg.filters.end()) m_cfg.filters.erase(it);
			else {
				if (!m_cfg.multipleFilters) m_cfg.filters.clear();
				m_cfg.filters.push_back(name);
			}
		}
		UpdateToolbarText();
		RebuildSource();
	}

	// The split button's own drop-down area stops a few pixels short of its right edge; a press
	// anywhere from the triangle's area (its width is the split size set when drawing) to the edge opens the menu.
	void CFacetBrowser::OnActionLButtonDown(UINT, CPoint pt) {
		CRect rc; m_btnAction.GetClientRect(rc);
		BUTTON_SPLITINFO si = {}; si.mask = BCSIF_SIZE;
		if (m_btnAction.SendMessage(BCM_GETSPLITINFO, 0, (LPARAM)&si) && si.size.cx > 0 && pt.x >= rc.right - si.size.cx) {
			m_btnAction.SetFocus();
			m_btnAction.SendMessage(BCM_SETDROPDOWNSTATE, TRUE);
			OnActionDropDown(nullptr);
			m_btnAction.SendMessage(BCM_SETDROPDOWNSTATE, FALSE);
			return;
		}
		SetMsgHandled(FALSE);
	}

	LRESULT CFacetBrowser::OnActionDropDown(LPNMHDR) {
		CRect r; m_btnAction.GetWindowRect(r);
		CMenu menu; menu.CreatePopupMenu();
		CMenuDescriptionMap desc(*this);
		for (uint32_t a = 0; a < (uint32_t)Action::Count; ++a) {
			menu.AppendMenu(MF_STRING, 1 + a, pfc::stringcvt::string_wide_from_utf8(actionName((Action)a)));
			desc.Set(1 + a, actionDescription((Action)a));
		}
		menu.CheckMenuRadioItem(1, (UINT)Action::Count, 1 + (UINT)m_cfg.action, MF_BYCOMMAND);
		enum { kSingleClick = 100, kMiddleNone = 200, kMiddleFirst = 201 };
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING | (m_cfg.actionOnSelect ? MF_CHECKED : 0), kSingleClick, L"Run on single click");
		desc.Set(kSingleClick, "Runs the action whenever the selection changes, not only on double-click or Enter. Does not apply to the new playlist actions or Play.");
		CMenu middle; middle.CreatePopupMenu();
		middle.AppendMenu(MF_STRING, kMiddleNone, L"Nothing");
		desc.Set(kMiddleNone, "A middle click does nothing; middle-drag scrolls the list.");
		middle.AppendMenu(MF_SEPARATOR);
		for (uint32_t a = 0; a < (uint32_t)Action::Count; ++a) {
			middle.AppendMenu(MF_STRING, kMiddleFirst + a, pfc::stringcvt::string_wide_from_utf8(actionName((Action)a)));
			desc.Set(kMiddleFirst + a, PFC_string_formatter() << "Middle-clicking an item: " << actionDescription((Action)a));
		}
		const UINT middleChecked = m_cfg.middleAction < 0 ? (UINT)kMiddleNone : (UINT)(kMiddleFirst + m_cfg.middleAction);
		middle.CheckMenuRadioItem(kMiddleNone, kMiddleFirst + (UINT)Action::Count - 1, middleChecked, MF_BYCOMMAND);
		menu.AppendMenu(MF_POPUP, (UINT_PTR)middle.Detach(), L"Middle click");
		int cmd = menu.TrackPopupMenuEx(TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON | TPM_RIGHTALIGN, r.right, m_cfg.toolbarBottom ? r.top : r.bottom, desc, nullptr);
		if (cmd == kSingleClick) m_cfg.actionOnSelect = !m_cfg.actionOnSelect;
		else if (cmd == kMiddleNone) m_cfg.middleAction = -1;
		else if (cmd >= kMiddleFirst && cmd < kMiddleFirst + (int)Action::Count) m_cfg.middleAction = cmd - kMiddleFirst;
		else if (cmd > 0 && cmd <= (int)Action::Count) { m_cfg.action = (Action)(cmd - 1); UpdateToolbarText(); }
		return 0;
	}

	void CFacetBrowser::OnHelpButton(UINT, int, CWindow) {
		ShellExecute(m_hWnd, L"open", kHelpUrl, nullptr, nullptr, SW_SHOWNORMAL);
	}

	pfc::string8 CFacetBrowser::SearchText() const {
		if (!m_search.m_hWnd) return "";
		CString s; m_search.GetWindowText(s);
		return pfc::stringcvt::string_utf8_from_wide(s).get_ptr();
	}

	void CFacetBrowser::FillSearchHistory() {
		CString cur; m_search.GetWindowText(cur);
		m_search.ResetContent();
		auto h = getSearchHistory();
		for (auto& s : h) m_search.AddString(pfc::stringcvt::string_wide_from_utf8(s));
		if (!h.empty()) m_search.AddString(L"Wipe history");
		m_search.SetWindowText(cur);
		Layout();   // the drop-down height follows the number of entries
	}

	void CFacetBrowser::OnSearchPick(UINT, int, CWindow) {
		int sel = m_search.GetCurSel();
		if (sel < 0) return;
		CString text; m_search.GetLBText(sel, text);
		if (sel == m_search.GetCount() - 1 && text == L"Wipe history") {
			wipeSearchHistory();
			PostMessage(WM_TIMER, 0, 0);   // no-op tick; refill after the combo closes
			m_search.SetWindowText(L"");
			FillSearchHistory();
			KillTimer(TIMER_SEARCH);
			RebuildSource();
			return;
		}
		m_search.SetWindowText(text);
		KillTimer(TIMER_SEARCH);
		RebuildSource();
	}

	void CFacetBrowser::OnSearchKeyDown(UINT ch, UINT, UINT) {
		if (ch == VK_ESCAPE) { ClearSearch(); return; }   // reset search
		if (ch == VK_RETURN) {
			KillTimer(TIMER_SEARCH);
			addSearchHistory(SearchText());
			FillSearchHistory();
			RebuildSource();
			return;
		}
		SetMsgHandled(FALSE);
	}

	void CFacetBrowser::OnSearchChar(UINT ch, UINT, UINT) {
		if (ch == VK_RETURN || ch == VK_ESCAPE) return;
		SetMsgHandled(FALSE);
	}

	void CFacetBrowser::ShowToolbarControls() {
		const bool on = ToolbarShown();
		const std::pair<CWindow, uint32_t> items[] = { { m_btnSource, TB_SOURCE }, { m_btnFilter, TB_FILTER }, { m_search, TB_SEARCH }, { m_btnAction, TB_ACTION }, { m_btnHelp, TB_HELP } };
		for (auto it : items) if (it.first.m_hWnd) it.first.ShowWindow(on && (m_cfg.toolbarItems & it.second) ? SW_SHOWNA : SW_HIDE);
	}

	void CFacetBrowser::ShowToolbarMenu(CPoint pt) {
		CMenu menu; menu.CreatePopupMenu();
		CMenuDescriptionMap desc(*this);
		menu.AppendMenu(MF_STRING | (m_cfg.showToolbar ? MF_CHECKED : 0), 1, L"Show toolbar");
		menu.AppendMenu(MF_STRING | (m_cfg.toolbarBottom ? MF_CHECKED : 0), 2, L"Bottom-dock toolbar");
		desc.Set(1, "Shows or hides the toolbar.");
		desc.Set(2, "Toggles between top and bottom docking of the toolbar.");
		menu.AppendMenu(MF_SEPARATOR);
		struct Item { uint32_t bit; const wchar_t* label; const char* what; };
		static const Item items[] = {
			{ TB_SOURCE, L"Source button", "the Source button (Library / Playlist / Automatic)" },
			{ TB_FILTER, L"Filter button", "the Filter button" },
			{ TB_SEARCH, L"Search box", "the search box" },
			{ TB_ACTION, L"Action button", "the action button" },
			{ TB_HELP, L"Help button", "the ? button (query syntax help)" },
		};
		int shown = 0;
		for (auto& it : items) if (m_cfg.toolbarItems & it.bit) ++shown;
		for (UINT k = 0; k < PFC_TABSIZE(items); ++k) {
			const bool on = (m_cfg.toolbarItems & items[k].bit) != 0;
			// the last item shown can't be hidden; hide the whole toolbar instead
			UINT flags = MF_STRING | (on ? MF_CHECKED : 0) | (!m_cfg.showToolbar || (on && shown == 1) ? MF_GRAYED : 0);
			menu.AppendMenu(flags, 10 + k, items[k].label);
			desc.Set(10 + k, PFC_string_formatter() << "Shows or hides " << items[k].what << ".");
		}
		int cmd = menu.TrackPopupMenuEx(TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, pt.x, pt.y, desc, nullptr);
		if (cmd == 1) m_cfg.showToolbar = !m_cfg.showToolbar;
		else if (cmd == 2) m_cfg.toolbarBottom = !m_cfg.toolbarBottom;
		else if (cmd >= 10 && cmd < 10 + (int)PFC_TABSIZE(items)) m_cfg.toolbarItems ^= items[cmd - 10].bit;
		else return;
		if ((m_cfg.toolbarItems & TB_ALL) == 0) m_cfg.toolbarItems = TB_ALL;
		ShowToolbarControls();
		Layout();
	}

	// ================================================================ data

	// Plain search_filter_manager::create() rejects time-dependent queries (DURING LAST ...) with
	// "System time operations not available in this context"; create_ex() accepts them.
	static bool isValidQuery(const char* q) {
		try { return search_filter_manager_v2::get()->create_ex(q, nullptr, search_filter_manager_v2::KFlagSuppressNotify).is_valid(); } catch (...) { return false; }
	}

	// The query a search box text stands for: the text itself when it is valid query syntax,
	// otherwise each word matched in the common fields. Empty if nothing usable.
	static pfc::string8 searchQuery(const char* text) {
		if (!text || !*text) return "";
		if (isValidQuery(text)) return text;
		pfc::string8 q, word;
		auto flush = [&] {
			if (word.is_empty()) return;
			pfc::string8 w;
			for (const char* c = word.c_str(); *c; ++c) if (*c != '"') w.add_byte(*c);
			if (!q.is_empty()) q << " AND ";
			q << "\"$meta_sep(artist,' ') $meta_sep(album artist,' ') %album% %title% $meta_sep(genre,' ') %path%\" HAS " << w;
			word.reset();
		};
		for (const char* c = text; *c; ++c) { if (*c == ' ') flush(); else word.add_byte(*c); }
		flush();
		return isValidQuery(q) ? q : pfc::string8();
	}

	// Time-dependent queries (DURING LAST ...) only work when created with create_ex() on the main
	// thread; changeNotify is called whenever their result changes (e.g. as time passes).
	static search_filter::ptr makeFilter(const char* text, completion_notify::ptr changeNotify) {
		pfc::string8 q = searchQuery(text);
		if (q.is_empty()) return nullptr;
		try { return search_filter_manager_v2::get()->create_ex(q, changeNotify, 0); } catch (...) {}
		return nullptr;
	}

	Source CFacetBrowser::EffectiveSource() const {
		if (m_cfg.source != Source::Automatic) return m_cfg.source;
		// Automatic: browse the active playlist, unless it is the selection playlist we fill ourselves
		auto pm = playlist_manager::get();
		size_t active = pm->get_active_playlist();
		if (active == pfc_infinite) return Source::Library;
		pfc::string8 name;
		pm->playlist_get_name(active, name);
		return pfc::stringEqualsI_utf8(name, getSelectionPlaylist()) ? Source::Library : Source::Playlist;
	}

	void CFacetBrowser::RebuildSource() {
		m_rebuildPosted = false;   // this is the rebuild it asked for
		FlushTypedSelection();
		const pfc::string8 search = SearchText();
		const bool searchChanged = search != m_builtSearch;
		m_builtSearch = search;
		// The selection playlist follows library changes, and search changes when a pane item is
		// selected, as long as it still holds exactly the tracks of that selection.
		LiveSync live;
		const bool libraryChanged = m_libraryChanged;
		if (m_libraryChanged) m_libraryChanged = false;
		if (libraryChanged || searchChanged) live = FindLiveSync();
		if (searchChanged && !libraryChanged) {
			bool anySel = false;
			for (auto& p : m_panes) anySel |= !p.selected.empty();
			if (!anySel) live.pane = SIZE_MAX;
		}
		metadb_handle_list tracks;
		const bool fromPlaylist = EffectiveSource() == Source::Playlist;
		m_sourcePlaylist = pfc_infinite;
		std::vector<size_t> positions;   // playlist source: each remaining track's position in the playlist
		if (fromPlaylist) {
			auto pm = playlist_manager::get();
			m_sourcePlaylist = pm->get_active_playlist();
			pm->activeplaylist_get_all_items(tracks);
			positions.resize(tracks.get_count());
			for (size_t k = 0; k < positions.size(); ++k) positions[k] = k;
		}
		else library_manager::get()->get_all_items(tracks);

		m_liveFilters.clear();
		std::weak_ptr<bool> alive = m_alive;
		auto notify = fb2k::makeCompletionNotify([this, alive](unsigned) { if (!alive.expired()) ScheduleRebuild(); });
		auto applyFilter = [&](const char* query) {
			if (!query || !*query || tracks.get_count() == 0) return;
			auto f = makeFilter(query, notify);
			if (f.is_empty()) return;
			m_liveFilters.push_back(f);
			pfc::array_t<bool> mask; mask.set_size(tracks.get_count());
			f->test_multi(tracks, mask.get_ptr());
			tracks.remove_mask(pfc::bit_array_not(pfc::bit_array_table(mask.get_ptr(), mask.get_size())));
			if (!positions.empty()) {
				size_t w = 0;
				for (size_t k = 0; k < positions.size(); ++k) if (mask[k]) positions[w++] = positions[k];
				positions.resize(w);
			}
		};
		auto defs = getFilters();
		for (auto& active : m_cfg.filters)
			for (auto& d : defs) if (d.name == active) applyFilter(d.query);
		applyFilter(SearchText());

		m_error.reset();
		std::vector<PaneSpec> specs;
		for (auto& p : m_panes) specs.push_back(p.spec);
		bool wantCreated = false;
		for (auto& pc : m_cfg.panes) wantCreated |= paneUsesStat(pc, Stat::FileCreated);
		m_modelHasCreated = wantCreated;
		m_sourcePositions = std::move(positions);
		m_modelCustoms = getCustomStats();
		if (!m_model.build(tracks, specs, wantCreated, m_modelCustoms, m_error)) {
			for (size_t i = 0; i < m_panes.size(); ++i) { m_panes[i].items.clear(); m_panes[i].input.clear(); m_panes[i].output.clear(); RefreshPaneUI(i); }
			Invalidate();
			return;
		}
		if (EffectiveSource() == Source::Library && !library_manager::get()->is_library_enabled())
			m_error = "The Media Library is not configured. Add your music folders in File > Preferences > Media Library.";
		const bool restoring = m_restore.active;
		const bool ready = restoring && SourceReady();   // asked before building on what may be a partial library
		if (restoring) for (size_t i = 0; i < m_panes.size() && i < m_restore.selected.size(); ++i) m_panes[i].selected = m_restore.selected[i];
		Cascade(0);
		if (restoring) ApplyRestore(ready);
		else if (searchChanged) ScrollSelectionToTop();
		if (live.pane != SIZE_MAX) ApplyLiveSync(live);
	}

	// After a search change the panes are rebuilt from a different track set, so a kept selection
	// can sit far from the top. Put it on the top row, as Facets does when the search is cleared.
	void CFacetBrowser::ScrollSelectionToTop() {
		for (size_t i = 0; i < m_panes.size(); ++i) {
			auto& p = m_panes[i];
			if (p.selected.empty()) continue;
			const size_t base = m_cfg.panes[i].summary ? 1 : 0;
			for (size_t r = 0; r < p.items.size(); ++r) {
				const auto& key = m_model.valueKey(i, p.items[r].valueId);
				bool hit = false;
				for (auto& s : p.selected) if (s == key) { hit = true; break; }
				if (hit) { ScrollToRow(i, r + base); break; }
			}
		}
	}

	static std::vector<const metadb_handle*> handleSet(metadb_handle_list_cref list) {
		std::vector<const metadb_handle*> v(list.get_count());
		for (size_t k = 0; k < v.size(); ++k) v[k] = list[k].get_ptr();
		std::sort(v.begin(), v.end());
		return v;
	}

	// Facets fills its selection playlist again when the library or the search changes, but only for
	// the single-click selection action; double-click sends stay as they are. Here: "Run on single click"
	// with one of the "Send to selection playlist" actions, Library source. The playlist must still hold
	// exactly the tracks of one pane's selection (in any order), so a playlist the user edited, or one
	// another action filled, is left alone. This also picks up the playlist after a restart, with no click.
	CFacetBrowser::LiveSync CFacetBrowser::FindLiveSync() const {
		LiveSync live;
		if (!m_cfg.actionOnSelect || (m_cfg.action != Action::SendToSelection && m_cfg.action != Action::SendToSelectionKeepPlaying)) return live;
		if (EffectiveSource() != Source::Library || m_panes.empty() || m_model.trackCount() == 0) return live;
		auto pm = playlist_manager::get();
		const size_t idx = pm->find_playlist(getSelectionPlaylist());
		if (idx == pfc_infinite) return live;
		const size_t count = pm->playlist_get_item_count(idx);
		if (count == 0) return live;
		metadb_handle_list items;
		pm->playlist_get_all_items(idx, items);
		const auto want = handleSet(items);
		// the deepest pane first: with "All" in the later panes they hold the same tracks as the clicked one
		for (size_t i = m_panes.size(); i-- > 0;) {
			if (m_panes[i].output.size() != count) continue;
			if (handleSet(PaneTracks(i)) != want) continue;
			live.pane = i;
			live.playlist = idx;
			for (size_t k = 0; k <= i; ++k) live.hadSelection.push_back(m_panes[k].selected.empty() ? 0 : 1);
			break;
		}
		return live;
	}

	// Only what changed: tracks no longer in the selection are removed, new ones are added, and the
	// order is put right where it changed (a tag edit can move a track). The playing track, the playlist's
	// selection and its scroll position stay as they are.
	void CFacetBrowser::ApplyLiveSync(const LiveSync& live) {
		if (live.pane >= m_panes.size()) return;
		auto pm = playlist_manager::get();
		const size_t idx = live.playlist;
		if (idx >= pm->get_playlist_count()) return;
		if (pm->playlist_lock_is_present(idx) && (pm->playlist_lock_get_filter_mask(idx) & (playlist_lock::filter_add | playlist_lock::filter_remove | playlist_lock::filter_reorder))) return;
		// The selected value is gone from the library (its last track was deleted or retagged): the pane
		// falls back to "All", but the selection matches nothing now, so the playlist empties, as in Facets.
		bool lost = false;
		for (size_t k = 0; k < live.hadSelection.size() && k < m_panes.size(); ++k)
			lost |= live.hadSelection[k] && m_panes[k].selected.empty();
		metadb_handle_list desired;
		if (!lost) desired = PaneTracks(live.pane);
		SortTracks(desired);
		std::unordered_set<const metadb_handle*> desiredSet;
		desiredSet.reserve(desired.get_count());
		for (size_t k = 0; k < desired.get_count(); ++k) desiredSet.insert(desired[k].get_ptr());

		auto toggle = pfc::autoToggle(m_sending, true);
		metadb_handle_list items;
		pm->playlist_get_all_items(idx, items);
		pfc::bit_array_bittable gone(items.get_count());
		bool anyGone = false;
		std::unordered_set<const metadb_handle*> kept;
		for (size_t k = 0; k < items.get_count(); ++k) {
			if (desiredSet.count(items[k].get_ptr())) kept.insert(items[k].get_ptr());
			else { gone.set(k, true); anyGone = true; }
		}
		if (anyGone) pm->playlist_remove_items(idx, gone);
		metadb_handle_list added;
		for (size_t k = 0; k < desired.get_count(); ++k) if (!kept.count(desired[k].get_ptr())) added.add_item(desired[k]);
		if (added.get_count() > 0) pm->playlist_add_items(idx, added, pfc::bit_array_false());

		// now the playlist holds the desired tracks; put them in the pane's order if they aren't
		pm->playlist_get_all_items(idx, items);
		if (items.get_count() != desired.get_count()) return;
		std::unordered_map<const metadb_handle*, size_t> at;
		at.reserve(items.get_count());
		for (size_t k = 0; k < items.get_count(); ++k) at.emplace(items[k].get_ptr(), k);
		std::vector<size_t> order(desired.get_count());
		bool same = true;
		for (size_t k = 0; k < order.size(); ++k) {
			auto it = at.find(desired[k].get_ptr());
			if (it == at.end()) return;
			order[k] = it->second;
			same &= order[k] == k;
		}
		if (!same) pm->playlist_reorder_items(idx, order.data(), order.size());
	}

	void CFacetBrowser::Cascade(size_t from, bool regroupFirst) {
		// 1. In order: each pane's tracks (the previous pane's output), the selection that still
		//    exists in them, and the tracks it passes on. Cheap, and all that panes depend on.
		std::vector<size_t> regrouped;
		for (size_t i = from; i < m_panes.size(); ++i) {
			auto& p = m_panes[i];
			const auto& pc = m_cfg.panes[i];
			const bool regroup = !(i == from && !regroupFirst);
			if (regroup) {
				p.input = (i == 0) ? m_model.allTracks() : m_panes[i - 1].output;
				regrouped.push_back(i);
			}
			std::vector<uint32_t> ids;
			std::vector<pfc::string8> keep;
			if (!p.selected.empty()) {
				std::vector<char> present;
				if (regroup) present = m_model.presentValues(i, p.input);
				for (auto& key : p.selected) {
					uint32_t id;
					if (!m_model.findValue(i, key, id)) continue;
					bool there = false;
					if (regroup) there = id < present.size() && present[id];
					else for (auto& it : p.items) if (it.valueId == id) { there = true; break; }
					if (there) { ids.push_back(id); keep.push_back(key); }
				}
			}
			p.selected = keep;
			p.output = ids.empty() ? p.input : m_model.filter(i, p.input, ids, pc.andLogic);
		}
		// 2. The expensive part, grouping, statistics and sorting, is independent per pane: run the
		//    panes in parallel (it only reads the model).
		for (size_t i : regrouped) m_model.setSortPattern(i, SortPatternOf(m_cfg.panes[i]));   // formats the tracks only when it changed
		auto work = [this](size_t i) {
			auto& p = m_panes[i];
			const auto& pc = m_cfg.panes[i];
			p.items = m_model.group(i, p.input);
			p.total = m_model.totals(i, p.input);
			// subitems of a pane depend on the next pane's values, which only change with regrouping
			const bool wantSub = paneUsesStat(pc, Stat::Subitems);
			if (wantSub) m_model.computeSubitems(i, p.input, p.items);
			m_model.sortItems(i, p.items, pc.sortColumn, pc.stats, pc.sortDescending, pc.sortStat, pc.sortsByPattern());
			if (wantSub) p.total.subitems = 0;
			CountDistinct(i);
		};
		if (!regrouped.empty()) {
			std::vector<std::thread> threads;
			for (size_t k = 1; k < regrouped.size(); ++k) threads.emplace_back(work, regrouped[k]);
			work(regrouped[0]);
			for (auto& t : threads) t.join();
		}
		// 3. Windows are only touched from this (the UI) thread.
		for (size_t i : regrouped) RefreshPaneUI(i);
	}

	size_t CFacetBrowser::RowCount(size_t pane) const {
		if (pane >= m_panes.size()) return 0;
		return m_panes[pane].items.size() + (m_cfg.panes[pane].summary ? 1 : 0);
	}

	bool CFacetBrowser::IsSummaryRow(size_t pane, size_t row) const {
		return pane < m_panes.size() && m_cfg.panes[pane].summary && row == 0;
	}

	const FacetItem* CFacetBrowser::RowItem(size_t pane, size_t row) const {
		if (pane >= m_panes.size()) return nullptr;
		const auto& p = m_panes[pane];
		if (m_cfg.panes[pane].summary) { if (row == 0) return nullptr; row--; }
		return row < p.items.size() ? &p.items[row] : nullptr;
	}

	void CFacetBrowser::RefreshPaneUI(size_t i) {
		auto& p = m_panes[i];
		auto toggle = pfc::autoToggle(m_updating, true);
		const size_t count = RowCount(i);
		const size_t base = m_cfg.panes[i].summary ? 1 : 0;
		std::vector<size_t> rows;
		if (p.selected.empty()) { if (base) rows.push_back(0); }
		else {
			for (size_t r = 0; r < p.items.size(); ++r) {
				const auto& key = m_model.valueKey(i, p.items[r].valueId);
				for (auto& s : p.selected) if (s == key) { rows.push_back(r + base); break; }
			}
		}
		if (p.list) {
			p.list->ReloadData();
			FitKeyColumns(i);
			pfc::bit_array_bittable mask(count);
			for (size_t r : rows) mask.set(r, true);
			p.list->SetSelection(pfc::bit_array_true(), mask);
			if (!rows.empty()) p.list->SetFocusItem(rows.front());
		}
		if (p.grid) {
			p.grid->Reload();
			p.grid->SetSelection(rows);
		}
	}

	void CFacetBrowser::ReadSelectionFromUI(size_t i) {
		auto& p = m_panes[i];
		const size_t base = m_cfg.panes[i].summary ? 1 : 0;
		std::vector<size_t> rows;
		if (p.list) {
			const size_t count = p.list->GetItemCount();
			for (size_t r = 0; r < count; ++r) if (p.list->IsItemSelected(r)) rows.push_back(r);
		} else if (p.grid) rows = p.grid->GetSelection();
		const bool hadAll = p.selected.empty();
		const bool allSelected = base && std::find(rows.begin(), rows.end(), (size_t)0) != rows.end();
		std::vector<pfc::string8> keys;
		for (size_t r : rows) if (r >= base && r - base < p.items.size()) keys.push_back(m_model.valueKey(i, p.items[r - base].valueId));
		// "All" and specific items are mutually exclusive; whichever was picked last wins
		if (allSelected && (!hadAll || keys.empty())) keys.clear();
		p.selected = keys;
		if (allSelected && rows.size() > 1) {
			auto toggle = pfc::autoToggle(m_updating, true);
			std::vector<size_t> want;
			if (keys.empty()) want.push_back(0);
			else for (size_t r = 0; r < p.items.size(); ++r) {
				const auto& k = m_model.valueKey(i, p.items[r].valueId);
				for (auto& s : keys) if (s == k) { want.push_back(r + base); break; }
			}
			if (p.list) {
				pfc::bit_array_bittable mask(RowCount(i));
				for (size_t r : want) mask.set(r, true);
				p.list->SetSelection(pfc::bit_array_true(), mask);
			}
			if (p.grid) p.grid->SetSelection(want);
		}
	}

	// Where playback starts among n tracks from index first: the first of them, or with a Random or
	// Shuffle playback order a random one, as in Facets (foobar2000 itself only shuffles what comes next).
	static bool randomStart() {
		auto pm = playlist_manager::get();
		const size_t order = pm->playback_order_get_active();
		const char* name = order < pm->playback_order_get_count() ? pm->playback_order_get_name(order) : nullptr;
		return name && (strncmp(name, "Shuffle", 7) == 0 || strcmp(name, "Random") == 0);
	}
	static size_t startItem(size_t first, size_t n) {
		if (n < 2 || !randomStart()) return first;
		static std::mt19937 rng{ std::random_device{}() };
		return first + std::uniform_int_distribution<size_t>(0, n - 1)(rng);
	}

	static bool actionRunsOnSelect(Action a) {
		// creating a playlist on every click would flood the playlist tabs; Play on every click
		// would restart playback while browsing
		return a != Action::SendToNew && a != Action::SendToNewAutoplaylist && a != Action::Play;
	}

	void CFacetBrowser::OnPaneSelectionChanged(size_t i) {
		if (m_updating || i >= m_panes.size()) return;
		if (m_typedPane == i) { m_typedPane = SIZE_MAX; KillTimer(TIMER_TYPED_SELECTION); }   // applied now
		else FlushTypedSelection();
		m_restore.active = false;   // the user's own selection wins over last session's
		m_lastPane = i;
		ReadSelectionFromUI(i);
		Cascade(i, false);
		if (i + 1 < m_panes.size()) Cascade(i + 1);
		PublishSelection(i);
		SyncPlaylistSelection(i);
		if (m_cfg.actionOnSelect && actionRunsOnSelect(m_cfg.action)) {
			// short delay: arrow-key and drag selections settle before the playlist is filled
			m_selectActionPane = i;
			m_selectActionPending = true;
			SetTimer(TIMER_SELECT_ACTION, 150);
		}
	}

	// Playlist source: the browsed playlist's selection follows the pane's selection, and the
	// first selected track is scrolled into view. Nothing picked in this pane or the ones before
	// it ("All") clears the playlist selection.
	void CFacetBrowser::SyncPlaylistSelection(size_t i) {
		if (m_sourcePlaylist == pfc_infinite || i >= m_panes.size() || EffectiveSource() != Source::Playlist) return;
		auto pm = playlist_manager::get();
		const size_t pl = m_sourcePlaylist;
		if (pm->get_active_playlist() != pl) return;
		const size_t count = pm->playlist_get_item_count(pl);
		bool picked = false;
		for (size_t k = 0; k <= i; ++k) picked |= !m_panes[k].selected.empty();
		pfc::bit_array_bittable mask(count);
		size_t first = SIZE_MAX;
		if (picked) {
			for (uint32_t t : m_panes[i].output) {
				const size_t pos = t < m_sourcePositions.size() ? m_sourcePositions[t] : SIZE_MAX;
				// the playlist changed since the model was built (a rebuild is on its way): leave it alone
				if (pos >= count || pm->playlist_get_item_handle(pl, pos) != m_model.track(t)) return;
				mask.set(pos, true);
				first = std::min(first, pos);
			}
		}
		pm->playlist_set_selection(pl, pfc::bit_array_true(), mask);
		if (first != SIZE_MAX) {
			pm->playlist_set_focus_item(pl, first);
			pm->playlist_ensure_visible(pl, first);
		}
	}

	void CFacetBrowser::OnPaneFocus(size_t i, bool got) {
		if (got) {
			m_focusPane = i;
			if (m_selHolder.is_empty()) m_selHolder = ui_selection_manager::get()->acquire();
			PublishSelection(i);
		} else if (m_focusPane == i) {
			// the SDK asks selection holders to let go when their window loses the focus
			m_focusPane = SIZE_MAX;
			m_selHolder.release();
		}
	}

	void CFacetBrowser::PublishSelection(size_t i) {
		if (m_selHolder.is_empty() || i != m_focusPane || i >= m_panes.size()) return;
		metadb_handle_list tracks = PaneTracks(i);
		SortTracks(tracks);
		m_selHolder->set_selection(tracks);
	}

	void CFacetBrowser::OnHeaderClick(size_t pane, size_t col) {
		if (pane >= m_panes.size()) return;
		auto& pc = m_cfg.panes[pane];
		if (sortIndicatorColumn(pc, m_panes[pane].spec.columns.size()) == (int)col) pc.sortDescending = !pc.sortDescending;
		else pc.sortDescending = false;
		pc.sortColumn = (int32_t)col;
		pc.sortStat = -1;
		pc.clearSortPattern();
		m_model.sortItems(pane, m_panes[pane].items, pc.sortColumn, pc.stats, pc.sortDescending, pc.sortStat);
		UpdateColumns(pane);
		Layout();
		RefreshPaneUI(pane);
	}

	metadb_handle_list CFacetBrowser::PaneTracks(size_t i) const {
		if (i >= m_panes.size()) return metadb_handle_list();
		return m_model.handles(m_panes[i].output);
	}

	size_t CFacetBrowser::PaneIndex(const void* ctx) const {
		for (size_t i = 0; i < m_panes.size(); ++i) if (m_panes[i].list.get() == ctx) return i;
		return SIZE_MAX;
	}

	size_t CFacetBrowser::PaneIndexFromWnd(HWND wnd) const {
		for (size_t i = 0; i < m_panes.size(); ++i) {
			HWND w = m_panes[i].wnd();
			if (w && (w == wnd || ::IsChild(w, wnd))) return i;
		}
		return SIZE_MAX;
	}

	// ================================================================ cells

	// "All (N <column name>s)". Like Facets, every key column has its own label, counting the distinct
	// values in that column (two titles can share one sorting key, so the counts can differ).
	pfc::string8 CFacetBrowser::SummaryLabel(size_t i, size_t col) const {
		const auto& p = m_panes[i];
		pfc::string8 noun = col < p.spec.columns.size() ? p.spec.columns[col].name : pfc::string8("item");
		const size_t n = col < p.distinct.size() ? p.distinct[col] : p.items.size();
		pfc::string8 lower;
		for (const char* c = noun.c_str(); *c; ++c) lower.add_byte((char)tolower((unsigned char)*c));
		const bool plural = n != 1 && !(lower.length() > 0 && lower[lower.length() - 1] == 's');   // "letters", not "letterss"
		return PFC_string_formatter() << "All (" << n << " " << lower << (plural ? "s" : "") << ")";
	}

	void CFacetBrowser::CountDistinct(size_t i) {
		auto& p = m_panes[i];
		p.distinct.clear();
		const size_t keys = p.spec.columns.size();
		if (keys < 2) return;   // one column: the number of rows
		p.distinct.resize(keys);
		std::unordered_set<std::string_view> seen;
		seen.reserve(p.items.size());
		for (size_t c = 0; c < keys; ++c) {
			seen.clear();
			for (auto& it : p.items) {
				const auto& parts = m_model.valueParts(i, it.valueId);
				seen.insert(c < parts.size() ? std::string_view(parts[c].c_str(), parts[c].length()) : std::string_view());
			}
			p.distinct[c] = seen.size();
		}
	}


	pfc::string8 CFacetBrowser::CellText(size_t i, size_t row, size_t col) const {
		const auto& p = m_panes[i];
		const auto& pc = m_cfg.panes[i];
		const size_t keys = p.spec.columns.size();
		const bool summary = IsSummaryRow(i, row);
		const FacetItem* it = summary ? &p.total : RowItem(i, row);
		if (!it) return "";
		if (col < keys) {
			if (summary) return SummaryLabel(i, col);
			const auto& parts = m_model.valueParts(i, it->valueId);
			return col < parts.size() ? parts[col] : pfc::string8();
		}
		size_t s = col - keys;
		if (s >= pc.stats.size()) return "";
		const Stat st = (Stat)pc.stats[s];
		if (summary && (st == Stat::Index || st == Stat::Subitems)) return "";
		const size_t index = summary ? 0 : row + (pc.summary ? 0 : 1);
		return m_model.statText(st, *it, index);
	}

	pfc::string8 CFacetBrowser::MarkupText(size_t i, size_t row, size_t col, bool& markers, bool& brackets) {
		markers = brackets = false;
		if (i >= m_panes.size()) return "";
		const auto& spec = m_panes[i].spec;
		if (col < spec.columns.size()) {
			// values (and the "All (...)" label) are shown with the text in brackets dimmed, as in Facets
			pfc::string8 t = CellText(i, row, col);
			markers = spec.columns[col].markers && hasMarkup(t);
			brackets = hasBracket(t);
			return markers || brackets ? t : pfc::string8();
		}
		markers = true;
		return StyledStat(i, row, col);
	}

	pfc::string8 CFacetBrowser::StyledStat(size_t i, size_t row, size_t col) {
		if (m_statStyle.is_empty() || i >= m_panes.size()) return "";
		const size_t keys = m_panes[i].spec.columns.size();
		if (col < keys || col - keys >= m_cfg.panes[i].stats.size()) return "";
		const pfc::string8 value = CellText(i, row, col);
		if (value.is_empty()) return "";
		const pfc::string8 label = statLabel(m_cfg.panes[i].stats[col - keys]);
		std::string key(label.c_str()); key += '\x01'; key += value.c_str();
		auto it = m_statStyleCache.find(key);
		if (it == m_statStyleCache.end()) {
			if (m_statStyleCache.size() > 50000) m_statStyleCache.clear();
			file_info_impl info;
			info.meta_set("value", value);
			info.meta_set("statistic", label);
			pfc::string8 out;
			m_statStyle->run_simple(make_playable_location("", 0), &info, out);
			it = m_statStyleCache.emplace(key, out == value ? std::string() : std::string(out.c_str())).first;
		}
		return pfc::string8(it->second.c_str());
	}

	void CFacetBrowser::LoadStatStyle() {
		m_statStyleCache.clear();
		m_statStyle.release();
		const pfc::string8 style = getStatStyle();
		if (!style.is_empty() && !titleformat_compiler::get()->compile(m_statStyle, style)) m_statStyle.release();
		for (auto& p : m_panes) if (p.list && p.list->m_hWnd) p.list->Invalidate();
	}

	std::vector<pfc::string8> CFacetBrowser::ArtLines(size_t pane, size_t row) {
		std::vector<pfc::string8> lines;
		if (pane >= m_panes.size()) return lines;
		const size_t total = m_panes[pane].spec.columns.size() + m_cfg.panes[pane].stats.size();
		const auto& spec = m_panes[pane].spec;
		for (size_t c = 0; c < total; ++c) {
			pfc::string8 t = CellText(pane, row, c);
			lines.push_back(c < spec.columns.size() && spec.columns[c].markers ? stripMarkers(t) : t);
		}
		return lines;
	}

	metadb_handle_ptr CFacetBrowser::ArtTrack(size_t pane, size_t row) {
		const FacetItem* it = RowItem(pane, row);
		if (!it) return nullptr;
		return m_model.track(it->firstTrack);
	}

	// ================================================================ list source

	size_t CFacetBrowser::listGetItemCount(ctx_t ctx) { return RowCount(PaneIndex(ctx)); }

	pfc::string8 CFacetBrowser::listGetSubItemText(ctx_t ctx, size_t item, size_t sub) {
		size_t i = PaneIndex(ctx);
		if (i >= m_panes.size()) return "";
		pfc::string8 t = CellText(i, item, sub);
		if (sub < m_panes[i].spec.columns.size() && m_panes[i].spec.columns[sub].markers) t = stripMarkers(t);
		return t;
	}

	void CFacetBrowser::listSelChanged(ctx_t ctx) {
		const size_t i = PaneIndex(ctx);
		if (!m_updating && i < m_panes.size() && m_panes[i].list && m_panes[i].list->IsTypeFinding()) { OnPaneTypedSelection(i); return; }
		OnPaneSelectionChanged(i);
	}

	// Type-to-find changed a pane's selection: the other panes follow once the typing pauses, so they
	// don't hold up the next key.
	void CFacetBrowser::OnPaneTypedSelection(size_t i) {
		if (m_updating || i >= m_panes.size()) return;
		if (m_typedPane != i) FlushTypedSelection();
		m_typedPane = i;
		SetTimer(TIMER_TYPED_SELECTION, 400);
	}

	void CFacetBrowser::FlushTypedSelection() {
		if (m_typedPane == SIZE_MAX) return;
		const size_t i = m_typedPane;
		m_typedPane = SIZE_MAX;
		KillTimer(TIMER_TYPED_SELECTION);
		OnPaneSelectionChanged(i);
	}

	void CFacetBrowser::listItemAction(ctx_t ctx, size_t) {
		size_t i = PaneIndex(ctx);
		if (i < m_panes.size()) RunItemAction(i);
	}

	void CFacetBrowser::listColumnHeaderClick(ctx_t ctx, size_t sub) { OnHeaderClick(PaneIndex(ctx), sub); }

	pfc::com_ptr_t<IDataObject> CFacetBrowser::listMakeDataObject(ctx_t ctx) {
		return PaneDataObject(PaneIndex(ctx));
	}

	pfc::com_ptr_t<IDataObject> CFacetBrowser::ArtDataObject(size_t i) {
		// Dragging a cover is not a single click on it: with "Run on single click" the action would
		// otherwise switch playlists in the middle of the drag.
		if (m_selectActionPending && m_selectActionPane == i) {
			KillTimer(TIMER_SELECT_ACTION);
			m_selectActionPending = false;
		}
		return PaneDataObject(i);
	}

	pfc::com_ptr_t<IDataObject> CFacetBrowser::PaneDataObject(size_t i) {
		FlushTypedSelection();
		if (i >= m_panes.size()) return nullptr;
		auto tracks = PaneTracks(i);
		SortTracks(tracks);
		return playlist_incoming_item_filter::get()->create_dataobject_ex(tracks);
	}

	// ================================================================ menus

	namespace {
		// Header menu > Sort by > Sort by...: asks for a title formatting pattern, like the playlist's Sort by dialog.
		class CSortByDialog : public CDialogImpl<CSortByDialog> {
		public:
			enum { IDD = IDD_SORT_BY };
			explicit CSortByDialog(const char* pattern) : m_pattern(pattern) {}
			pfc::string8 m_pattern;
			BEGIN_MSG_MAP_EX(CSortByDialog)
				MSG_WM_INITDIALOG(OnInitDialog)
				COMMAND_ID_HANDLER_EX(IDOK, OnClose)
				COMMAND_ID_HANDLER_EX(IDCANCEL, OnClose)
			END_MSG_MAP()
		private:
			BOOL OnInitDialog(CWindow, LPARAM) {
				m_dark.AddDialogWithControls(*this);
				CWindow edit = GetDlgItem(IDC_SORT_PATTERN);
				pfc::setWindowText(edit, m_pattern);
				edit.SendMessage(EM_SETSEL, 0, -1);
				edit.SetFocus();
				return FALSE;   // focus set
			}
			void OnClose(UINT, int id, CWindow) {
				if (id == IDOK) {
					m_pattern = pfc::getWindowText(GetDlgItem(IDC_SORT_PATTERN));
					pfc::string8 trimmed = m_pattern; trimmed.skip_trailing_char(' ');
					titleformat_object::ptr script;
					if (!trimmed.is_empty() && !titleformat_compiler::get()->compile(script, expandMultiValue(trimmed))) {
						popup_message::g_show(PFC_string_formatter() << "This pattern has an error: " << trimmed, "Sort by", popup_message::icon_error);
						return;
					}
					m_pattern = trimmed;
				}
				EndDialog(id);
			}
			fb2k::CDarkModeHooks m_dark;
		};
	}

	// false when cancelled; an empty pattern means "no pattern"
	static bool askSortPattern(HWND parent, pfc::string8& pattern) {
		CSortByDialog dlg(pattern);
		if (dlg.DoModal(parent) != IDOK) return false;
		pattern = dlg.m_pattern;
		return true;
	}

	enum {
		CMD_ACTION = 1,                 // + Action
		CMD_LOGIC_OR = 20, CMD_LOGIC_AND,
		CMD_SHOW_PLAYING = 25,
		CMD_PANE_INSERT = 30, CMD_PANE_APPEND, CMD_PANE_REMOVE, CMD_PANE_CUT, CMD_PANE_COPY, CMD_PANE_PASTE,
		CMD_SHOW_TOOLBAR = 40, CMD_TOOLBAR_BOTTOM,
		CMD_COL_MULTI = 50, CMD_COL_PREFS, CMD_COL_RESET_WIDTHS, CMD_STAT_PREFS,
		CMD_DISPLAY = 60,               // + Display
		CMD_SUMMARY = 70,
		CMD_ART = 80,                   // + ArtType
		CMD_ART_LARGER = 90, CMD_ART_SMALLER, CMD_ART_RESET,
		CMD_COLUMN = 100,               // + column index (Folder last)
		CMD_STAT = 300,                 // + Stat
		CMD_SORT_COL = 400,             // + key column index
		CMD_SORT_STAT = 450,            // + Stat
		CMD_SORT_ASC = 500, CMD_SORT_DESC, CMD_SORT_PATTERN,
		CMD_SORT_OTHER = 320,           // + global column index (columns not in the pane)
		CMD_CSTAT = 600,                // + custom statistic index
		CMD_SORT_CSTAT = 800,           // + custom statistic index
		CMD_CONTEXT = 1000,
	};

	static const size_t kMaxSortOther = 80;   // columns listed under Sort by that aren't in the pane

	// The pattern a pane sorts by when it sorts by another column or a "Sort by..." pattern; "" otherwise.
	pfc::string8 CFacetBrowser::SortPatternOf(const PaneConfig& pc) {
		if (!pc.sortKey.is_empty()) { ColumnDef def; return findColumn(pc.sortKey, def) ? def.pattern : pfc::string8(); }
		return pc.sortPattern;
	}

	void CFacetBrowser::BuildHeaderMenu(size_t i, CMenu& menu, CMenuDescriptionHybrid& desc) {
		const auto& pc = m_cfg.panes[i];
		auto has = [&](const pfc::string8& key) { return std::find(pc.columns.begin(), pc.columns.end(), key) != pc.columns.end(); };
		auto cols = getColumns();

		CMenu mCols; mCols.CreatePopupMenu();
		for (size_t c = 0; c <= cols.size(); ++c) {
			const char* name = c < cols.size() ? cols[c].name.c_str() : kFolderColumn;
			const pfc::string8 key = c < cols.size() ? columnKey(cols, c) : pfc::string8(kFolderColumn);   // same-named columns stay apart
			mCols.AppendMenu(MF_STRING, CMD_COLUMN + (UINT)c, pfc::stringcvt::string_wide_from_utf8(name));
			if (has(key)) {
				if (pc.multiColumns) mCols.CheckMenuItem(CMD_COLUMN + (UINT)c, MF_CHECKED);
				else mCols.CheckMenuRadioItem(CMD_COLUMN + (UINT)c, CMD_COLUMN + (UINT)c, CMD_COLUMN + (UINT)c, MF_BYCOMMAND);
			}
			desc.Set(CMD_COLUMN + (UINT)c, PFC_string_formatter() << "Toggles \"" << name << "\" column.");
		}
		mCols.AppendMenu(MF_SEPARATOR);
		mCols.AppendMenu(MF_STRING | (pc.multiColumns ? MF_CHECKED : 0), CMD_COL_MULTI, L"Multiple columns");
		desc.Set(CMD_COL_MULTI, "Toggles multiple columns: when on, choosing a column adds or removes it instead of replacing the pane's column.");
		mCols.AppendMenu(MF_STRING | (pc.widths.empty() ? MF_GRAYED : 0), CMD_COL_RESET_WIDTHS, L"Reset column widths");
		desc.Set(CMD_COL_RESET_WIDTHS, "Forgets the column widths set in this pane; the columns share the width again.");
		mCols.AppendMenu(MF_SEPARATOR);
		mCols.AppendMenu(MF_STRING, CMD_COL_PREFS, L"Preferences");
		desc.Set(CMD_COL_PREFS, "Displays column preferences.");

		const auto customs = getCustomStats();
		CMenu mStats; mStats.CreatePopupMenu();
		for (uint32_t s : statMenuOrder()) {
			bool on = std::find(pc.stats.begin(), pc.stats.end(), s) != pc.stats.end();
			mStats.AppendMenu(MF_STRING | (on ? MF_CHECKED : 0), CMD_STAT + s, pfc::stringcvt::string_wide_from_utf8(statName((Stat)s)));
			desc.Set(CMD_STAT + s, statDescription((Stat)s));
		}
		if (!customs.empty()) mStats.AppendMenu(MF_SEPARATOR);
		for (size_t k = 0; k < customs.size(); ++k) {
			const uint32_t id = kCustomStatBase + (uint32_t)k;
			bool on = std::find(pc.stats.begin(), pc.stats.end(), id) != pc.stats.end();
			mStats.AppendMenu(MF_STRING | (on ? MF_CHECKED : 0), CMD_CSTAT + (UINT)k, pfc::stringcvt::string_wide_from_utf8(customs[k].name));
			desc.Set(CMD_CSTAT + (UINT)k, PFC_string_formatter() << "Custom statistic: " << combineName(customs[k].combine) << " of " << customs[k].pattern);
		}
		mStats.AppendMenu(MF_SEPARATOR);
		mStats.AppendMenu(MF_STRING, CMD_STAT_PREFS, L"Preferences");
		desc.Set(CMD_STAT_PREFS, "Defines custom statistics.");

		// Sort by: any key column or any statistic, displayed or not
		CMenu mSort; mSort.CreatePopupMenu();
		{
			const size_t keys = pc.columns.size();
			UINT current = 0;
			for (size_t c = 0; c < keys; ++c) {
				const pfc::string8 name = columnKeyName(pc.columns[c]);
				mSort.AppendMenu(MF_STRING, CMD_SORT_COL + (UINT)c, pfc::stringcvt::string_wide_from_utf8(name));
				desc.Set(CMD_SORT_COL + (UINT)c, PFC_string_formatter() << "Sorts this pane by \"" << name << "\".");
			}
			// the other defined columns, so a pane can be sorted by a column it doesn't show
			bool others = false;
			for (size_t c = 0; c < cols.size() && c < kMaxSortOther; ++c) {
				const pfc::string8 key = columnKey(cols, c);
				if (has(key)) continue;
				if (!others) { mSort.AppendMenu(MF_SEPARATOR); others = true; }
				mSort.AppendMenu(MF_STRING, CMD_SORT_OTHER + (UINT)c, pfc::stringcvt::string_wide_from_utf8(cols[c].name));
				desc.Set(CMD_SORT_OTHER + (UINT)c, PFC_string_formatter() << "Sorts this pane by the \"" << cols[c].name << "\" column (" << cols[c].pattern << "), without showing it.");
				if (pc.sortKey == key) current = CMD_SORT_OTHER + (UINT)c;
			}
			auto statCmd = [](uint32_t s) { return isCustomStat(s) ? CMD_SORT_CSTAT + (UINT)(s - kCustomStatBase) : CMD_SORT_STAT + (UINT)s; };
			if (pc.sortsByPattern()) { if (pc.sortKey.is_empty()) current = CMD_SORT_PATTERN; }
			else if (pc.sortStat >= 0) current = statCmd((uint32_t)pc.sortStat);
			else if (pc.sortColumn >= 0 && pc.sortColumn < (int)keys) current = CMD_SORT_COL + (UINT)pc.sortColumn;
			else if (pc.sortColumn >= (int)keys && pc.sortColumn - keys < pc.stats.size()) current = statCmd(pc.stats[pc.sortColumn - keys]);
			mSort.AppendMenu(MF_SEPARATOR);
			for (uint32_t s : statMenuOrder()) {
				if (s == (uint32_t)Stat::Index) continue;
				mSort.AppendMenu(MF_STRING, CMD_SORT_STAT + s, pfc::stringcvt::string_wide_from_utf8(statName((Stat)s)));
				desc.Set(CMD_SORT_STAT + s, PFC_string_formatter() << "Sorts this pane by the \"" << statName((Stat)s) << "\" statistic, even when it is not displayed.");
			}
			if (!customs.empty()) mSort.AppendMenu(MF_SEPARATOR);
			for (size_t k = 0; k < customs.size(); ++k) {
				mSort.AppendMenu(MF_STRING, CMD_SORT_CSTAT + (UINT)k, pfc::stringcvt::string_wide_from_utf8(customs[k].name));
				desc.Set(CMD_SORT_CSTAT + (UINT)k, PFC_string_formatter() << "Sorts this pane by the \"" << customs[k].name << "\" custom statistic, even when it is not displayed.");
			}
			mSort.AppendMenu(MF_SEPARATOR);
			mSort.AppendMenu(MF_STRING, CMD_SORT_PATTERN, L"Sort by...");
			desc.Set(CMD_SORT_PATTERN, pc.sortPattern.is_empty() ? pfc::string8("Sorts this pane by a title formatting pattern you enter.")
				: pfc::string8(PFC_string_formatter() << "Sorts this pane by a title formatting pattern you enter (now " << pc.sortPattern << ")."));
			if (current) mSort.CheckMenuRadioItem(current, current, current, MF_BYCOMMAND);
			mSort.AppendMenu(MF_SEPARATOR);
			mSort.AppendMenu(MF_STRING, CMD_SORT_ASC, L"Ascending");
			mSort.AppendMenu(MF_STRING, CMD_SORT_DESC, L"Descending");
			mSort.CheckMenuRadioItem(CMD_SORT_ASC, CMD_SORT_DESC, pc.sortDescending ? CMD_SORT_DESC : CMD_SORT_ASC, MF_BYCOMMAND);
			desc.Set(CMD_SORT_ASC, "Sorts from lowest to highest (oldest first for dates).");
			desc.Set(CMD_SORT_DESC, "Sorts from highest to lowest (newest first for dates).");
		}

		CMenu mDisplay; mDisplay.CreatePopupMenu();
		const wchar_t* displays[] = { L"Columns", L"Album art (bottom labels)", L"Album art (right labels)", L"Album art (no labels)" };
		for (UINT d = 0; d < 4; ++d) mDisplay.AppendMenu(MF_STRING, CMD_DISPLAY + d, displays[d]);
		mDisplay.CheckMenuRadioItem(CMD_DISPLAY, CMD_DISPLAY + 3, CMD_DISPLAY + (UINT)pc.display, MF_BYCOMMAND);
		mDisplay.AppendMenu(MF_SEPARATOR);
		mDisplay.AppendMenu(MF_STRING | (pc.summary ? MF_CHECKED : 0), CMD_SUMMARY, L"Summary item");
		desc.Set(CMD_SUMMARY, "Toggles the summary item.");
		mDisplay.AppendMenu(MF_SEPARATOR);
		const wchar_t* arts[] = { L"Front", L"Back", L"Disc", L"Artist" };
		const UINT artFlags = pc.display == Display::Columns ? MF_GRAYED : 0;
		for (UINT a = 0; a < 4; ++a) mDisplay.AppendMenu(MF_STRING | artFlags, CMD_ART + a, arts[a]);
		mDisplay.CheckMenuRadioItem(CMD_ART, CMD_ART + 3, CMD_ART + (UINT)pc.artType, MF_BYCOMMAND);
		mDisplay.AppendMenu(MF_SEPARATOR);
		mDisplay.AppendMenu(MF_STRING | artFlags | (pc.artScale >= kArtScaleMax ? MF_GRAYED : 0), CMD_ART_LARGER, L"Larger art\tCtrl+Wheel up");
		mDisplay.AppendMenu(MF_STRING | artFlags | (pc.artScale <= kArtScaleMin ? MF_GRAYED : 0), CMD_ART_SMALLER, L"Smaller art\tCtrl+Wheel down");
		mDisplay.AppendMenu(MF_STRING | artFlags | (pc.artScale == 100 ? MF_GRAYED : 0), CMD_ART_RESET, L"Reset art size");
		desc.Set(CMD_ART_LARGER, "Makes the album art in this pane larger. Ctrl+mouse wheel over the pane does the same; Ctrl+Shift+wheel changes it in finer steps.");
		desc.Set(CMD_ART_SMALLER, "Makes the album art in this pane smaller. Ctrl+mouse wheel over the pane does the same; Ctrl+Shift+wheel changes it in finer steps.");
		desc.Set(CMD_ART_RESET, PFC_string_formatter() << "Back to the default album art size (now " << pc.artScale << "%).");

		menu.AppendMenu(MF_POPUP, (UINT_PTR)mCols.Detach(), L"Columns");
		menu.AppendMenu(MF_POPUP, (UINT_PTR)mStats.Detach(), L"Statistics");
		menu.AppendMenu(MF_POPUP, (UINT_PTR)mSort.Detach(), L"Sort by");
		menu.AppendMenu(MF_POPUP, (UINT_PTR)mDisplay.Detach(), L"Display");
	}

	bool CFacetBrowser::RunHeaderCommand(size_t i, int cmd) {
		FlushTypedSelection();
		auto& pc = m_cfg.panes[i];
		auto cols = getColumns();
		// The sort column indexes key columns followed by statistics, so after the key columns
		// change, point it at the same column (by name) or the same statistic again.
		const std::vector<pfc::string8> oldColumns = pc.columns;
		auto keepSort = [&] {
			if (!pc.sortKey.is_empty()) {
				// sorted by a column that wasn't in the pane: once it is, it's simply the sort column
				auto it = std::find(pc.columns.begin(), pc.columns.end(), pc.sortKey);
				if (it != pc.columns.end()) { pc.sortColumn = (int32_t)(it - pc.columns.begin()); pc.sortStat = -1; pc.clearSortPattern(); }
				return;
			}
			if (pc.sortsByPattern() || pc.sortStat >= 0) return;
			const int oldKeys = (int)oldColumns.size();
			if (pc.sortColumn >= oldKeys) {
				const size_t k = (size_t)(pc.sortColumn - oldKeys);
				pc.sortColumn = k < pc.stats.size() ? (int32_t)(pc.columns.size() + k) : 0;
			} else if (pc.sortColumn >= 0) {
				auto it = std::find(pc.columns.begin(), pc.columns.end(), oldColumns[pc.sortColumn]);
				if (it != pc.columns.end()) pc.sortColumn = (int32_t)(it - pc.columns.begin());
				else {
					// the sort column was taken out of a multi-column pane: keep sorting by it (still under
					// Sort by); a pane whose one column was replaced sorts by the new column
					if (pc.multiColumns && oldColumns[pc.sortColumn] != kFolderColumn) pc.sortKey = oldColumns[pc.sortColumn];
					pc.sortColumn = 0;
				}
			} else pc.sortColumn = 0;
		};
		if (cmd >= CMD_COLUMN && cmd <= CMD_COLUMN + (int)cols.size()) {
			size_t c = (size_t)(cmd - CMD_COLUMN);
			const pfc::string8 key = c < cols.size() ? columnKey(cols, c) : pfc::string8(kFolderColumn);
			auto it = std::find(pc.columns.begin(), pc.columns.end(), key);
			if (pc.multiColumns) {   // toggle; a pane keeps at least one column
				if (it == pc.columns.end()) pc.columns.push_back(key);
				else if (pc.columns.size() > 1) pc.columns.erase(it);
				else return false;
			} else {
				pc.columns.assign(1, key);
			}
			keepSort();
		} else if (cmd == CMD_COL_MULTI) {
			// a setting of its own: it stays on with one column, and turning it on adds no column
			pc.multiColumns = !pc.multiColumns;
			if (!pc.multiColumns && pc.columns.size() > 1) { pc.columns.resize(1); keepSort(); }
		} else if (cmd == CMD_COL_RESET_WIDTHS) {
			pc.widths.clear();
		} else if (cmd == CMD_COL_PREFS) {
			showPreferences(PrefsPage::Columns);
			return false;
		} else if (cmd == CMD_STAT_PREFS) {
			showPreferences(PrefsPage::Statistics);
			return false;
		} else if ((cmd >= CMD_STAT && cmd < CMD_STAT + (int)Stat::Count) || (cmd >= CMD_CSTAT && cmd < CMD_CSTAT + (int)kMaxCustomStats)) {
			const uint32_t s = cmd >= CMD_CSTAT ? kCustomStatBase + (uint32_t)(cmd - CMD_CSTAT) : (uint32_t)(cmd - CMD_STAT);
			auto it = std::find(pc.stats.begin(), pc.stats.end(), s);
			if (it != pc.stats.end()) {
				int removed = (int)(pc.columns.size() + (it - pc.stats.begin()));
				pc.stats.erase(it);
				if (pc.sortColumn == removed && pc.sortStat < 0) { pc.sortStat = (int32_t)s; pc.sortColumn = 0; }   // keep the order; still listed under Sort by
				else if (pc.sortColumn > removed) pc.sortColumn--;
			} else pc.stats.push_back(s);
		} else if (cmd >= CMD_SORT_COL && cmd < CMD_SORT_COL + (int)pc.columns.size()) {
			pc.sortColumn = cmd - CMD_SORT_COL;
			pc.sortStat = -1;
			pc.clearSortPattern();
		} else if (cmd >= CMD_SORT_OTHER && cmd < CMD_SORT_OTHER + (int)kMaxSortOther && (size_t)(cmd - CMD_SORT_OTHER) < cols.size()) {
			pc.clearSortPattern();
			pc.sortKey = columnKey(cols, (size_t)(cmd - CMD_SORT_OTHER));
			keepSort();   // in case it is one of the pane's columns after all
		} else if (cmd == CMD_SORT_PATTERN) {
			pfc::string8 pattern = SortPatternOf(pc);
			if (pattern.is_empty() && !m_panes[i].spec.columns.empty()) pattern = m_panes[i].spec.columns[0].pattern;
			if (!askSortPattern(*this, pattern)) return false;
			pc.clearSortPattern();
			if (!pattern.is_empty()) pc.sortPattern = pattern;
			else { pc.sortColumn = 0; pc.sortStat = -1; }
		} else if ((cmd >= CMD_SORT_STAT && cmd < CMD_SORT_STAT + (int)Stat::Count) || (cmd >= CMD_SORT_CSTAT && cmd < CMD_SORT_CSTAT + (int)kMaxCustomStats)) {
			pc.clearSortPattern();
			const uint32_t s = cmd >= CMD_SORT_CSTAT ? kCustomStatBase + (uint32_t)(cmd - CMD_SORT_CSTAT) : (uint32_t)(cmd - CMD_SORT_STAT);
			auto it = std::find(pc.stats.begin(), pc.stats.end(), s);
			if (it != pc.stats.end()) { pc.sortColumn = (int32_t)(pc.columns.size() + (it - pc.stats.begin())); pc.sortStat = -1; }
			else pc.sortStat = (int32_t)s;
		} else if (cmd == CMD_SORT_ASC || cmd == CMD_SORT_DESC) {
			pc.sortDescending = (cmd == CMD_SORT_DESC);
		} else if (cmd >= CMD_DISPLAY && cmd < CMD_DISPLAY + 4) {
			pc.display = (Display)(cmd - CMD_DISPLAY);
		} else if (cmd == CMD_SUMMARY) {
			pc.summary = !pc.summary;
		} else if (cmd >= CMD_ART && cmd < CMD_ART + 4) {
			pc.artType = (ArtType)(cmd - CMD_ART);
		} else return false;
		return true;
	}

	void CFacetBrowser::OnContextMenu(CWindow wnd, CPoint pt) {
		if (m_callback->is_edit_mode_enabled()) { SetMsgHandled(FALSE); return; }
		FlushTypedSelection();
		// toolbar area
		if (wnd == m_hWnd || wnd == m_btnSource || wnd == m_btnFilter || wnd == m_btnAction || wnd == m_btnHelp) {
			if (pt.x == -1 && pt.y == -1) { pt = m_toolbarRect.TopLeft(); ClientToScreen(&pt); }
			CPoint local = pt; ScreenToClient(&local);
			if (wnd != m_hWnd || m_toolbarRect.PtInRect(local)) { ShowToolbarMenu(pt); return; }
		}
		size_t i = PaneIndexFromWnd(wnd);
		if (i == SIZE_MAX) {
			if (wnd == m_hWnd && !m_panes.empty()) {
				// empty area: fall back to the toolbar menu so it can always be shown again
				ShowToolbarMenu(pt);
			} else SetMsgHandled(FALSE);
			return;
		}
		bool onHeader = false;
		if (m_panes[i].grid) {
			CHeaderCtrl hdr = m_panes[i].grid->GetHeader();
			onHeader = hdr.m_hWnd && (wnd == hdr.m_hWnd || ::IsChild(hdr, wnd));
		}
		if (m_panes[i].list) {
			CHeaderCtrl hdr = m_panes[i].list->GetHeaderCtrl();
			onHeader = hdr.m_hWnd && (wnd == hdr.m_hWnd || ::IsChild(hdr, wnd));
			// A right-click on the header reaches us via the list's DefWindowProc, which
			// passes the list as the source window, so also go by where the mouse is.
			if (!onHeader && hdr.m_hWnd && hdr.IsWindowVisible() && !(pt.x == -1 && pt.y == -1)) {
				CRect hr; hdr.GetWindowRect(hr);
				onHeader = hr.PtInRect(pt) != FALSE;
			}
			if (!onHeader) pt = m_panes[i].list->GetContextMenuPoint(pt);
		}
		ShowPaneMenu(i, wnd, pt, onHeader);
	}

	void CFacetBrowser::ShowPaneMenu(size_t i, CWindow wnd, CPoint pt, bool onHeader) {
		if (i >= m_panes.size()) return;
		m_lastPane = i;
		CMenu menu; menu.CreatePopupMenu();
		CMenuDescriptionHybrid desc(*this);
		contextmenu_manager::ptr cm;
		metadb_handle_list tracks;

		tracks = PaneTracks(i);
		SortTracks(tracks);
		// the actions for the pane's selection, on both menus (as in Facets); the current one in bold
		auto appendActions = [&] {
			const UINT dis = tracks.get_count() ? 0 : MF_GRAYED;
			for (uint32_t a = 0; a < (uint32_t)Action::Count; ++a) {
				menu.AppendMenu(MF_STRING | dis, CMD_ACTION + a, pfc::stringcvt::string_wide_from_utf8(actionName((Action)a)));
				desc.Set(CMD_ACTION + a, actionDescription((Action)a));
			}
			menu.SetMenuDefaultItem(CMD_ACTION + (UINT)m_cfg.action, FALSE);
		};
		if (onHeader) {
			// the column header also has Show now playing and the pane options
			appendActions();
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING | (playback_control::get()->is_playing() ? 0 : MF_GRAYED), CMD_SHOW_PLAYING, L"Show now playing");
			desc.Set(CMD_SHOW_PLAYING, "Selects the playing track in the panes.");
			menu.AppendMenu(MF_SEPARATOR);
			BuildPaneOptions(i, menu, desc);
		} else {
			// items: the actions, then foobar2000's own track commands
			if (!tracks.get_count()) return;
			appendActions();
			menu.AppendMenu(MF_SEPARATOR);
			cm = contextmenu_manager::g_create();
			cm->init_context(tracks, 0);
			cm->win32_build_menu(menu, CMD_CONTEXT, 0x7FFF - CMD_CONTEXT);
		}

		if (cm.is_valid()) desc.SetCM(cm, CMD_CONTEXT, ~0u);
		int cmd = menu.TrackPopupMenuEx(TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, pt.x, pt.y, desc, nullptr);
		if (cmd <= 0) return;
		if (cmd >= CMD_CONTEXT) { if (cm.is_valid()) cm->execute_by_id(cmd - CMD_CONTEXT); return; }
		if (cmd >= CMD_ACTION && cmd < CMD_ACTION + (int)Action::Count) { RunAction((Action)(cmd - CMD_ACTION), tracks, i); return; }
		RunPaneCommand(i, cmd);
	}

	// Columns / Statistics / Sort by / Display, Selection logic, Pane and Show toolbar: the pane's
	// options, on the column header menu and (in layout editing mode) in foobar2000's own menu.
	void CFacetBrowser::BuildPaneOptions(size_t i, CMenu& menu, CMenuDescriptionHybrid& desc) {
		BuildHeaderMenu(i, menu, desc);
		menu.AppendMenu(MF_SEPARATOR);
		CMenu mLogic; mLogic.CreatePopupMenu();
		mLogic.AppendMenu(MF_STRING, CMD_LOGIC_OR, L"OR (default)");
		mLogic.AppendMenu(MF_STRING, CMD_LOGIC_AND, L"AND");
		mLogic.CheckMenuRadioItem(CMD_LOGIC_OR, CMD_LOGIC_AND, m_cfg.panes[i].andLogic ? CMD_LOGIC_AND : CMD_LOGIC_OR, MF_BYCOMMAND);
		desc.Set(CMD_LOGIC_OR, "Toggles OR selection logic.");
		desc.Set(CMD_LOGIC_AND, "Toggles AND selection logic.");
		menu.AppendMenu(MF_POPUP, (UINT_PTR)mLogic.Detach(), L"Selection logic");
		CMenu mPane; mPane.CreatePopupMenu();
		mPane.AppendMenu(MF_STRING, CMD_PANE_INSERT, L"Insert new pane");
		mPane.AppendMenu(MF_STRING, CMD_PANE_APPEND, L"Append new pane");
		mPane.AppendMenu(MF_STRING | (m_panes.size() > 1 ? 0 : MF_GRAYED), CMD_PANE_REMOVE, L"Remove pane");
		mPane.AppendMenu(MF_SEPARATOR);
		mPane.AppendMenu(MF_STRING | (m_panes.size() > 1 ? 0 : MF_GRAYED), CMD_PANE_CUT, L"Cut pane\tCtrl+X");
		mPane.AppendMenu(MF_STRING, CMD_PANE_COPY, L"Copy pane\tCtrl+C");
		mPane.AppendMenu(MF_STRING, CMD_PANE_PASTE, L"Paste pane\tCtrl+V");
		desc.Set(CMD_PANE_INSERT, "Inserts a new pane before the selected one.");
		desc.Set(CMD_PANE_APPEND, "Inserts a new pane after the selected one.");
		desc.Set(CMD_PANE_REMOVE, "Removes the selected pane");
		desc.Set(CMD_PANE_CUT, "Copies this pane to Windows Clipboard and removes it.");
		desc.Set(CMD_PANE_COPY, "Copies the selected pane to Windows Clipboard.");
		desc.Set(CMD_PANE_PASTE, "Inserts pane from Windows Clipboard before this one. Hold Shift to insert after it.");
		menu.AppendMenu(MF_POPUP, (UINT_PTR)mPane.Detach(), L"Pane");
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING | (m_cfg.showToolbar ? MF_CHECKED : 0), CMD_SHOW_TOOLBAR, L"Show toolbar");
		desc.Set(CMD_SHOW_TOOLBAR, "Shows or hides the toolbar.");
	}

	void CFacetBrowser::RunPaneCommand(size_t i, int cmd) {
		FlushTypedSelection();
		if (i >= m_panes.size()) return;
		switch (cmd) {
		case CMD_LOGIC_OR: case CMD_LOGIC_AND:
			m_cfg.panes[i].andLogic = (cmd == CMD_LOGIC_AND);
			Cascade(i, false); if (i + 1 < m_panes.size()) Cascade(i + 1);
			return;
		case CMD_SHOW_PLAYING: ShowNowPlaying(); return;
		case CMD_ART_LARGER: ZoomArt(i, 1); return;
		case CMD_ART_SMALLER: ZoomArt(i, -1); return;
		case CMD_ART_RESET: ZoomArt(i, 0); return;
		case CMD_PANE_INSERT: InsertPane(i, BrowserConfig::makePane("Genre")); return;
		case CMD_PANE_APPEND: InsertPane(i + 1, BrowserConfig::makePane("Genre")); return;
		case CMD_PANE_REMOVE: RemovePane(i); return;
		case CMD_PANE_CUT: CopyPane(i); RemovePane(i); return;
		case CMD_PANE_COPY: CopyPane(i); return;
		case CMD_PANE_PASTE: PastePane(GetKeyState(VK_SHIFT) < 0 ? i + 1 : i); return;
		case CMD_SHOW_TOOLBAR:
			m_cfg.showToolbar = !m_cfg.showToolbar;
			ShowToolbarControls();
			Layout();
			return;
		}
		if (RunHeaderCommand(i, cmd)) CreatePanesKeepSelection();
	}

	// ---------------------------------------------------------------- layout editing mode
	// In layout editing mode (always on in a scratchbox) right-clicks go to foobar2000's own layout
	// menu. Like Facets, the pane under the mouse adds its options to that menu, so Facet Browser can
	// still be set up there.

	namespace {
		struct EditMenuDescriptions : CMenuDescriptionHybrid {
			explicit EditMenuDescriptions(HWND w) : CMenuDescriptionHybrid(w) {}
			bool Get(unsigned id, pfc::string_base& out) { return QueryHint(id, out); }
		};

		// copies a menu built with our own command IDs into the host's menu, offsetting every ID
		void appendMenuWithBase(HMENU src, HMENU dst, UINT base) {
			const int n = ::GetMenuItemCount(src);
			for (int k = 0; k < n; ++k) {
				wchar_t text[512] = {};
				MENUITEMINFO mi = { sizeof(mi) };
				mi.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_ID | MIIM_STRING | MIIM_SUBMENU;
				mi.dwTypeData = text; mi.cch = _countof(text) - 1;
				if (!::GetMenuItemInfo(src, (UINT)k, TRUE, &mi)) continue;
				if (mi.hSubMenu) {
					HMENU sub = ::CreatePopupMenu();
					appendMenuWithBase(mi.hSubMenu, sub, base);
					mi.hSubMenu = sub;
				} else if (!(mi.fType & MFT_SEPARATOR)) mi.wID += base;
				mi.dwTypeData = text;
				::InsertMenuItem(dst, (UINT)::GetMenuItemCount(dst), TRUE, &mi);
			}
		}
	}

	size_t CFacetBrowser::PaneAtScreenPoint(const POINT& pt, bool fromKeyboard) const {
		if (!m_hWnd || m_panes.empty()) return SIZE_MAX;
		if (fromKeyboard || (pt.x == -1 && pt.y == -1)) return m_lastPane < m_panes.size() ? m_lastPane : 0;
		CPoint local = pt; ScreenToClient(&local);
		for (size_t i = 0; i < m_panes.size(); ++i) if (m_panes[i].rect.PtInRect(local)) return i;
		return SIZE_MAX;
	}

	bool CFacetBrowser::edit_mode_context_menu_test(const POINT& pt, bool fromKeyboard) {
		return PaneAtScreenPoint(pt, fromKeyboard) != SIZE_MAX;
	}

	void CFacetBrowser::edit_mode_context_menu_build(const POINT& pt, bool fromKeyboard, HMENU menu, unsigned idBase) {
		const size_t i = PaneAtScreenPoint(pt, fromKeyboard);
		if (i == SIZE_MAX) return;
		m_editPane = m_lastPane = i;
		auto desc = std::make_unique<EditMenuDescriptions>(*this);
		CMenu ours; ours.CreatePopupMenu();
		BuildPaneOptions(i, ours, *desc);
		// a separator between foobar2000's items and ours, unless its part already ends with one
		if (const int count = ::GetMenuItemCount(menu); count > 0) {
			MENUITEMINFO last = { sizeof(last) };
			last.fMask = MIIM_FTYPE;
			if (!::GetMenuItemInfo(menu, (UINT)(count - 1), TRUE, &last) || !(last.fType & MFT_SEPARATOR)) ::AppendMenu(menu, MF_SEPARATOR, 0, nullptr);
		}
		appendMenuWithBase(ours, menu, idBase);
		m_editDesc = std::move(desc);
	}

	void CFacetBrowser::edit_mode_context_menu_command(const POINT&, bool, unsigned id, unsigned idBase) {
		m_editDesc.reset();
		if (id < idBase) return;
		RunPaneCommand(m_editPane, (int)(id - idBase));
	}

	bool CFacetBrowser::edit_mode_context_menu_get_description(unsigned id, unsigned idBase, pfc::string_base& out) {
		if (!m_editDesc || id < idBase) return false;
		return static_cast<EditMenuDescriptions*>(m_editDesc.get())->Get(id - idBase, out);
	}

	// ================================================================ panes

	void CFacetBrowser::ZoomArt(size_t i, int steps, bool fine) {
		if (i >= m_panes.size() || !m_panes[i].grid) return;
		auto& pc = m_cfg.panes[i];
		if (fine && steps != 0) {
			// Ctrl+Shift+wheel: 1 percentage point a notch, for fitting the columns to the pane exactly
			const int scale = (int)pc.artScale + steps;
			pc.artScale = (uint32_t)std::max((int)kArtScaleMin, std::min((int)kArtScaleMax, scale));
			m_panes[i].grid->SetArtScale(pc.artScale);
			return;
		}
		const double v = steps == 0 ? 100.0 : pc.artScale * std::pow(1.1, steps);
		uint32_t scale = (uint32_t)std::lround(v);
		if (steps > 0 && scale <= pc.artScale) scale = pc.artScale + 1;
		if (steps < 0 && scale >= pc.artScale) scale = pc.artScale - 1;
		// land on 100% exactly when passing it, so the default size is easy to get back to
		if ((pc.artScale < 100 && scale > 100) || (pc.artScale > 100 && scale < 100)) scale = 100;
		pc.artScale = std::max(kArtScaleMin, std::min(kArtScaleMax, scale));
		m_panes[i].grid->SetArtScale(pc.artScale);
	}

	void CFacetBrowser::InsertPane(size_t at, const PaneConfig& p) {
		at = std::min(at, m_cfg.panes.size());
		m_cfg.panes.insert(m_cfg.panes.begin() + at, p);
		CreatePanesKeepSelection();
	}

	void CFacetBrowser::RemovePane(size_t i) {
		if (m_cfg.panes.size() <= 1 || i >= m_cfg.panes.size()) return;
		m_cfg.panes.erase(m_cfg.panes.begin() + i);
		if (m_lastPane >= m_cfg.panes.size()) m_lastPane = m_cfg.panes.size() - 1;
		CreatePanesKeepSelection();
	}

	bool CFacetBrowser::PaneKeyDown(size_t pane, UINT ch) {
		if (pane >= m_panes.size() || GetKeyState(VK_CONTROL) >= 0 || GetKeyState(VK_MENU) < 0) return false;
		int cmd = 0;
		switch (ch) {
		case 'X': cmd = m_panes.size() > 1 ? CMD_PANE_CUT : -1; break;
		case 'C': cmd = CMD_PANE_COPY; break;
		case 'V': cmd = CMD_PANE_PASTE; break;
		default: return false;
		}
		if (cmd > 0) PostMessage(WM_FB_PANE_COMMAND, (WPARAM)cmd, (LPARAM)(pane + (GetKeyState(VK_SHIFT) < 0 ? 1 : 0) * 0x10000));
		return true;
	}

	LRESULT CFacetBrowser::OnPaneCommand(UINT, WPARAM cmd, LPARAM lp) {
		FlushTypedSelection();
		const size_t i = (size_t)(lp & 0xFFFF);
		const bool shift = (lp & 0x10000) != 0;
		if (i >= m_panes.size()) return 0;
		m_lastPane = i;
		switch ((int)cmd) {
		case CMD_PANE_CUT: CopyPane(i); RemovePane(i); break;
		case CMD_PANE_COPY: CopyPane(i); break;
		case CMD_PANE_PASTE: PastePane(shift ? i + 1 : i); break;
		}
		return 0;
	}

	static UINT paneClipboardFormat() {
		static UINT fmt = RegisterClipboardFormat(L"FacetBrowserPane");
		return fmt;
	}

	void CFacetBrowser::CopyPane(size_t i) {
		if (i >= m_cfg.panes.size()) return;
		ui_element_config_builder out;
		BrowserConfig::writePane(out, m_cfg.panes[i]);
		auto data = out.finish(guid_element);
		if (!OpenClipboard()) return;
		EmptyClipboard();
		HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, data->get_data_size());
		if (mem) {
			memcpy(GlobalLock(mem), data->get_data(), data->get_data_size());
			GlobalUnlock(mem);
			SetClipboardData(paneClipboardFormat(), mem);
		}
		CloseClipboard();
	}

	bool CFacetBrowser::PastePane(size_t at) {
		if (!OpenClipboard()) return false;
		bool ok = false;
		HANDLE h = GetClipboardData(paneClipboardFormat());
		if (h) {
			const void* p = GlobalLock(h);
			size_t size = GlobalSize(h);
			try {
				auto cfg = ui_element_config::g_create(guid_element, p, size);
				ui_element_config_parser in(cfg);
				PaneConfig pane = BrowserConfig::readPane(in, BrowserConfig::kVersion);   // clipboard data is always written in the current format
				GlobalUnlock(h);
				CloseClipboard();
				InsertPane(at, pane);
				return true;
			} catch (...) {}
			GlobalUnlock(h);
		}
		CloseClipboard();
		return ok;
	}

	// ================================================================ actions

	void CFacetBrowser::SortTracks(metadb_handle_list& tracks) {
		pfc::string8 pattern = getSortPattern();
		if (pattern.is_empty()) return;
		titleformat_object::ptr script;
		if (titleformat_compiler::get()->compile(script, pattern)) tracks.sort_by_format(script, nullptr);
	}

	pfc::string8 CFacetBrowser::SelectionLabel(size_t i) const {
		const auto& p = m_panes[i];
		if (p.selected.empty()) return PFC_string_formatter() << "All " << (p.spec.columns.empty() ? "" : p.spec.columns[0].name.c_str());
		pfc::string8 s;
		for (size_t k = 0; k < p.selected.size() && k < 3; ++k) {
			if (k) s << ", ";
			pfc::string8 v = stripMarkers(p.selected[k]); v.replace_char('\x02', ' ');
			s << v;
		}
		if (p.selected.size() > 3) s << ", ...";
		return s;
	}

	// The value a column pattern gives when its multi-value field is missing (e.g. "(Unknown)" for
	// $if2(%<genre>%,'('Unknown')')), so that item can be queried as "<field> MISSING".
	static pfc::string8 missingValue(const char* pattern) {
		titleformat_object::ptr script;
		std::vector<BranchFn> fns;
		if (!titleformat_compiler::get()->compile(script, expandMultiValue(pattern, &fns))) return "";
		file_info_impl info;
		pfc::string8 out;
		script->run_simple(make_playable_location("", 0), &info, out);
		applyBranchFns(out, fns);
		return out;
	}

	// "<what> IS <value>", or for a value containing double quotes (which the query syntax cannot
	// quote) one HAS per quote-free piece.
	static pfc::string8 isCondition(const pfc::string8& what, const pfc::string8& value) {
		if (!strchr(value.c_str(), '"')) return PFC_string_formatter() << what << " IS \"" << value << "\"";
		pfc::string8 out, piece;
		auto flush = [&] {
			if (piece.is_empty()) return;
			if (!out.is_empty()) out << " AND ";
			out << what << " HAS \"" << piece << "\"";
			piece.reset();
		};
		for (const char* c = value.c_str(); *c; ++c) { if (*c == '"') flush(); else piece.add_byte(*c); }
		flush();
		return out;
	}

	// A query without its "SORT ..." clause (which cannot sit inside parentheses); empty if only
	// "ALL" is left, since that adds nothing to an AND.
	static pfc::string8 withoutSort(const pfc::string8& q) {
		pfc::string8 out = q;
		for (size_t i = 0; i + 6 <= q.length(); ++i) {
			if ((i == 0 || q[i - 1] == ' ') && pfc::stricmp_ascii_partial(q.c_str() + i, "SORT ") == 0) { out = pfc::string8(q.c_str(), i); break; }
		}
		while (out.length() && out[out.length() - 1] == ' ') out.truncate(out.length() - 1);
		if (pfc::stringEqualsI_ascii(out, "ALL")) out.reset();
		return out;
	}

	// Condition matching the tracks a column pattern lists under this value; "" if it can't be expressed.
	static pfc::string8 patternCondition(const char* pattern, const pfc::string8& value) {
		const auto pieces = splitPipe(pattern);
		if (pieces.size() > 1) {
			// "A|B": a track is listed under the value when either piece gives it
			pfc::string8 out;
			for (auto& piece : pieces) {
				pfc::string8 c = patternCondition(piece, value);
				if (c.is_empty()) return "";
				if (!out.is_empty()) out << " OR ";
				out << "( " << c << " )";
			}
			return out;
		}
		pfc::string8 out;
		const char* lt = strstr(pattern, "%<");
		const char* gt = lt ? strstr(lt + 2, ">%") : nullptr;
		if (lt && gt) {
			// multi-value column: the item matches any value of the field, or of the first
			// fallback field present when it is missing (%<album artist>% -> artist, ...)
			const auto fields = fieldFallbacks(pfc::string8(lt + 2, gt - (lt + 2)));
			// the tag value: without dim/highlight markers and colours ...
			const pfc::string8 plain = patternHasMarkers(pattern) ? stripMarkers(value) : value;
			// ... and with $stripbranchprefix{} / $swapbranchprefix{}, "Beatles" stands for the tag "The Beatles" too
			auto valueIs = [&](const pfc::string8& field) {
				const auto sources = branchSources(pattern, plain);
				if (sources.size() == 1) return isCondition(field, plain);
				pfc::string8 any;
				for (auto& s : sources) { if (!any.is_empty()) any << " OR "; any << isCondition(field, s); }
				return pfc::string8(PFC_string_formatter() << "( " << any << " )");
			};
			if (value == missingValue(pattern)) {
				for (size_t i = 0; i < fields.size(); ++i) { if (i) out << " AND "; out << fields[i] << " MISSING"; }
			} else if (fields.size() == 1) out << valueIs(fields[0]);
			else {
				for (size_t i = 0; i < fields.size(); ++i) {
					if (i) out << " OR ";
					out << "( ";
					for (size_t k = 0; k < i; ++k) out << fields[k] << " MISSING AND ";
					out << valueIs(fields[i]) << " )";
				}
			}
		} else if (!strchr(pattern, '"')) {
			// compare the formatted pattern; the trailing | keeps empty values comparable
			out << isCondition(PFC_string_formatter() << "\"" << pattern << "|\"", PFC_string_formatter() << value << "|");
		}
		return out;
	}

	// Query describing the selection of the panes up to and including this one, plus the active
	// filters and the search (for "Send to new autoplaylist"). It matches the same tracks the pane
	// shows, as long as the source is the Media Library.
	pfc::string8 CFacetBrowser::SelectionQuery(size_t upTo) const {
		pfc::string8 query;
		auto addAnd = [&](const pfc::string8& part) {
			if (part.is_empty()) return;
			if (!query.is_empty()) query << " AND ";
			query << "( " << part << " )";   // spaces: the query parser does not take "MISSING)"
		};
		for (size_t i = 0; i < m_panes.size() && i <= upTo; ++i) {
			const auto& p = m_panes[i];
			if (p.selected.empty()) continue;
			pfc::string8 group;
			for (auto& key : p.selected) {
				uint32_t id;
				if (!m_model.findValue(i, key, id)) continue;
				const auto& parts = m_model.valueParts(i, id);
				pfc::string8 cond;
				for (size_t c = 0; c < p.spec.columns.size() && c < parts.size(); ++c) {
					const auto& cs = p.spec.columns[c];
					pfc::string8 one;
					if (cs.folder) {
						// the exact folders this item stands for: every distinct path up to this level
						std::vector<pfc::string8> prefixes;
						for (uint32_t t : m_model.filter(i, p.input, { id }, false)) {
							pfc::string8 pre = folderPrefix(m_model.track(t), cs.depth);
							if (pre.is_empty()) { prefixes.clear(); break; }
							if (std::find(prefixes.begin(), prefixes.end(), pre) == prefixes.end()) prefixes.push_back(pre);
							if (prefixes.size() > 200) { prefixes.clear(); break; }
						}
						if (prefixes.empty()) one << "%path% HAS \"\\" << parts[c] << "\\\"";   // fallback: that folder name anywhere
						else for (auto& pre : prefixes) { if (!one.is_empty()) one << " OR "; one << "%path% HAS \"" << pre << "\""; }
					} else one = patternCondition(cs.pattern, parts[c]);
					if (one.is_empty()) continue;
					if (!cond.is_empty()) cond << " AND ";
					cond << "( " << one << " )";
				}
				if (cond.is_empty()) continue;
				if (!group.is_empty()) group << (m_cfg.panes[i].andLogic ? " AND " : " OR ");
				group << "( " << cond << " )";
			}
			addAnd(group);
		}
		auto defs = getFilters();
		for (auto& active : m_cfg.filters) for (auto& d : defs) if (d.name == active) addAnd(withoutSort(d.query));
		addAnd(withoutSort(searchQuery(SearchText())));
		return query.is_empty() ? pfc::string8("ALL") : query;
	}

	void CFacetBrowser::RunToolbarAction(size_t pane) {
		FlushTypedSelection();
		if (pane >= m_panes.size()) return;
		RunAction(m_cfg.action, PaneTracks(pane), pane);
	}

	// With "Run on single click" the clicks have already filled the playlist, so a double-click
	// (or Enter) starts playback, like Facets: single clicks browse, double-click plays.
	void CFacetBrowser::RunItemAction(size_t pane) {
		FlushTypedSelection();
		if (pane >= m_panes.size()) return;
		if (!m_cfg.actionOnSelect || !actionRunsOnSelect(m_cfg.action)) { RunToolbarAction(pane); return; }
		const bool pending = m_selectActionPending;   // the first click's action hasn't run yet
		KillTimer(TIMER_SELECT_ACTION);
		m_selectActionPending = false;
		auto pm = playlist_manager::get();
		switch (m_cfg.action) {
		case Action::SendToSelection:
		case Action::SendToSelectionKeepPlaying:
			RunAction(Action::SendToSelection, PaneTracks(pane), pane);
			return;
		case Action::SendToCurrent: {
			if (pending) RunToolbarAction(pane);
			size_t idx = pm->get_active_playlist();
			const size_t count = idx != pfc_infinite ? pm->playlist_get_item_count(idx) : 0;
			if (count > 0) PlayFrom(idx, startItem(0, count));
			return;
		}
		case Action::AddToSelection:
		case Action::AddToCurrent: {
			// don't add the tracks a second time; play the block the click added
			if (pending) RunToolbarAction(pane);
			const size_t n = PaneTracks(pane).get_count();
			size_t idx = m_cfg.action == Action::AddToSelection ? pm->find_playlist(getSelectionPlaylist()) : pm->get_active_playlist();
			if (idx == pfc_infinite || n == 0) return;
			const size_t count = pm->playlist_get_item_count(idx);
			if (count >= n) PlayFrom(idx, startItem(count - n, n));
			return;
		}
		default:
			RunToolbarAction(pane);
		}
	}

	// Middle click: runs the middle-click action on the clicked item, or on the selection when the item
	// is part of it (like a right-click). Never runs the "Run on single click" action as well.
	bool CFacetBrowser::OnPaneMiddleClick(size_t pane, size_t row) {
		if (m_cfg.middleAction < 0 || m_cfg.middleAction >= (int32_t)Action::Count || pane >= m_panes.size()) return false;
		FlushTypedSelection();
		auto& p = m_panes[pane];
		if (row < RowCount(pane)) {
			if (p.list && !p.list->IsItemSelected(row)) {
				p.list->SetFocusItem(row);
				p.list->SetSelection(pfc::bit_array_true(), pfc::bit_array_one(row));   // reports the change
			} else if (p.grid && !p.grid->IsSelected(row)) {
				p.grid->SetSelection({ row });
				OnPaneSelectionChanged(pane);
			}
		}
		KillTimer(TIMER_SELECT_ACTION);
		m_selectActionPending = false;
		RunAction((Action)m_cfg.middleAction, PaneTracks(pane), pane);
		return true;
	}

	void CFacetBrowser::PlayFrom(size_t playlist, size_t item) {
		auto pm = playlist_manager::get();
		pm->set_active_playlist(playlist);
		pm->playlist_clear_selection(playlist);
		pm->playlist_set_selection_single(playlist, item, true);
		pm->playlist_set_focus_item(playlist, item);
		pm->set_playing_playlist(playlist);
		playback_control::get()->start(playback_control::track_command_settrack);
	}

	void CFacetBrowser::RunAction(Action a, metadb_handle_list tracks, size_t pane) {
		SortTracks(tracks);
		auto pm = playlist_manager::get();
		auto toggle = pfc::autoToggle(m_sending, true);
		const pfc::string8 selName = getSelectionPlaylist();
		auto locked = [&](size_t idx) {
			return pm->playlist_lock_is_present(idx) && (pm->playlist_lock_get_filter_mask(idx) & (playlist_lock::filter_add | playlist_lock::filter_remove));
		};
		switch (a) {
		case Action::SendToSelection:
		case Action::SendToSelectionKeepPlaying: {
			const pfc::string8 playingName = PFC_string_formatter() << selName << " (playing)";
			size_t idx = pm->find_or_create_playlist(selName);
			if (locked(idx)) return;
			if (a == Action::SendToSelectionKeepPlaying && idx == pm->get_playing_playlist()) {
				// Like the Library Viewer: the playing selection is kept as "<name> (playing)" so
				// playback carries on through it, and a fresh selection playlist takes its place.
				size_t old = pm->find_playlist(playingName);
				if (old != pfc_infinite && old != idx) { pm->remove_playlist(old); if (old < idx) --idx; }
				pm->playlist_rename(idx, playingName, pfc_infinite);
				idx = pm->create_playlist(selName, pfc_infinite, idx);
			}
			// "keep playing": just don't restart playback; the current track plays on and the
			// playing playlist stays what it was
			pm->playlist_undo_backup(idx);
			pm->playlist_clear(idx);
			pm->playlist_add_items(idx, tracks, pfc::bit_array_false());
			pm->set_active_playlist(idx);
			if (a == Action::SendToSelection && tracks.get_count() > 0) {
				pm->playlist_set_focus_item(idx, startItem(0, tracks.get_count()));
				pm->set_playing_playlist(idx);
				playback_control::get()->start(playback_control::track_command_settrack);
				// playback moved back to the selection playlist: the old "(playing)" copy is done
				size_t old = pm->find_playlist(playingName);
				if (old != pfc_infinite && old != pm->get_playing_playlist()) pm->remove_playlist(old);
			}
			break;
		}
		case Action::SendToCurrent: {
			size_t idx = pm->get_active_playlist();
			if (idx == pfc_infinite) idx = pm->find_or_create_playlist(selName);
			if (locked(idx)) return;
			pm->playlist_undo_backup(idx);
			pm->playlist_clear(idx);
			pm->playlist_add_items(idx, tracks, pfc::bit_array_false());
			break;
		}
		case Action::SendToNew: {
			size_t idx = pm->create_playlist(SelectionLabel(pane), pfc_infinite, pfc_infinite);
			pm->playlist_add_items(idx, tracks, pfc::bit_array_false());
			pm->set_active_playlist(idx);
			break;
		}
		case Action::SendToNewAutoplaylist: {
			const pfc::string8 query = SelectionQuery(pane);
			if (!isValidQuery(query)) {
				popup_message::g_show(PFC_string_formatter() << "Could not create the autoplaylist, the query is not valid:\n" << query, "Facet Browser");
				break;
			}
			size_t idx = pm->create_playlist(SelectionLabel(pane), pfc_infinite, pfc_infinite);
			try {
				autoplaylist_manager::get()->add_client_simple(query, getSortPattern(), idx, autoplaylist_flag_sort);
			} catch (std::exception const& e) {
				popup_message::g_show(PFC_string_formatter() << "Could not create the autoplaylist: " << e.what(), "Facet Browser");
			}
			pm->set_active_playlist(idx);
			break;
		}
		case Action::AddToSelection: {
			size_t idx = pm->find_or_create_playlist(selName);
			if (locked(idx)) return;
			pm->playlist_undo_backup(idx);
			pm->playlist_add_items(idx, tracks, pfc::bit_array_false());
			break;
		}
		case Action::AddToCurrent: {
			size_t idx = pm->get_active_playlist();
			if (idx == pfc_infinite) idx = pm->find_or_create_playlist(selName);
			if (locked(idx)) return;
			pm->playlist_undo_backup(idx);
			pm->playlist_add_items(idx, tracks, pfc::bit_array_false());
			break;
		}
		case Action::Play:
			PlayInPlace(tracks);
			break;
		default: break;
		}
	}

	// Play, as in Facets: plays the picked tracks without adding, removing or reordering anything.
	// Like double-clicking their first track in the playlist: the browsed playlist (Playlist source)
	// or else the active one is searched, the picked tracks' entries are selected and playback starts
	// at the first of them in the pane's order. Tracks in neither go through the playback queue,
	// ahead of anything already queued, which stays queued after them.
	void CFacetBrowser::PlayInPlace(metadb_handle_list_cref tracks) {
		const size_t n = tracks.get_count();
		if (n == 0) return;
		auto pm = playlist_manager::get();
		size_t pl = EffectiveSource() == Source::Playlist ? m_sourcePlaylist : pfc_infinite;
		if (pl == pfc_infinite || pl >= pm->get_playlist_count()) pl = pm->get_active_playlist();
		if (pl != pfc_infinite) {
			std::unordered_map<const metadb_handle*, size_t> rank;   // order the pane gives the tracks
			rank.reserve(n);
			for (size_t k = 0; k < n; ++k) rank.emplace(tracks[k].get_ptr(), k);
			metadb_handle_list items;
			pm->playlist_get_all_items(pl, items);
			pfc::bit_array_bittable picked(items.get_count());
			size_t bestRank = SIZE_MAX, best = SIZE_MAX;
			std::vector<size_t> pickedItems;
			for (size_t i = 0; i < items.get_count(); ++i) {
				auto it = rank.find(items[i].get_ptr());
				if (it == rank.end()) continue;
				picked.set(i, true);
				pickedItems.push_back(i);
				if (it->second < bestRank) { bestRank = it->second; best = i; }
			}
			if (pickedItems.size() > 1 && randomStart()) best = pickedItems[startItem(0, pickedItems.size())];   // shuffle: any of them
			if (best != SIZE_MAX) {
				pm->set_active_playlist(pl);
				pm->playlist_set_selection(pl, pfc::bit_array_true(), picked);
				pm->playlist_set_focus_item(pl, best);
				pm->set_playing_playlist(pl);
				playback_control::get()->start(playback_control::track_command_settrack);
				return;
			}
		}
		pfc::list_t<t_playback_queue_item> queued;
		pm->queue_get_contents(queued);
		pm->queue_flush();
		for (size_t k = 0; k < n; ++k) pm->queue_add_item(tracks[k]);
		for (size_t k = 0; k < queued.get_count(); ++k) {
			const auto& q = queued[k];
			metadb_handle_ptr h;
			if (q.m_playlist != pfc_infinite && pm->playlist_get_item_handle(h, q.m_playlist, q.m_item) && h == q.m_handle)
				pm->queue_add_item_playlist(q.m_playlist, q.m_item);
			else
				pm->queue_add_item(q.m_handle);
		}
		playback_control::get()->start(playback_control::track_command_next);
	}

	// ================================================================ show now playing

	// Selects the playing track pane by pane, left to right. Where the track has several entries in a
	// pane (multi-value or "|" columns) the one with the fewest tracks wins, e.g. "Lana Del Rey" over
	// the letter group "L". A search that hides the track is cleared; filters are left alone.
	// Never runs the action, even with "Run on single click". Item right-click menu only.
	bool CFacetBrowser::ShowNowPlaying() {
		if (!m_hWnd || m_panes.empty()) return false;
		metadb_handle_ptr np;
		if (!playback_control::get()->get_now_playing(np) || np.is_empty()) return false;
		FlushTypedSelection();
		m_restore.active = false;
		KillTimer(TIMER_SELECT_ACTION);
		m_selectActionPending = false;
		// a library/playlist change or search edit still waiting on its timer: apply it first
		const bool rebuildDue = (KillTimer(TIMER_REBUILD) != FALSE) | std::exchange(m_rebuildPosted, false);
		if (KillTimer(TIMER_SEARCH) != FALSE || rebuildDue) RebuildSource();
		uint32_t t = 0;
		if (!m_model.findTrack(np, t)) {
			if (SearchText().is_empty()) return false;
			m_search.SetWindowText(L"");
			KillTimer(TIMER_SEARCH);   // in case the edit reported the change
			RebuildSource();
			UpdateToolbarText();
			if (!m_model.findTrack(np, t)) return false;
		}
		for (size_t i = 0; i < m_panes.size(); ++i) {
			auto& p = m_panes[i];
			if (std::find(p.input.begin(), p.input.end(), t) == p.input.end()) break;   // shouldn't happen
			const auto values = m_model.trackValues(i, t);
			const FacetItem* best = nullptr;
			size_t bestRow = 0;
			for (size_t r = 0; r < p.items.size(); ++r) {
				const auto& it = p.items[r];
				if (std::find(values.begin(), values.end(), it.valueId) == values.end()) continue;
				if (!best || it.count < best->count) { best = &it; bestRow = r; }
			}
			if (!best) {
				// no entry for the track here (e.g. an empty value, which isn't listed): All keeps it in the
				// panes to the right, so they can still show it
				if (!p.selected.empty()) { p.selected.clear(); Cascade(i, false); RefreshPaneUI(i); }
				continue;
			}
			p.selected = { m_model.valueKey(i, best->valueId) };
			Cascade(i, false);
			RefreshPaneUI(i);
			const size_t row = bestRow + (m_cfg.panes[i].summary ? 1 : 0);
			if (p.list) p.list->EnsureItemVisible(row);
			if (p.grid) p.grid->EnsureVisible(row);
			m_lastPane = i;
		}
		if (m_focusPane < m_panes.size()) PublishSelection(m_focusPane);
		SyncPlaylistSelection(m_lastPane);
		return true;
	}

	// ================================================================ registration

	class FacetBrowserElement : public ui_element_impl<CFacetBrowser, ui_element_v2> {
	public:
		t_uint32 get_flags() override { return KFlagHavePopupCommand; }
		bool bump() override { return false; }
		bool get_popup_specs(ui_size& defSize, pfc::string_base& title) override {
			defSize.cx = 900; defSize.cy = 520;
			title = "Facet Browser";
			return true;
		}
	};

	static service_factory_single_t<FacetBrowserElement> g_element_factory;
}
