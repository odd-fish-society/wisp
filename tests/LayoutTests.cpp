// The layout panels and the scale box, without a window: arranged and painted
// directly.

#include "Wisp/Components/Layout.h"
#include "Wisp/Components/ScaleBox.h"
#include "Wisp/Components/ScrollBox.h"

#include "hamr/test.h"

#include <memory>

namespace wisp::layout_tests {

	// A box of a set size that paints itself.
	class Block : public Widget
	{
	public:
		explicit Block(glm::vec2 size) : m_Size(size) {}
		glm::vec2 ComputeDesiredSize() const override { return m_Size; }
		void ArrangeChildren(const Geometry&, ArrangedChildren&) const override {}
		int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& out, int layer, const WidgetStyleContext&) const override
		{
			out.AddBox(layer, geom.LocalToAbsolute({ 0, 0 }), geom.LocalSize, glm::vec4(1.0f), args.InheritedClipIndex);
			return layer;
		}
	private:
		glm::vec2 m_Size;
	};

	std::unique_ptr<Widget> MakeBlock(float w, float h) { return std::make_unique<Block>(glm::vec2(w, h)); }

	struct Rect { float X, Y, W, H; bool operator==(const Rect&) const = default; };

	std::vector<Rect> Arranged(const Widget& panel, glm::vec2 size)
	{
		panel.SetCachedDesiredSize(panel.ComputeDesiredSize());
		Geometry geom;
		geom.LocalSize = size;
		ArrangedChildren out;
		panel.ArrangeChildren(geom, out);
		std::vector<Rect> rects;
		for (const ArrangedChild& child : out)
		{
			const glm::vec2 at = child.Geom.LocalToAbsolute({ 0, 0 });
			rects.push_back({ at.x, at.y, child.Geom.LocalSize.x, child.Geom.LocalSize.y });
		}
		return rects;
	}

	TEST_CASE("wisp layout: a line puts its children one after another with a gap")
	{
		LineLayout line(true);
		line.SetGap(10.0f);
		line.AddChild(MakeBlock(50, 20));
		LayoutSlot middle;
		middle.Align.H = HAlign::Center;
		middle.Space = { 1, 2, 3, 4 };
		line.AddChild(MakeBlock(30, 20), middle);
		CHECK(line.ComputeDesiredSize() == glm::vec2(50.0f, 56.0f));
		CHECK(Arranged(line, { 104, 200 }) == std::vector<Rect>{ { 0, 0, 104, 20 }, { 36, 32, 30, 20 } });
	}

	TEST_CASE("wisp layout: what fills shares the room that is left, within its limits")
	{
		LineLayout line(false);
		LayoutSlot one, two, limited;
		one.Fill = 1.0f;
		two.Fill = 2.0f;
		line.AddChild(MakeBlock(40, 10));
		line.AddChild(MakeBlock(5, 10), one);
		line.AddChild(MakeBlock(5, 10), two);
		CHECK(Arranged(line, { 100, 10 }) == std::vector<Rect>{ { 0, 0, 40, 10 }, { 40, 0, 20, 10 }, { 60, 0, 40, 10 } });
		limited = two;
		limited.MaxSize.x = 10.0f;
		line.SetSlot(2, limited);
		CHECK(Arranged(line, { 100, 10 }) == std::vector<Rect>{ { 0, 0, 40, 10 }, { 40, 0, 50, 10 }, { 90, 0, 10, 10 } });
	}

	TEST_CASE("wisp layout: layers hold their children to the sides")
	{
		LayerLayout layers;
		LayoutSlot corner, across;
		corner.Align = { HAlign::Right, VAlign::Bottom };
		corner.Space = { 0, 0, 5, 6 };
		corner.Size.x = 30.0f;
		across.Align = { HAlign::Fill, VAlign::Top };
		across.Space = { 10, 0, 10, 0 };
		layers.AddChild(MakeBlock(20, 20), corner);
		layers.AddChild(MakeBlock(20, 20), across);
		CHECK(Arranged(layers, { 100, 100 }) == std::vector<Rect>{ { 65, 74, 30, 20 }, { 10, 0, 80, 20 } });
	}

	TEST_CASE("wisp layout: a grid has equal columns and rows as high as their highest child")
	{
		GridLayout grid;
		grid.SetColumns(2);
		grid.SetGap({ 10, 4 });
		grid.AddChild(MakeBlock(10, 10));
		grid.AddChild(MakeBlock(30, 20));
		grid.AddChild(MakeBlock(10, 10));
		CHECK(grid.ComputeDesiredSize() == glm::vec2(70.0f, 34.0f));
		CHECK(Arranged(grid, { 110, 40 }) == std::vector<Rect>{ { 0, 0, 50, 20 }, { 60, 0, 50, 20 }, { 0, 24, 50, 10 } });
	}

	TEST_CASE("wisp layout: children are put in, moved and taken out")
	{
		LineLayout line(true);
		Widget* first = line.AddChild(MakeBlock(1, 1));
		Widget* second = line.AddChild(MakeBlock(2, 2));
		Widget* between = line.InsertChild(1, MakeBlock(3, 3));
		CHECK(line.IndexOf(between) == 1);
		line.MoveChild(0, 2);
		CHECK(line.GetChild(0) == between);
		CHECK(line.GetChild(1) == second);
		CHECK(line.GetChild(2) == first);
		const std::unique_ptr<Widget> taken = line.ReleaseChild(1);
		CHECK(taken.get() == second);
		CHECK(taken->GetParent() == nullptr);
		CHECK(line.GetChildCount() == 2);
		CHECK(line.IndexOf(second) == 2);
	}

	TEST_CASE("wisp layout: opacity and being disabled fade a child and all in it")
	{
		LayerLayout layers;
		LayoutSlot half;
		half.Opacity = 0.5f;
		layers.AddChild(MakeBlock(10, 10), half);
		layers.AddChild(MakeBlock(10, 10))->SetEnabled(false);
		Geometry geom;
		geom.LocalSize = { 10, 10 };
		layers.SetCachedDesiredSize(layers.ComputeDesiredSize());
		DrawList drawn;
		layers.OnPaint({}, geom, drawn, 0, {});
		REQUIRE(drawn.Elements.size() == 2);
		CHECK(drawn.Elements[0].Tint.a == 0.5f);
		CHECK(drawn.Elements[1].Tint.a == kDisabledOpacity);
		CHECK_FALSE(layers.GetChild(1)->IsEnabledInTree());
	}

	TEST_CASE("wisp scale box: the child is laid out in its own space and seen scaled")
	{
		auto inner = std::make_unique<LayerLayout>();
		LayoutSlot corner;
		corner.Align = { HAlign::Right, VAlign::Bottom };
		Widget* block = inner->AddChild(MakeBlock(20, 10), corner);
		LayerLayout* layers = inner.get();
		layers->SetClipping(Clipping::ClipToBounds);
		ScaleBox box;
		box.SetScale(0.5f);
		box.SetChild(std::move(inner));
		CHECK(box.ComputeDesiredSize() == glm::vec2(10.0f, 5.0f));
		Geometry geom = Geometry().MakeChild({ 100, 50 }, { 60, 40 });
		DrawList drawn;
		const int clip = drawn.PushClip({ 0, 0, 1000, 1000 });
		PaintArgs args;
		args.InheritedClipIndex = clip;
		box.OnPaint(args, geom, drawn, 0, {});
		REQUIRE(drawn.Elements.size() == 1);
		CHECK(drawn.Elements[0].Position == glm::vec2(150.0f, 85.0f));
		CHECK(drawn.Elements[0].Size == glm::vec2(10.0f, 5.0f));
		CHECK(drawn.ClipRects.back() == glm::vec4(100, 50, 60, 40));
		// A point on the window is where the child sees it, and back.
		const glm::vec2 seen = box.ToChildSpace({ 150, 85 });
		CHECK(seen == glm::vec2(200.0f, 120.0f));
		CHECK(box.FromChildSpace(seen) == glm::vec2(150.0f, 85.0f));
		ArrangedChildren kids, blocks;
		box.ArrangeChildren(geom, kids);
		layers->ArrangeChildren(kids[0].Geom, blocks);
		CHECK(blocks[0].Geom.IsUnderLocation(seen));
		(void)block;
	}

	TEST_CASE("wisp scroll box: a widget is brought into view, no further than it takes")
	{
		ScrollBox box;
		auto line = std::make_unique<LineLayout>(true);
		std::vector<const Widget*> rows;
		for (int i = 0; i < 10; i++)
			rows.push_back(line->AddChild(MakeBlock(50, 20)));
		box.SetFitWidth(true).SetFitContent(true);
		box.SetChild(std::move(line));
		const auto paint = [&] {
			box.SetCachedDesiredSize(box.ComputeDesiredSize());
			Geometry geom;
			geom.LocalSize = { 60, 50 };
			DrawList list;
			box.OnPaint({}, geom, list, 0, {});
			return box.GetScrollY();
		};
		const auto shown = [&](const Widget* row) {
			ScrollBox::Reveal(*row);
			return paint();
		};
		CHECK(shown(rows[1]) == 0.0f);
		CHECK(shown(rows[4]) == 50.0f);
		CHECK(shown(rows[3]) == 50.0f); // it is seen already
		CHECK(shown(rows[9]) == 150.0f);
		CHECK(shown(rows[2]) == 40.0f);
		// One that is gone by then is no matter.
		box.ScrollIntoView(rows[9]);
		box.SetChild(MakeBlock(50, 200));
		CHECK(paint() == 40.0f);
	}

}
