#pragma once

#include "Wisp/Core.h"
#include "Wisp/Application.h"
#include "Wisp/StyleTokens.h"
#include "Wisp/DrawList.h"
#include "Wisp/Curve/CurveModels.h"

#include <chrono>
#include <functional>
#include <vector>

namespace wisp {

// ---- CurveEditor -------------------------------------------------------------
//
// Edits a curve over 0..1 (tmath::CurveKey): the curve drawn through its
// keys, the keys as handles, the selected key's slope as a handle on each
// side. Drag a key to move it (it may pass its neighbours), drag a slope
// handle to tilt the curve through the key, double-click or right-click
// empty space to add a key, right-click a key or press Delete to remove the
// selected one. The view fits the curve's values, held still while a drag
// runs. The host gets every change while a drag runs (OnEdited) and the
// finished edit once (OnCommitted: one undo step).

// Edits a curve over 0..1: drag keys and their slopes, add keys with a double-click or a right-click, remove them with a right-click or Delete.
class CurveEditor : public Widget
{
public:
	// The widget's type name.
	WISP_WIDGET_TYPE(CurveEditor)

	using KeysCallback = std::function<void(const std::vector<tmath::CurveKey>&)>;

	// An empty editor; set its keys with SetKeys.
	CurveEditor() { SetSupportsFocus(true); }

	// Shows these keys (sorted; the selection is cleared).
	void SetKeys(std::vector<tmath::CurveKey> keys) { m_Model.SetKeys(std::move(keys)); }
	// The keys as edited, in time order.
	const std::vector<tmath::CurveKey>& GetKeys() const { return m_Model.Keys(); }
	// The editing model (the keys and the selection).
	const curve::CurveModel& GetModel() const { return m_Model; }
	// Called with the keys on every change while a drag runs.
	void SetOnEdited(KeysCallback cb) { m_OnEdited = std::move(cb); }
	// Called with the keys once a change is finished (one undo step for the host).
	void SetOnCommitted(KeysCallback cb) { m_OnCommitted = std::move(cb); }
	// The height the editor asks for, in pixels (96 by default).
	void SetDesiredHeight(float height) { m_Height = height; InvalidateLayout(); }

	// The editor's size: as wide as it is given, SetDesiredHeight tall.
	glm::vec2 ComputeDesiredSize() const override { return { 160.0f, m_Height }; }
	// The editor has no child widgets.
	void ArrangeChildren(const Geometry&, ArrangedChildren&) const override {}

	// Paints the grid, the curve, the keys and the selected key's slope handles.
	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext&) const override
	{
		const int clip = args.InheritedClipIndex;
		const glm::vec2 absPos = geom.LocalToAbsolute({ 0, 0 });
		const glm::vec2 size = geom.LocalSize;
		const float radii[4] = { 3, 3, 3, 3 };
		drawList.AddRoundedBox(layerId, absPos, size, tokens::Field, radii, 1.0f, IsFocused() ? tokens::Accent : tokens::Border, clip);

		m_View.Origin = absPos + glm::vec2(kInset);
		m_View.Size = glm::max(size - glm::vec2(2.0f * kInset), glm::vec2(1.0f));
		if (m_Drag == DragKind::None)
			m_View.Range = m_Model.ValueRange();

		// The grid: quarters of the time, and the zero line when in view.
		for (int i = 0; i <= 4; i++)
		{
			const float x = m_View.Origin.x + m_View.Size.x * (float)i / 4.0f;
			drawList.AddLine(layerId + 1, { x, m_View.Origin.y }, { x, m_View.Origin.y + m_View.Size.y }, 1.0f, tokens::Border, clip);
		}
		if (m_View.Range.x < 0.0f && m_View.Range.y > 0.0f)
		{
			const float y = m_View.ToPixels(0.0f, 0.0f).y;
			drawList.AddLine(layerId + 1, { m_View.Origin.x, y }, { m_View.Origin.x + m_View.Size.x, y }, 1.0f, tokens::BorderStrong, clip);
		}

		// The curve.
		std::vector<glm::vec2> points;
		points.reserve(kSamples + 1);
		for (int i = 0; i <= kSamples; i++)
		{
			const float t = (float)i / (float)kSamples;
			points.push_back(m_View.ToPixels(t, m_Model.Keys().empty() ? 1.0f : m_Model.Evaluate(t)));
		}
		drawList.AddPolyline(layerId + 2, points, 1.5f, tokens::Accent, clip);

		// The selected key's slope, then the keys.
		const auto& keys = m_Model.Keys();
		if (m_Model.Selected() >= 0)
		{
			const tmath::CurveKey& key = keys[m_Model.Selected()];
			const glm::vec2 centre = m_View.ToPixels(key.Time, key.Value);
			const glm::vec2 out = curve::SlopeHandle(m_View, key);
			const glm::vec2 in = 2.0f * centre - out;
			drawList.AddLine(layerId + 3, in, out, 1.0f, tokens::TextSecondary, clip);
			for (const glm::vec2& handle : { in, out })
				drawList.AddBox(layerId + 3, handle - glm::vec2(2.5f), glm::vec2(5.0f), tokens::TextSecondary, clip);
		}
		for (int i = 0; i < (int)keys.size(); i++)
		{
			const glm::vec2 centre = m_View.ToPixels(keys[i].Time, keys[i].Value);
			const bool selected = i == m_Model.Selected();
			const float r = selected ? 4.5f : 3.5f;
			const float keyRadii[4] = { 1, 1, 1, 1 };
			drawList.AddRoundedBox(layerId + 4, centre - glm::vec2(r), glm::vec2(2.0f * r), selected ? tokens::Accent : tokens::TextPrimary, keyRadii,
				1.0f, tokens::Panel, clip);
		}
		return layerId + 5;
	}

