#pragma once

// The editing models behind the curve and gradient editors: keys and stops
// kept in time order, the selection carried across a reorder, the mapping
// between a curve's time and value and the widget's pixels, and the hit
// tests. No widget, no font, no application: the editors paint and route
// input over these, and the tests drive them directly.

#include <tmath/Curve.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace wisp::curve {

	// Where the selection lands when the item at `from` moves to `to`: on
	// the moved item if it was the one selected, else on the same item,
	// shifted by the removal and the insertion around it.
	inline int FollowMove(int selected, int from, int to, bool movedWasSelected)
	{
		if (movedWasSelected)
			return to;
		if (selected < 0)
			return selected;
		if (selected > from)
			selected--;
		if (selected >= to)
			selected++;
		return selected;
	}

	// A curve's keys and the key selected (-1: none).
	class CurveModel
	{
	public:
		// The keys, in time order.
		const std::vector<tmath::CurveKey>& Keys() const { return m_Keys; }
		// The selected key's index (-1: none).
		int Selected() const { return m_Selected; }
		// Selects a key (-1 or an index out of range: none).
		void Select(int index) { m_Selected = index >= 0 && index < (int)m_Keys.size() ? index : -1; }

		// Replaces the keys (sorted here; the selection is cleared).
		void SetKeys(std::vector<tmath::CurveKey> keys)
		{
			m_Keys = std::move(keys);
			std::stable_sort(m_Keys.begin(), m_Keys.end(), [](const tmath::CurveKey& a, const tmath::CurveKey& b) { return a.Time < b.Time; });
			m_Selected = -1;
		}

		// Adds a key at (time, value) with the curve's own slope there (so
		// the curve keeps its shape), selected. Returns its index.
		int AddKey(float time, float value)
		{
			tmath::CurveKey key;
			key.Time = std::clamp(time, 0.0f, 1.0f);
			key.Value = value;
			const float e = 1.0e-3f;
			if (!m_Keys.empty())
			{
				const float slope = (tmath::EvaluateCurve(m_Keys.data(), m_Keys.size(), key.Time + e)
					- tmath::EvaluateCurve(m_Keys.data(), m_Keys.size(), key.Time - e)) / (2.0f * e);
				key.InTangent = slope;
				key.OutTangent = slope;
			}
			auto at = std::upper_bound(m_Keys.begin(), m_Keys.end(), key.Time, [](float t, const tmath::CurveKey& k) { return t < k.Time; });
			m_Selected = (int)(at - m_Keys.begin());
			m_Keys.insert(at, key);
			return m_Selected;
		}

		// Removes a key (the selection moves off it).
		void RemoveKey(int index)
		{
			if (index < 0 || index >= (int)m_Keys.size())
				return;
			m_Keys.erase(m_Keys.begin() + index);
			if (m_Selected == index)
				m_Selected = -1;
			else if (m_Selected > index)
				m_Selected--;
		}

		// Moves a key; it may pass its neighbours, and the selection follows
		// it to its new place. Returns its new index.
		int MoveKey(int index, float time, float value)
		{
			if (index < 0 || index >= (int)m_Keys.size())
				return index;
			tmath::CurveKey key = m_Keys[index];
			key.Time = std::clamp(time, 0.0f, 1.0f);
			key.Value = value;
			const bool wasSelected = m_Selected == index;
			m_Keys.erase(m_Keys.begin() + index);
			auto at = std::upper_bound(m_Keys.begin(), m_Keys.end(), key.Time, [](float t, const tmath::CurveKey& k) { return t < k.Time; });
			const int moved = (int)(at - m_Keys.begin());
			m_Keys.insert(at, key);
			m_Selected = FollowMove(m_Selected, index, moved, wasSelected);
			return moved;
		}

		// Sets both slopes of a key (a smooth key: in and out stay equal).
		void SetSlope(int index, float slope)
		{
			if (index < 0 || index >= (int)m_Keys.size())
				return;
			m_Keys[index].InTangent = slope;
			m_Keys[index].OutTangent = slope;
		}

		// Sets how the curve leaves a key.
		void SetInterp(int index, tmath::CurveInterp interp)
		{
			if (index >= 0 && index < (int)m_Keys.size())
				m_Keys[index].Interp = interp;
		}

		// The curve's value at a time.
		float Evaluate(float time) const { return tmath::EvaluateCurve(m_Keys.data(), m_Keys.size(), time); }

		// The value range a view should show: the keys' values and the
		// curve between them, with a margin; never thinner than `minimum`.
		glm::vec2 ValueRange(float minimum = 1.0f) const
		{
			float lo = 0.0f, hi = 1.0f;
			if (!m_Keys.empty())
			{
				lo = hi = m_Keys[0].Value;
				for (int i = 0; i <= 64; i++)
				{
					const float v = Evaluate((float)i / 64.0f);
					lo = std::min(lo, v);
					hi = std::max(hi, v);
				}
			}
			if (hi - lo < minimum)
			{
				const float mid = 0.5f * (lo + hi);
				lo = mid - 0.5f * minimum;
				hi = mid + 0.5f * minimum;
			}
			const float margin = 0.1f * (hi - lo);
			return { lo - margin, hi + margin };
		}

	private:
		std::vector<tmath::CurveKey> m_Keys;
		int m_Selected = -1;
	};

	// The mapping between a curve's (time, value) and a rectangle's pixels:
	// time 0..1 across, the value range up (screen y grows down).
	struct CurveView
	{
		glm::vec2 Origin{ 0.0f }; // the rectangle's top-left (pixels)
		// The rectangle's size (pixels).
		glm::vec2 Size{ 1.0f };
		glm::vec2 Range{ 0.0f, 1.0f }; // the value at the bottom, at the top

		// The pixel where a time and value sit.
		glm::vec2 ToPixels(float time, float value) const
		{
			const float v = (value - Range.x) / std::max(Range.y - Range.x, 1.0e-6f);
			return { Origin.x + time * Size.x, Origin.y + (1.0f - v) * Size.y };
		}

		// The time and value at a pixel.
		glm::vec2 FromPixels(const glm::vec2& p) const
		{
			const float t = (p.x - Origin.x) / std::max(Size.x, 1.0f);
			const float v = 1.0f - (p.y - Origin.y) / std::max(Size.y, 1.0f);
			return { t, Range.x + v * (Range.y - Range.x) };
		}

		// A slope (value per time) as a screen direction, and back.
		float PixelsPerValue() const { return Size.y / std::max(Range.y - Range.x, 1.0e-6f); }
	};

	// What a point hits: a key, a key's slope handle, or nothing.
	struct CurveHit
	{
		// A key, a slope handle, or nothing.
		enum class Kind { None, Key, Slope };
		// What the point hit.
		Kind What = Kind::None;
		// The key it belongs to (-1: none).
		int Index = -1;
	};

	// The length, in pixels, of a selected key's slope handles.
	inline constexpr float kSlopeHandlePixels = 28.0f;

	// Where a key's slope handle sits (the out side), `radius` pixels from
	// the key along its slope as the view draws it.
	inline glm::vec2 SlopeHandle(const CurveView& view, const tmath::CurveKey& key, float radius = kSlopeHandlePixels)
	{
		glm::vec2 direction{ view.Size.x, -key.OutTangent * view.PixelsPerValue() };
		const float length = glm::length(direction);
		direction = length > 0.0f ? direction / length : glm::vec2(1.0f, 0.0f);
		return view.ToPixels(key.Time, key.Value) + direction * radius;
	}

	// The slope a dragged handle point gives (handles on either side give
	// the same slope).
	inline float SlopeFromHandle(const CurveView& view, const tmath::CurveKey& key, const glm::vec2& point)
	{
		const glm::vec2 centre = view.ToPixels(key.Time, key.Value);
		glm::vec2 d = point - centre;
		if (d.x < 0.0f)
			d = -d;
		const float dt = std::max(d.x, 1.0e-3f) / std::max(view.Size.x, 1.0f);
		const float dv = -d.y / view.PixelsPerValue();
		return dv / dt;
	}

	// The nearest key within `radius` pixels, else the selected key's slope
	// handle, else nothing.
	inline CurveHit HitTest(const CurveModel& model, const CurveView& view, const glm::vec2& point, float radius = 6.0f)
	{
		CurveHit hit;
		float best = radius * radius;
		const auto& keys = model.Keys();
		for (int i = 0; i < (int)keys.size(); i++)
		{
			const glm::vec2 d = view.ToPixels(keys[i].Time, keys[i].Value) - point;
			const float d2 = glm::dot(d, d);
			if (d2 <= best)
			{
				best = d2;
				hit = { CurveHit::Kind::Key, i };
			}
		}
		if (hit.What == CurveHit::Kind::None && model.Selected() >= 0)
		{
			const tmath::CurveKey& key = keys[model.Selected()];
			const glm::vec2 out = SlopeHandle(view, key);
			const glm::vec2 in = 2.0f * view.ToPixels(key.Time, key.Value) - out;
			for (const glm::vec2& handle : { out, in })
			{
				const glm::vec2 d = handle - point;
				if (glm::dot(d, d) <= radius * radius)
					hit = { CurveHit::Kind::Slope, model.Selected() };
			}
		}
		return hit;
	}

	// A gradient's stops and the stop selected (-1: none).
	class GradientModel
	{
	public:
		// The stops, in time order.
		const std::vector<tmath::GradientStop>& Stops() const { return m_Stops; }
		// The selected stop's index (-1: none).
		int Selected() const { return m_Selected; }
		// Selects a stop (-1 or an index out of range: none).
		void Select(int index) { m_Selected = index >= 0 && index < (int)m_Stops.size() ? index : -1; }

		// Replaces the stops (sorted here; the selection is cleared).
		void SetStops(std::vector<tmath::GradientStop> stops)
		{
			m_Stops = std::move(stops);
			std::stable_sort(m_Stops.begin(), m_Stops.end(), [](const tmath::GradientStop& a, const tmath::GradientStop& b) { return a.Time < b.Time; });
			m_Selected = -1;
		}

		// Adds a stop at a time with the gradient's colour there (the
		// gradient looks the same until it is changed), selected.
		int AddStop(float time)
		{
			tmath::GradientStop stop;
			stop.Time = std::clamp(time, 0.0f, 1.0f);
			stop.Colour = Evaluate(stop.Time);
			auto at = std::upper_bound(m_Stops.begin(), m_Stops.end(), stop.Time, [](float t, const tmath::GradientStop& s) { return t < s.Time; });
			m_Selected = (int)(at - m_Stops.begin());
			m_Stops.insert(at, stop);
			return m_Selected;
		}

		// Removes a stop (the selection moves off it).
		void RemoveStop(int index)
		{
			if (index < 0 || index >= (int)m_Stops.size())
				return;
			m_Stops.erase(m_Stops.begin() + index);
			if (m_Selected == index)
				m_Selected = -1;
			else if (m_Selected > index)
				m_Selected--;
		}

		// Moves a stop to a time; it may pass its neighbours, and the selection stays on the same stop. Returns its new index.
		int MoveStop(int index, float time)
		{
			if (index < 0 || index >= (int)m_Stops.size())
				return index;
			tmath::GradientStop stop = m_Stops[index];
			stop.Time = std::clamp(time, 0.0f, 1.0f);
			const bool wasSelected = m_Selected == index;
			m_Stops.erase(m_Stops.begin() + index);
			auto at = std::upper_bound(m_Stops.begin(), m_Stops.end(), stop.Time, [](float t, const tmath::GradientStop& s) { return t < s.Time; });
			const int moved = (int)(at - m_Stops.begin());
			m_Stops.insert(at, stop);
			m_Selected = FollowMove(m_Selected, index, moved, wasSelected);
			return moved;
		}

		// Sets a stop's colour and alpha.
		void SetColour(int index, const glm::vec4& colour)
		{
			if (index >= 0 && index < (int)m_Stops.size())
				m_Stops[index].Colour = colour;
		}

		// The gradient's colour and alpha at a time.
		glm::vec4 Evaluate(float time) const { return tmath::EvaluateGradient(m_Stops.data(), m_Stops.size(), time); }

		// The stop whose marker (at its time across `width` pixels from x0)
		// is within `radius` pixels of x; -1 for none.
		int HitTest(float x0, float width, float x, float radius = 6.0f) const
		{
			int hit = -1;
			float best = radius;
			for (int i = 0; i < (int)m_Stops.size(); i++)
			{
				const float d = std::abs(x0 + m_Stops[i].Time * width - x);
				if (d <= best)
				{
					best = d;
					hit = i;
				}
			}
			return hit;
		}

	private:
		std::vector<tmath::GradientStop> m_Stops;
		int m_Selected = -1;
	};

} // namespace wisp::curve
