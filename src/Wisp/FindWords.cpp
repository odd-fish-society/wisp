#include "Wisp/FindWords.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace wisp {

namespace {

	constexpr int kPopupLayer = 10000; // popups paint from here (UIApplication::Tick)

	bool IsIcon(uint32_t letter) { return letter >= 0xE000 && letter < 0xF900; }

	std::vector<uint32_t> LettersOf(std::string_view text)
	{
		std::vector<uint32_t> letters;
		for (size_t i = 0; i < text.size();)
		{
			const uint8_t first = (uint8_t)text[i];
			const int more = first < 0x80 ? 0 : (first & 0xE0) == 0xC0 ? 1 : (first & 0xF0) == 0xE0 ? 2 : 3;
			uint32_t letter = more == 0 ? first : first & (0x3F >> more);
			for (int k = 1; k <= more && i + (size_t)k < text.size(); k++)
				letter = (letter << 6) | ((uint8_t)text[i + (size_t)k] & 0x3F);
			i += (size_t)more + 1;
			if (letter != ' ')
				letters.push_back(letter);
		}
		return letters;
	}

	// Whether `next` goes on with the line `last` is in.
	bool GoesOn(const DrawElement& last, const DrawElement& next, float height)
	{
		const float gap = next.Position.x - (last.Position.x + last.Size.x);
		const float foot = last.Position.y + last.Size.y, nextFoot = next.Position.y + next.Size.y;
		return next.LayerId == last.LayerId && next.ClipIndex == last.ClipIndex && gap > -height && gap < height * 1.25f && std::abs(nextFoot - foot) < height;
	}

}

std::optional<WordsRect> FindWords(const DrawList& list, std::string_view words, int nth)
{
	const std::vector<uint32_t> wanted = LettersOf(words);
	if (wanted.empty())
		return std::nullopt;
	std::vector<WordsRect> above, below; // in a popup, and not
	std::vector<const DrawElement*> run;
	float height = 0.0f;
	const auto take = [&](size_t from, size_t to) {
		if (to - from != wanted.size() || !std::equal(wanted.begin(), wanted.end(), run.begin() + (std::ptrdiff_t)from, [](uint32_t letter, const DrawElement* e) { return e->Codepoint == letter; }))
			return;
		glm::vec2 lo = run[from]->Position, hi = lo;
		for (size_t i = from; i < to; i++)
		{
			lo = glm::min(lo, run[i]->Position);
			hi = glm::max(hi, run[i]->Position + run[i]->Size);
		}
		const WordsRect rect{ lo, hi - lo };
		const glm::vec2 at = rect.Centre();
		const glm::vec4 clip = run[0]->ClipIndex >= 0 ? list.ClipRects[(size_t)run[0]->ClipIndex] : glm::vec4(-1e9f, -1e9f, 2e9f, 2e9f);
		if (at.x >= clip.x && at.y >= clip.y && at.x < clip.x + clip.z && at.y < clip.y + clip.w)
			(run[0]->LayerId >= kPopupLayer ? above : below).push_back(rect);
	};
	const auto end = [&]() {
		// All of it, or what of it is in one colour.
		if (!run.empty())
			take(0, run.size());
		for (size_t from = 0, to = 0; from < run.size(); from = to)
		{
			while (to < run.size() && run[to]->Tint == run[from]->Tint)
				to++;
			if (to - from < run.size())
				take(from, to);
		}
		run.clear();
		height = 0.0f;
	};
	for (const DrawElement& e : list.Elements)
	{
		if (e.Kind != DrawElementKind::Text || e.Codepoint == 0)
			continue;
		if (!run.empty() && !GoesOn(*run.back(), e, std::max(height, e.Size.y)))
			end();
		if (IsIcon(e.Codepoint))
		{
			end();
			continue;
		}
		run.push_back(&e);
		height = std::max(height, e.Size.y);
	}
	end();
	above.insert(above.end(), below.begin(), below.end());
	return nth >= 0 && nth < (int)above.size() ? std::optional(above[(size_t)nth]) : std::nullopt;
}

} // namespace wisp