	// Selects or starts dragging a key or a slope handle; adds or removes keys.
	Reply OnMouseButtonDown(const glm::vec2& screenPos, int button) override
	{
		const curve::CurveHit hit = curve::HitTest(m_Model, m_View, screenPos);
		if (button == 1)
		{
			if (hit.What == curve::CurveHit::Kind::Key)
				m_Model.RemoveKey(hit.Index);
			else
				AddAt(screenPos);
			Commit();
			return Reply::Handled_();
		}
		if (button != 0)
			return Reply::Unhandled();
		const auto now = std::chrono::steady_clock::now();
		const bool doubleClick = now - m_LastClick < std::chrono::milliseconds(300) && glm::length(screenPos - m_LastClickPos) < 4.0f;
		m_LastClick = now;
		m_LastClickPos = screenPos;
		if (hit.What == curve::CurveHit::Kind::Key)
		{
			m_Model.Select(hit.Index);
			m_Drag = DragKind::Key;
			m_DragIndex = hit.Index;
		}
		else if (hit.What == curve::CurveHit::Kind::Slope)
		{
			m_Drag = DragKind::Slope;
			m_DragIndex = hit.Index;
		}
		else if (doubleClick)
		{
			AddAt(screenPos);
			Commit();
			return Reply::Handled_();
		}
		else
		{
			m_Model.Select(-1);
			return Reply::Handled_();
		}
		m_Moved = false;
		return Reply::Handled_().CaptureMouse();
	}

	// Moves the dragged key or slope.
	Reply OnMouseMove(const glm::vec2& screenPos) override
	{
		if (m_Drag == DragKind::None)
			return Reply::Unhandled();
		if (m_Drag == DragKind::Key)
		{
			const glm::vec2 tv = m_View.FromPixels(screenPos);
			m_DragIndex = m_Model.MoveKey(m_DragIndex, tv.x, tv.y);
		}
		else
			m_Model.SetSlope(m_DragIndex, curve::SlopeFromHandle(m_View, m_Model.Keys()[m_DragIndex], screenPos));
		m_Moved = true;
		if (m_OnEdited)
			m_OnEdited(m_Model.Keys());
		return Reply::Handled_();
	}

	// Finishes a drag (OnCommitted when something moved).
	Reply OnMouseButtonUp(const glm::vec2&, int button) override
	{
		if (button != 0 || m_Drag == DragKind::None)
			return Reply::Unhandled();
		m_Drag = DragKind::None;
		if (m_Moved)
			Commit();
		return Reply::Handled_().ReleaseCapture();
	}

	// Delete or Backspace removes the selected key.
	Reply OnKeyDown(int key, int) override
	{
		// Delete and Backspace remove the selected key.
		if ((key == 261 || key == 259) && m_Model.Selected() >= 0)
		{
			m_Model.RemoveKey(m_Model.Selected());
			Commit();
			return Reply::Handled_();
		}
		return Reply::Unhandled();
	}

	// The editor takes the keyboard focus (for Delete).
	bool SupportsFocus() const override { return true; }

	// Whether the editor holds the keyboard focus.
	bool IsFocused() const { return UIApplication::IsValid() && UIApplication::Get().GetFocusWidget() == this; }

private:
	enum class DragKind { None, Key, Slope };
	static constexpr float kInset = 6.0f;
	static constexpr int kSamples = 96;

	void AddAt(const glm::vec2& screenPos)
	{
		const glm::vec2 tv = m_View.FromPixels(screenPos);
		m_Model.AddKey(tv.x, tv.y);
	}

	void Commit()
	{
		if (m_OnCommitted)
			m_OnCommitted(m_Model.Keys());
	}

	curve::CurveModel m_Model;
	mutable curve::CurveView m_View;
	KeysCallback m_OnEdited, m_OnCommitted;
	float m_Height = 96.0f;
	DragKind m_Drag = DragKind::None;
	int m_DragIndex = -1;
	bool m_Moved = false;
	std::chrono::steady_clock::time_point m_LastClick{};
	glm::vec2 m_LastClickPos{ -1000.0f };
};

} // namespace wisp
