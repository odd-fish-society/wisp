#pragma once
#include "Wisp/Application.h"
#include "Wisp/Core.h"
#include "Wisp/DrawList.h"
#include "Wisp/Animation.h"
#include "Wisp/Style.h"
#include "Wisp/Theme.h"
#include "Wisp/StyleTokens.h"
#include <chrono>
#include <functional>

namespace wisp {

// ---- Button ----------------------------------------------------------------

class Button : public Widget
{
public:
	WISP_WIDGET_TYPE(Button)

	Button() { SetCursor(CursorType::Hand); SetSupportsFocus(true); m_Style = GetDefaultStyle(); }

	static ButtonStyle GetDefaultStyle()
	{
		ButtonStyle s;
		s.Normal.Tint   = tokens::Control;
		s.Hovered.Tint  = tokens::Hover;
		s.Pressed.Tint  = tokens::Pressed;
		s.Disabled.Tint = tokens::Raised;
		return s;
	}

	/// Its whole look, in place of the theme's.
	Button& SetStyle(const ButtonStyle& s)
	{
		if (m_HasUserStyle && m_Style == s)
			return *this;
		m_Style = s;
		m_HasUserStyle = true;
		InvalidateLayout();
		return *this;
	}
	Button& SetNormalBrush(const Brush& b)   { m_Style.Normal = b; m_HasUserStyle = true; return *this; }
	Button& SetHoveredBrush(const Brush& b)  { m_Style.Hovered = b; m_HasUserStyle = true; return *this; }
	Button& SetPressedBrush(const Brush& b)  { m_Style.Pressed = b; m_HasUserStyle = true; return *this; }
	/// Runs `cb` when it is clicked: pressed and let go of on it, or Enter or Space while it has the focus.
	Button& SetOnClicked(std::function<void()> cb) { m_OnClicked = std::move(cb); return *this; }
	/// Runs `cb` after the click that follows another one closely.
	Button& SetOnDoubleClicked(std::function<void()> cb) { m_OnDoubleClicked = std::move(cb); return *this; }
	/// Runs `cb` when it goes down.
	Button& SetOnPressed(std::function<void()> cb) { m_OnPressed = std::move(cb); return *this; }
	/// Runs `cb` when it comes up again, wherever the pointer is by then; before the click, when there is one.
	Button& SetOnReleased(std::function<void()> cb) { m_OnReleased = std::move(cb); return *this; }
	/// Runs `cb` when the pointer comes onto it.
	Button& SetOnHovered(std::function<void()> cb) { m_OnHovered = std::move(cb); return *this; }
	/// Runs `cb` when the pointer leaves it.
	Button& SetOnUnhovered(std::function<void()> cb) { m_OnUnhovered = std::move(cb); return *this; }
	/// Runs `cb` when it gets the focus, which the Tab and arrow keys move.
	Button& SetOnFocused(std::function<void()> cb) { m_OnFocused = std::move(cb); return *this; }
	/// Runs `cb` when it loses the focus.
	Button& SetOnUnfocused(std::function<void()> cb) { m_OnUnfocused = std::move(cb); return *this; }
	/// Whether the pointer is on it.
	bool IsHovered() const { return m_IsHovered; }
	/// Whether it is held down.
	bool IsPressed() const { return m_IsPressed; }
	Button& SetCornerRadius(float r) { m_Style.CornerRadius = r; m_RadiusOverride = r; m_HasRadii = false; return *this; }
	// Per-corner radii (TL, TR, BR, BL) - a card header rounded on top only.
	Button& SetCornerRadii(float tl, float tr, float br, float bl) { m_Radii[0] = tl; m_Radii[1] = tr; m_Radii[2] = br; m_Radii[3] = bl; m_HasRadii = true; return *this; }
	Button& SetContentPadding(const Margin& m) { m_Style.ContentPadding = m; m_PaddingOverride = true; m_Padding = m; return *this; }
	void SetChild(std::unique_ptr<Widget> child)
	{
		m_Child = std::move(child);
		if (m_Child) SetupParentChild(this, m_Child.get());
	}


