// The glyph atlas packs every size it is asked for without writing past
// its buffer - a code editor's zoom rasterizes each size anew, and a
// tall glyph on a shelf near the atlas bottom was written past it (a
// SIGABRT under the dev build's bounds assertions). The test bakes a
// real face at every zoom size and beyond, through the growth and the
// recycle at the maximum size.

#include "hamr/test.h"
#include "Wisp/Components/EditableText.h"
#include "Wisp/Components/TextBlock.h"
#include "Wisp/DrawList.h"
#include "Wisp/Composites/PopupMenu.h"
#include "Wisp/FindWords.h"
#include "Wisp/FontCache.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

TEST_CASE("wisp font cache: every size packs inside the atlas - growth, then the recycle at the maximum")
{
	// Beside this file, named as the build named it: absolute in Wisp's
	// own build, relative to the directory the suite runs from in a host's.
	const std::filesystem::path path = std::filesystem::path(__FILE__).parent_path() / "fonts" / "AdwaitaMono-Regular.ttf";
	std::ifstream in(path, std::ios::binary);
	REQUIRE_MESSAGE(in, "the test face is missing: " << path.string());
	const std::vector<uint8_t> ttf((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

	// The glyphs rasterize at the cache's UI scale, 1 unless the host sets it.
	wisp::FontCache cache;
	REQUIRE(cache.GetUiScale() == hamr::test::Approx(1.0f));
	const wisp::FontHandle font = cache.AddFont(ttf.data(), ttf.size());
	int missing = 0, outside = 0;
	auto bake = [&](uint32_t cp, float size) {
		const wisp::GlyphInfo* glyph = cache.GetGlyph(font, cp, size);
		if (!glyph)
			missing++;
		else if (glyph->AtlasU1 > 1.0f || glyph->AtlasV1 > 1.0f)
			outside++; // packed past the atlas edge (its pixels were written past the buffer)
	};
	// Small and large sizes interleaved in a fixed pseudo-random order
	// (a deterministic LCG), so a shelf of small glyphs near the bottom is
	// followed by a tall one, through the growth and past the maximum.
	uint32_t state = 12345u;
	auto next = [&]() { state = state * 1664525u + 1013904223u; return state >> 8; };
	for (int i = 0; i < 40000; i++)
	{
		const uint32_t cp = 33u + next() % 94u;
		const float size = (next() % 4u == 0u) ? 40.0f + (float)(next() % 160u) : 8.0f + (float)(next() % 25u) + 0.25f * (float)(next() % 4u);
		bake(cp, size);
	}
	CHECK(missing == 0);
	CHECK(outside == 0);
	CHECK(cache.GetAtlasWidth() <= 4096u);
}

namespace {

	std::vector<uint8_t> TestFace()
	{
		std::ifstream in(std::filesystem::path(__FILE__).parent_path() / "fonts" / "AdwaitaMono-Regular.ttf", std::ios::binary);
		return { std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
	}

}

TEST_CASE("wisp font cache: a scaled word's letters stand on one line")
{
	const std::vector<uint8_t> ttf = TestFace();
	wisp::FontCache cache;
	const wisp::FontHandle font = cache.AddFont(ttf.data(), ttf.size());
	for (const float scale : { 0.26f, 0.5f, 0.73f, 1.37f })
	{
		cache.SetPaintScale(scale);
		wisp::DrawList drawn;
		// (x and z stand on the line, with nothing below it.)
		for (const uint32_t letter : { 'x', 'H', 'z', 'T' })
			wisp::AddGlyph(drawn, 0, { 301.0f, 217.0f }, *cache.GetGlyph(font, letter, 44.0f), glm::vec4(1.0f), -1);
		drawn.ScaleFrom(0, 0, { 100.0f, 50.0f }, scale);
		for (const wisp::DrawElement& each : drawn.Elements)
		{
			INFO("scale " << scale);
			CHECK(each.Position == glm::round(each.Position));
			CHECK(std::abs(each.Position.y + each.Size.y - drawn.Elements[0].Position.y - drawn.Elements[0].Size.y) < 0.01f);
		}
	}
}

TEST_CASE("wisp editable text: words too long for the field stay inside it")
{
	const std::vector<uint8_t> ttf = TestFace();
	wisp::FontCache cache;
	const wisp::FontHandle font = cache.AddFont(ttf.data(), ttf.size());
	wisp::EditableText field(&cache, font, 14.0f, "a long line of words");
	const wisp::Geometry geom = wisp::Geometry().MakeChild({ 40.0f, 30.0f }, { 60.0f, 24.0f });
	wisp::DrawList drawn;
	field.OnPaint({}, geom, drawn, 0, {});
	REQUIRE(drawn.Elements.size() > 3);
	for (size_t i = 1; i < drawn.Elements.size(); i++)
	{
		REQUIRE(drawn.Elements[i].ClipIndex >= 0);
		const glm::vec4 clip = drawn.ClipRects[(size_t)drawn.Elements[i].ClipIndex];
		CHECK(clip.x >= 40.0f);
		CHECK(clip.x + clip.z <= 100.0f);
	}
}

TEST_CASE("wisp find words: what is read on the interface is where it was painted")
{
	const std::vector<uint8_t> ttf = TestFace();
	wisp::FontCache cache;
	const wisp::FontHandle font = cache.AddFont(ttf.data(), ttf.size());
	wisp::DrawList drawn;
	const auto paint = [&](const char* words, glm::vec2 at, int layer, int clip) {
		wisp::TextBlock block(&cache, font, 14.0f, words);
		wisp::PaintArgs args;
		args.InheritedClipIndex = clip;
		block.OnPaint(args, wisp::Geometry().MakeChild(at, { 200.0f, 20.0f }), drawn, layer, {});
	};
	const int seen = drawn.PushClip({ 0, 0, 400, 300 });
	paint("Text", { 10, 10 }, 1, seen);
	paint("Text field", { 10, 40 }, 1, seen);
	paint("Text", { 10, 70 }, 1, seen);
	paint("Text", { 10, 500 }, 1, seen); // scrolled away
	paint("Text", { 90, 120 }, 10001, -1);
	const auto y = [&](const char* words, int nth) {
		const std::optional<wisp::WordsRect> found = wisp::FindWords(drawn, words, nth);
		return found ? (int)(found->Centre().y / 10.0f) * 10 : -1;
	};
	CHECK(y("Text", 0) == 120);
	CHECK(y("Text", 1) == 10);
	CHECK(y("Text", 2) == 70);
	CHECK(y("Text", 3) == -1);
	CHECK(y("Text field", 0) == 40);
	CHECK(y("field", 0) == -1);
	// A name with something said about it in another colour right after it.
	wisp::popupmenu::PaintRun(drawn, &cache, font, 14.0f, { 10.0f, 160.0f }, "Button", glm::vec4(1.0f), 1, seen);
	wisp::popupmenu::PaintRun(drawn, &cache, font, 14.0f, { 68.0f, 160.0f }, "Fly it", glm::vec4(0.5f), 1, seen);
	CHECK(y("Button", 0) == 150);
	CHECK(y("Fly it", 0) == 150);
}
