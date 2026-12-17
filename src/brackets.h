#pragma once
#include <string>
#include <vector>

namespace fb {

	// Text in brackets is drawn dimmed, as in Facets: "Song (Live)", "Album [Deluxe]", "{x}".
	// Any of ( [ { opens and any of ) ] } closes (Facets doesn't match the kinds), brackets nest,
	// a bracket that is never closed dims the rest of the text and a closing one with nothing
	// open is plain text.
	inline bool isOpenBracket(wchar_t c) { return c == L'(' || c == L'[' || c == L'{'; }
	inline bool isCloseBracket(wchar_t c) { return c == L')' || c == L']' || c == L'}'; }

	inline bool hasBracket(const char* s) {
		for (; *s; ++s) if (*s == '(' || *s == '[' || *s == '{') return true;
		return false;
	}

	// How far the dimmed part of Facets' text goes towards the background, in percent.
	constexpr int kBracketDimPct = 50;

	struct BracketRun { std::wstring text; bool dim; };

	inline std::vector<BracketRun> splitBrackets(const std::wstring& s) {
		std::vector<BracketRun> out;
		int depth = 0;
		std::wstring cur;
		auto flush = [&](bool dim) { if (!cur.empty()) out.push_back({ cur, dim }); cur.clear(); };
		for (wchar_t c : s) {
			if (isOpenBracket(c)) {
				if (depth == 0) flush(false);
				++depth;
				cur.push_back(c);
			} else if (isCloseBracket(c) && depth > 0) {
				cur.push_back(c);
				if (--depth == 0) flush(true);
			} else cur.push_back(c);
		}
		flush(depth > 0);
		return out;
	}
}
