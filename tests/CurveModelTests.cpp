#include "hamr/test.h"
#include "Wisp/Curve/CurveModels.h"

#include <cmath>

namespace wisp_curve_tests {

	using namespace wisp::curve;

	TEST_CASE("curve model: keys stay in time order and the selection follows its key")
	{
		CurveModel model;
		model.SetKeys({ { 0.8f, 2.0f }, { 0.1f, 0.0f } });
		CHECK(model.Keys()[0].Time == 0.1f);
		const int added = model.AddKey(0.5f, 1.0f);
		CHECK(added == 1);
		CHECK(model.Selected() == 1);
		// Dragged past its right neighbour: it moves after it, still selected.
		const int moved = model.MoveKey(1, 0.9f, 1.5f);
		CHECK(moved == 2);
		CHECK(model.Selected() == 2);
		CHECK(model.Keys()[2].Value == 1.5f);
		// Time stays within 0..1.
		model.MoveKey(2, 3.0f, 1.5f);
		CHECK(model.Keys()[2].Time == 1.0f);
		// Moving another key past the selected one keeps the selection on it.
		model.Select(0);
		model.MoveKey(2, 0.0f, 9.0f);
		CHECK(model.Selected() == 1);
		CHECK(model.Keys()[1].Time == 0.1f);
		model.Select(2);
		model.RemoveKey(0);
		CHECK(model.Keys().size() == 2);
		CHECK(model.Selected() == 1);
		model.RemoveKey(1);
		CHECK(model.Selected() == -1);
	}

	TEST_CASE("curve model: an added key keeps the curve's shape there")
	{
		CurveModel model;
		model.SetKeys({ { 0.0f, 0.0f, 0.0f, 0.0f, tmath::CurveInterp::Linear }, { 1.0f, 2.0f } });
		const float before = model.Evaluate(0.25f);
		model.AddKey(0.5f, model.Evaluate(0.5f));
		CHECK(std::abs(model.Keys()[1].OutTangent - 2.0f) < 0.01f);
		CHECK(std::abs(model.Evaluate(0.25f) - before) < 0.02f);
	}

	TEST_CASE("curve view: pixels and values map both ways; slopes round-trip through a handle")
	{
		CurveView view;
		view.Origin = { 10.0f, 20.0f };
		view.Size = { 200.0f, 100.0f };
		view.Range = { -1.0f, 1.0f };
		const glm::vec2 p = view.ToPixels(0.5f, 0.0f);
		CHECK(p.x == 110.0f);
		CHECK(p.y == 70.0f);
		const glm::vec2 back = view.FromPixels(p);
		CHECK(std::abs(back.x - 0.5f) < 1.0e-6f);
		CHECK(std::abs(back.y) < 1.0e-6f);
		tmath::CurveKey key{ 0.5f, 0.0f, 1.5f, 1.5f };
		const glm::vec2 handle = SlopeHandle(view, key);
		CHECK(std::abs(SlopeFromHandle(view, key, handle) - 1.5f) < 1.0e-3f);
		// The handle on the other side gives the same slope.
		CHECK(std::abs(SlopeFromHandle(view, key, 2.0f * p - handle) - 1.5f) < 1.0e-3f);
	}

	TEST_CASE("curve hit test: the nearest key, then the selected key's slope handles")
	{
		CurveModel model;
		model.SetKeys({ { 0.0f, 0.0f }, { 1.0f, 1.0f } });
		CurveView view;
		view.Size = { 100.0f, 100.0f };
		CurveHit hit = HitTest(model, view, view.ToPixels(1.0f, 1.0f) + glm::vec2(3.0f, 0.0f));
		CHECK(hit.What == CurveHit::Kind::Key);
		CHECK(hit.Index == 1);
		CHECK(HitTest(model, view, { 50.0f, 50.0f }).What == CurveHit::Kind::None);
		model.Select(0);
		hit = HitTest(model, view, SlopeHandle(view, model.Keys()[0]));
		CHECK(hit.What == CurveHit::Kind::Slope);
		CHECK(hit.Index == 0);
	}

	TEST_CASE("curve model: the value range covers the curve with a margin, at least the minimum")
	{
		CurveModel model;
		glm::vec2 range = model.ValueRange();
		CHECK(range.x < 0.0f);
		CHECK(range.y > 1.0f);
		model.SetKeys({ { 0.0f, 5.0f }, { 1.0f, 5.0f } });
		range = model.ValueRange(1.0f);
		CHECK(range.x < 4.5f);
		CHECK(range.y > 5.5f);
	}

	TEST_CASE("gradient model: stops in order, an added stop keeps the colour, hit by its marker")
	{
		GradientModel model;
		model.SetStops({ { 1.0f, { 0.0f, 0.0f, 1.0f, 1.0f } }, { 0.0f, { 1.0f, 0.0f, 0.0f, 1.0f } } });
		CHECK(model.Stops()[0].Colour.r == 1.0f);
		const int added = model.AddStop(0.5f);
		CHECK(added == 1);
		CHECK(model.Stops()[1].Colour == glm::vec4(0.5f, 0.0f, 0.5f, 1.0f));
		const int moved = model.MoveStop(1, 0.95f);
		CHECK(moved == 1);
		CHECK(model.Selected() == 1);
		model.MoveStop(0, 0.99f);
		CHECK(model.Selected() == 0); // the selected stop moved down one place
		CHECK(model.HitTest(0.0f, 200.0f, 199.0f) == 2);
		CHECK(model.HitTest(0.0f, 200.0f, 100.0f) == -1);
		model.SetColour(2, glm::vec4(0.25f));
		CHECK(model.Stops()[2].Colour == glm::vec4(0.25f));
	}

} // namespace wisp_curve_tests
