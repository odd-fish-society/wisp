#pragma once

#include "Wisp/Core.h"
#include "Wisp/Application.h"
#include "Wisp/StyleTokens.h"
#include "Wisp/DrawList.h"
#include "Wisp/FontCache.h"
#include "Wisp/Components/ColourPicker.h"
#include "Wisp/Curve/CurveModels.h"

#include <functional>
#include <memory>
#include <vector>

namespace wisp {

// ---- GradientEditor -----------------------------------------------------------
//
// Edits a colour gradient over 0..1 (tmath::GradientStop): the gradient as
// a bar over a checkerboard (so its alpha shows), its stops as markers
// under it. Click the bar to add a stop with the colour there, drag a
// marker to move its stop, right-click a marker or press Delete to remove
// the selected stop; the selected stop's colour and alpha are edited with
// the colour swatch below. The host gets every change while a drag or a
// colour pick runs (OnEdited) and each finished edit once (OnCommitted).

// Edits a colour gradient over 0..1: click the bar to add a stop, drag its marker to move it, right-click or Delete to remove it, and edit the selected stop's colour and alpha with the swatch below.
class GradientEditor : public Widget
{
public:
	// The widget's type name.
	WISP_WIDGET_TYPE(GradientEditor)

	using StopsCallback = std::function<void(const std::vector<tmath::GradientStop>&)>;

	// An empty editor whose colour swatch uses this font for its labels.
	GradientEditor(FontCache* fontCache, FontHandle font, float fontSize)
	{
		SetSupportsFocus(true);
		m_Picker = std::make_unique<ColourPicker>(fontCache, font, fontSize);
		m_Picker->SetSwatchSize({ 40.0f, 14.0f });
		m_Picker->SetColourMode(ColourMode::RGBA);
		m_Picker->SetOnColourChanged([this](const glm::vec4& c) {
			if (m_Model.Selected() < 0)
				return;
			m_Model.SetColour(m_Model.Selected(), c);
			if (m_OnEdited)
				m_OnEdited(m_Model.Stops());
		});
		m_Picker->SetOnColourCommitted([this](const glm::vec4& c) {
			if (m_Model.Selected() < 0)
				return;
			m_Model.SetColour(m_Model.Selected(), c);
			Commit();
		});
		SetupParentChild(this, m_Picker.get());
	}

	// Shows these stops (sorted; the selection is cleared).
	void SetStops(std::vector<tmath::GradientStop> stops) { m_Model.SetStops(std::move(stops)); }
	// The stops as edited, in time order.
	const std::vector<tmath::GradientStop>& GetStops() const { return m_Model.Stops(); }
	// The editing model (the stops and the selection).
	const curve::GradientModel& GetModel() const { return m_Model; }
	// Called with the stops on every change while a drag or a colour pick runs.
	void SetOnEdited(StopsCallback cb) { m_OnEdited = std::move(cb); }
	// Called with the stops once a change is finished (one undo step for the host).
	void SetOnCommitted(StopsCallback cb) { m_OnCommitted = std::move(cb); }

	// The bar, the markers and the swatch row's height.
	glm::vec2 ComputeDesiredSize() const override
	{
		const glm::vec2 picker = m_Picker->ComputeDesiredSize();
		m_Picker->SetCachedDesiredSize(picker);
		return { 160.0f, kBar + kMarkers + kGap + picker.y };
	}

	// Places the colour swatch under the markers while a stop is selected.
	void ArrangeChildren(const Geometry& geom, ArrangedChildren& out) const override
	{
		if (m_Model.Selected() < 0)
			return;
		const glm::vec2 picker = m_Picker->ComputeDesiredSize();
		out.Add(m_Picker.get(), geom.MakeChild({ 0.0f, kBar + kMarkers + kGap }, picker));
	}

	// The colour swatch, while a stop is selected.
	void ForEachChild(std::function<void(Widget*)> fn) override
	{
		if (m_Model.Selected() >= 0)
			fn(m_Picker.get());
	}