	glm::vec2 ComputeDesiredSize() const override
	{
		if (!m_Child) return { 0, 0 };
		glm::vec2 d = m_Child->ComputeDesiredSize();
		m_Child->SetCachedDesiredSize(d);
		return d + glm::vec2(m_Style.ContentPadding.Left + m_Style.ContentPadding.Right,
			m_Style.ContentPadding.Top + m_Style.ContentPadding.Bottom);
	}

	void ArrangeChildren(const Geometry& geom, ArrangedChildren& out) const override
	{
		if (!m_Child) return;
		glm::vec2 childPos = { m_Style.ContentPadding.Left, m_Style.ContentPadding.Top };
		glm::vec2 childSize = geom.LocalSize - glm::vec2(
			m_Style.ContentPadding.Left + m_Style.ContentPadding.Right,
			m_Style.ContentPadding.Top + m_Style.ContentPadding.Bottom);
		if (m_IsPressed) { childPos.x += m_Style.PressedContentOffset.x; childPos.y += m_Style.PressedContentOffset.y; }
		out.Add(m_Child.get(), geom.MakeChild(childPos, childSize));
	}

	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext& style) const override
	{
		if (m_StyleDirty && !m_HasUserStyle)
		{
			m_Style = ResolveStyle(this, GetDefaultStyle());
			if (m_RadiusOverride >= 0.0f) m_Style.CornerRadius = m_RadiusOverride;
			if (m_PaddingOverride) m_Style.ContentPadding = m_Padding;
			m_StyleDirty = false;
		}
		// Register for animation tick if curve is playing
		if (m_HoverAnim.IsPlaying())
			const_cast<Button*>(this)->RequestAnimationTick();

		// Compute lerped tint between Normal and Hovered
		glm::vec4 tint = m_Style.Normal.Tint;
		if (m_IsPressed)
			tint = m_Style.Pressed.Tint;
		else if (m_HoverAlpha > 0.001f)
			tint = glm::mix(m_Style.Normal.Tint, m_Style.Hovered.Tint, m_HoverAlpha);

		glm::vec2 absPos = geom.LocalToAbsolute({ 0, 0 });
		if (tint.a > 0.0f || m_Style.OutlineWidth > 0.0f)
		{
			if (m_HasRadii)
			{
				drawList.AddRoundedBox(layerId, absPos, geom.LocalSize, tint, m_Radii, m_Style.OutlineWidth, m_Style.OutlineTint, args.InheritedClipIndex);
			}
			else if (m_Style.CornerRadius > 0.0f || m_Style.OutlineWidth > 0.0f)
			{
				const float r = m_Style.CornerRadius;
				const float rr[4] = { r, r, r, r };
				drawList.AddRoundedBox(layerId, absPos, geom.LocalSize, tint, rr, m_Style.OutlineWidth, m_Style.OutlineTint, args.InheritedClipIndex);
			}
			else
				drawList.AddBox(layerId, absPos, geom.LocalSize, tint, args.InheritedClipIndex);
		}

		if (m_HasFocus && m_Style.FocusTint.a > 0.0f && UIApplication::IsFocusVisible())
		{
			const float r = std::max(m_Style.CornerRadius, 0.0f) + 2.0f;
			const float rr[4] = { r, r, r, r };
			drawList.AddRoundedBox(layerId, absPos - glm::vec2(2.0f), geom.LocalSize + glm::vec2(4.0f), glm::vec4(0.0f), rr, 2.0f, m_Style.FocusTint, args.InheritedClipIndex);
		}

		PaintArgs childArgs = args;
		childArgs.InheritedClipIndex = ApplyWidgetClipping(this, drawList, args.InheritedClipIndex, absPos, geom.LocalSize);
		ArrangedChildren arranged;
		ArrangeChildren(geom, arranged);
		int nextLayer = layerId + 1;
		WidgetStyleContext cs = style;
		for (auto& c : arranged)
		{
			cs.ColorAndOpacity = style.ColorAndOpacity * c.WidgetPtr->GetRenderTint();
			cs.ColorAndOpacity.a *= c.WidgetPtr->GetRenderOpacity();
			nextLayer = c.WidgetPtr->OnPaint(childArgs, c.Geom, drawList, nextLayer, cs);
		}
		return nextLayer;
	}

