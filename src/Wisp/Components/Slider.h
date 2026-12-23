#pragma once

#include "Wisp/Application.h"
#include "Wisp/Core.h"
#include "Wisp/StyleTokens.h"
#include "Wisp/DrawList.h"
#include "Wisp/Style.h"
#include "Wisp/Theme.h"
#include <functional>
#include <utility>

namespace wisp {

// ---- Slider ----------------------------------------------------------------

class Slider : public Widget
{
public:
	WISP_WIDGET_TYPE(Slider)

	Slider() { SetSupportsFocus(true); m_Style = GetDefaultStyle(); }

	static SliderStyle GetDefaultStyle()
	{
		SliderStyle s;
		s.Track.Tint         = tokens::Field;
		s.Fill.Tint          = tokens::Accent;
		s.Thumb.Tint         = tokens::TextPrimary;
		s.ThumbHovered.Tint  = tokens::TextOnAccent;
		s.ThumbDragged.Tint  = tokens::TextOnAccent;
		return s;
	}

	float GetValue() const { return m_Value; }
	void SetValue(float v) { m_Value = std::max(0.0f, std::min(1.0f, v)); }
	void SetStepSize(float s) { m_StepSize = s; }
	void SetOnValueChanged(std::function<void(float)> cb) { m_OnValueChanged = std::move(cb); }
	/// Runs `cb` when the mouse takes hold of it.
	void SetOnCaptureBegin(std::function<void()> cb) { m_OnCaptureBegin = std::move(cb); }
	/// Runs `cb` when the mouse lets go of it, for what is dear to do at every step of a drag.
	void SetOnCaptureEnd(std::function<void()> cb) { m_OnCaptureEnd = std::move(cb); }

	glm::vec2 ComputeDesiredSize() const override { return { 200.0f, 24.0f }; }
	void ArrangeChildren(const Geometry&, ArrangedChildren&) const override {}

	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext&) const override
	{
		if (m_StyleDirty)
		{
			m_Style = ResolveStyle(this, GetDefaultStyle());
			m_StyleDirty = false;
		}
		glm::vec2 absPos = geom.LocalToAbsolute({ 0, 0 });
		float w = geom.LocalSize.x;
		float h = geom.LocalSize.y;
		float midY = absPos.y + h * 0.5f;

		m_CachedAbsX = absPos.x;
		m_CachedWidth = w;

		float trackH = m_Style.TrackHeight;
		float thumbR = m_Style.ThumbSize * 0.5f;

		const float tr = trackH * 0.5f;
		const float trr[4] = { tr, tr, tr, tr };
		drawList.AddRoundedBox(layerId, { absPos.x, midY - trackH * 0.5f }, { w, trackH },
			m_Style.Track.Tint, trr, 1.0f, m_Style.TrackBorderTint, args.InheritedClipIndex);

		float fillW = w * m_Value;
		if (fillW > 0)
			drawList.AddRoundedBox(layerId + 1, { absPos.x, midY - trackH * 0.5f }, { std::max(fillW, trackH), trackH },
				m_Style.Fill.Tint, trr, 0.0f, glm::vec4(0.0f), args.InheritedClipIndex);

		float thumbX = absPos.x + (w - thumbR * 2) * m_Value;
		const bool focus = m_HasFocus && UIApplication::IsFocusVisible();
		if (focus)
		{
			const float ring = thumbR + 3.0f;
			const float round[4] = { ring, ring, ring, ring };
			drawList.AddRoundedBox(layerId + 2, { thumbX - 3.0f, midY - ring }, { ring * 2.0f, ring * 2.0f }, glm::vec4(0.0f), round, 1.5f, m_Style.FocusTint, args.InheritedClipIndex);
		}
		glm::vec4 thumbCol = m_Dragging ? m_Style.ThumbDragged.Tint
			: (m_IsHovered ? m_Style.ThumbHovered.Tint : m_Style.Thumb.Tint);
		const float thr[4] = { thumbR, thumbR, thumbR, thumbR };
		drawList.AddRoundedBox(layerId + 2, { thumbX, midY - thumbR }, { thumbR * 2, thumbR * 2 }, thumbCol, thr, 1.0f,
			m_Dragging || m_IsHovered || focus ? m_Style.ThumbBorderHoveredTint : m_Style.ThumbBorderTint, args.InheritedClipIndex);

		return layerId + 3;
	}

	Reply OnMouseEnter() override { m_IsHovered = true; return Reply::Unhandled(); }
	Reply OnMouseLeave() override { m_IsHovered = false; return Reply::Unhandled(); }

	Reply OnMouseButtonDown(const glm::vec2& screenPos, int button) override
	{
		if (button != 0) return Reply::Unhandled();
		m_Dragging = true;
		if (m_OnCaptureBegin) m_OnCaptureBegin();
		UpdateValueFromPosition(screenPos.x);
		return Reply::Handled_().CaptureMouse();
	}

	Reply OnMouseMove(const glm::vec2& screenPos) override
	{
		if (!m_Dragging) return Reply::Unhandled();
		UpdateValueFromPosition(screenPos.x);
		return Reply::Handled_();
	}

	Reply OnMouseButtonUp(const glm::vec2&, int button) override
	{
		if (button != 0) return Reply::Unhandled();
		OnMouseCaptureLost();
		return Reply::Handled_().ReleaseCapture();
	}

	/// The drag ends where it is.
	void OnMouseCaptureLost() override
	{
		if (std::exchange(m_Dragging, false) && m_OnCaptureEnd)
			m_OnCaptureEnd();
	}

	/// Shows the ring around the thumb.
	void OnFocusReceived() override { m_HasFocus = true; }
	/// Takes it away.
	void OnFocusLost() override { m_HasFocus = false; }
	/// Enter and Space do nothing to it: a click would move it to where the mouse is.
	void OnFocusClick() override {}

	bool SupportsFocus() const override { return m_SupportsFocus; }
	NavigationReply OnNavigation(const FocusEvent& ev) override
	{
		// A step each, or a twentieth of it without one.
		const float step = m_StepSize > 0.0f ? m_StepSize : 0.05f;
		if (ev.Direction == 0) { ChangeTo(m_Value - step); return NavigationReply::Stop; }
		if (ev.Direction == 1) { ChangeTo(m_Value + step); return NavigationReply::Stop; }
		return NavigationReply::Escape;
	}

private:
	void UpdateValueFromPosition(float absX)
	{
		ChangeTo((absX - m_CachedAbsX) / std::max(1.0f, m_CachedWidth));
	}

	void ChangeTo(float newVal)
	{
		newVal = std::max(0.0f, std::min(1.0f, newVal));
		if (m_StepSize > 0)
			newVal = std::min(1.0f, std::round(newVal / m_StepSize) * m_StepSize);
		if (newVal != m_Value)
		{
			m_Value = newVal;
			if (m_OnValueChanged) m_OnValueChanged(m_Value);
		}
	}

	mutable SliderStyle m_Style;
	float m_Value = 0.5f;
	float m_StepSize = 0.0f;
	std::function<void(float)> m_OnValueChanged;
	std::function<void()> m_OnCaptureBegin, m_OnCaptureEnd;
	bool m_HasFocus = false;
	mutable float m_CachedAbsX = 0.0f;
	mutable float m_CachedWidth = 200.0f;
	mutable bool  m_IsHovered = false;
	mutable bool  m_Dragging = false;
};

// S-prefix alias
using SSlider = Slider;

} // namespace wisp