	// Paints the bar over its checkerboard, the markers and the swatch.
	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext& style) const override
	{
		const int clip = args.InheritedClipIndex;
		const glm::vec2 absPos = geom.LocalToAbsolute({ 0, 0 });
		m_BarX = absPos.x;
		m_BarY = absPos.y;
		m_BarWidth = std::max(geom.LocalSize.x, 1.0f);

		// The bar: the checkerboard, then the gradient in strips.
		PaintColourSwatch(drawList, layerId, absPos, { m_BarWidth, kBar }, glm::vec4(0.0f), 1.0f,
			IsFocused() ? tokens::Accent : tokens::Border, clip);
		const int strips = 48;
		for (int i = 0; i < strips; i++)
		{
			const float t0 = (float)i / strips, t1 = (float)(i + 1) / strips;
			const glm::vec4 c0 = m_Model.Evaluate(t0), c1 = m_Model.Evaluate(t1);
			drawList.AddGradient(layerId + 2, { absPos.x + t0 * m_BarWidth, absPos.y + 1.0f }, { (t1 - t0) * m_BarWidth + 0.5f, kBar - 2.0f },
				c0, c1, c1, c0, clip);
		}

		// The markers: a small tab under the bar per stop, in its colour.
		const auto& stops = m_Model.Stops();
		for (int i = 0; i < (int)stops.size(); i++)
		{
			const float x = absPos.x + stops[i].Time * m_BarWidth;
			const bool selected = i == m_Model.Selected();
			const float radii[4] = { 1, 1, 1, 1 };
			drawList.AddRoundedBox(layerId + 3, { x - 4.0f, absPos.y + kBar + 1.0f }, { 8.0f, kMarkers - 2.0f },
				glm::vec4(glm::vec3(stops[i].Colour), 1.0f), radii, selected ? 2.0f : 1.0f, selected ? tokens::Accent : tokens::BorderStrong, clip);
		}

		int next = layerId + 4;
		if (m_Model.Selected() >= 0)
		{
			ArrangedChildren arranged;
			ArrangeChildren(geom, arranged);
			if (arranged.Size() > 0)
				next = m_Picker->OnPaint(args, arranged[0].Geom, drawList, next, style);
		}
		return next;
	}

	// Selects or starts dragging a marker, adds a stop on the bar, removes one with a right-click.
	Reply OnMouseButtonDown(const glm::vec2& screenPos, int button) override
	{
		if (screenPos.y > m_BarY + kBar + kMarkers)
			return Reply::Unhandled(); // the picker's row
		const int hit = m_Model.HitTest(m_BarX, m_BarWidth, screenPos.x);
		if (button == 1)
		{
			if (hit >= 0)
			{
				m_Model.RemoveStop(hit);
				SyncPicker();
				Commit();
			}
			return Reply::Handled_();
		}
		if (button != 0)
			return Reply::Unhandled();
		if (hit >= 0 && screenPos.y >= m_BarY + kBar - 2.0f)
		{
			m_Model.Select(hit);
			m_Dragging = hit;
			m_Moved = false;
			SyncPicker();
			return Reply::Handled_().CaptureMouse();
		}
		// The bar itself: a new stop with the colour there.
		m_Model.AddStop((screenPos.x - m_BarX) / m_BarWidth);
		SyncPicker();
		Commit();
		return Reply::Handled_();
	}

	// Moves the dragged stop.
	Reply OnMouseMove(const glm::vec2& screenPos) override
	{
		if (m_Dragging < 0)
			return Reply::Unhandled();
		m_Dragging = m_Model.MoveStop(m_Dragging, (screenPos.x - m_BarX) / m_BarWidth);
		m_Moved = true;
		if (m_OnEdited)
			m_OnEdited(m_Model.Stops());
		return Reply::Handled_();
	}

	// Finishes a drag (OnCommitted when the stop moved).
	Reply OnMouseButtonUp(const glm::vec2&, int button) override
	{
		if (button != 0 || m_Dragging < 0)
			return Reply::Unhandled();
		m_Dragging = -1;
		if (m_Moved)
			Commit();
		return Reply::Handled_().ReleaseCapture();
	}

	// Delete or Backspace removes the selected stop.
	Reply OnKeyDown(int key, int) override
	{
		if ((key == 261 || key == 259) && m_Model.Selected() >= 0)
		{
			m_Model.RemoveStop(m_Model.Selected());
			SyncPicker();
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
	static constexpr float kBar = 18.0f;
	static constexpr float kMarkers = 10.0f;
	static constexpr float kGap = 4.0f;

	void SyncPicker()
	{
		if (m_Model.Selected() >= 0)
			m_Picker->SetColour(m_Model.Stops()[m_Model.Selected()].Colour);
		InvalidateLayout();
	}

	void Commit()
	{
		if (m_OnCommitted)
			m_OnCommitted(m_Model.Stops());
	}

	curve::GradientModel m_Model;
	std::unique_ptr<ColourPicker> m_Picker;
	StopsCallback m_OnEdited, m_OnCommitted;
	int m_Dragging = -1;
	bool m_Moved = false;
	mutable float m_BarX = 0.0f, m_BarY = 0.0f, m_BarWidth = 1.0f;
};

} // namespace wisp