	Reply OnMouseEnter() override
	{
		if (m_IsHovered)
			return Reply::Unhandled(); // (told again after its window forgot where the pointer was)
		m_IsHovered = true;
		Light();
		Tell(m_OnHovered);
		return Reply::Unhandled();
	}

	Reply OnMouseLeave() override
	{
		if (!m_IsHovered)
			return Reply::Unhandled();
		// (It stays pressed: it has the mouse, and is told when it comes up.)
		m_IsHovered = false;
		Light();
		Tell(m_OnUnhovered);
		return Reply::Unhandled();
	}

	Reply OnMouseButtonDown(const glm::vec2&, int button) override
	{
		if (button != 0) return Reply::Unhandled();
		Press();
		return Reply::Handled_().CaptureMouse();
	}

	Reply OnMouseButtonUp(const glm::vec2&, int button) override
	{
		if (button != 0) return Reply::Unhandled();
		Release(m_IsHovered);
		return Reply::Handled_().ReleaseCapture();
	}

	/// It comes up without a click.
	void OnMouseCaptureLost() override { Release(false); }

	/// Pressed, released and clicked, wherever the pointer is.
	void OnFocusClick() override
	{
		Press();
		Release(true);
	}

	void OnFocusReceived() override
	{
		if (m_HasFocus)
			return;
		m_HasFocus = true;
		Tell(m_OnFocused);
	}

	void OnFocusLost() override
	{
		if (!m_HasFocus)
			return;
		m_HasFocus = false;
		Tell(m_OnUnfocused);
	}

	void TickAnimation(float dt) override
	{
		if (!m_HoverAnim.IsPlaying()) return;
		m_HoverAnim.Tick(dt);
		m_HoverAlpha = m_HoverAnim.GetLerp();
		if (m_HoverAnim.IsPlaying())
			RequestAnimationTick();
	}

	void ForEachChild(std::function<void(Widget*)> fn) override { if (m_Child) fn(m_Child.get()); }

private:
	// (What is called may take the button away, so it is called last, and as
	// a copy.)
	static void Tell(std::function<void()> told) { if (told) told(); }

	void Press()
	{
		if (m_IsPressed)
			return;
		m_IsPressed = true;
		Tell(m_OnPressed);
	}

	void Release(bool click)
	{
		if (!m_IsPressed)
			return;
		m_IsPressed = false;
		constexpr std::chrono::milliseconds kTwice(500);
		const auto now = std::chrono::steady_clock::now();
		const bool twice = click && now - m_LastClick < kTwice;
		if (click)
			m_LastClick = twice ? std::chrono::steady_clock::time_point{} : now; // (a third click is a first)
		const std::function<void()> released = m_OnReleased, clicked = click ? m_OnClicked : nullptr, doubled = twice ? m_OnDoubleClicked : nullptr;
		Tell(released);
		Tell(clicked);
		Tell(doubled);
	}

	// Lit while the pointer is on it. (The focus has its ring.)
	void Light()
	{
		const bool lit = m_IsHovered;
		if (lit == m_IsLit)
			return;
		m_IsLit = lit;
		if (lit)
			m_HoverAnim.Play(m_HoverDuration, m_HoverEasing);
		else
			m_HoverAnim.Reverse();
		RequestAnimationTick();
	}

	float m_RadiusOverride = -1.0f;
	float m_Radii[4] = {};
	bool m_HasRadii = false;
	bool m_PaddingOverride = false;
	Margin m_Padding;
	mutable ButtonStyle m_Style;
	bool                m_HasUserStyle = false;
	std::function<void()> m_OnClicked, m_OnDoubleClicked, m_OnPressed, m_OnReleased, m_OnHovered, m_OnUnhovered, m_OnFocused, m_OnUnfocused;
	std::chrono::steady_clock::time_point m_LastClick{};
	std::unique_ptr<Widget> m_Child;
	bool m_IsHovered = false;
	bool m_IsPressed = false;
	bool m_HasFocus = false;
	bool m_IsLit = false;

	// Animation
	mutable CurveSequence m_HoverAnim;
	mutable float m_HoverAlpha = 0.0f;
	float m_HoverDuration = 0.12f;
	Easing m_HoverEasing = Easing::QuadEaseOut;
};


} // namespace wisp
