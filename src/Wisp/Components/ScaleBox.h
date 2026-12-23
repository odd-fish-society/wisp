#pragma once
#include "Wisp/Core.h"
#include "Wisp/Application.h"
#include "Wisp/DrawList.h"
#include "Wisp/FontCache.h"

namespace wisp {

// ---- ScaleBox --------------------------------------------------------------

// Shows its child larger or smaller. The child lives in a space of its own,
// where one unit is `scale` units of the box's: it is laid out, painted and
// told where the pointer is there, and only what it painted is scaled. Its
// text is made at the size it is seen at.
class ScaleBox : public Widget
{
public:
	WISP_WIDGET_TYPE(ScaleBox)

	void SetScale(float s) { s = std::max(s, 0.01f); if (s != m_Scale) { m_Scale = s; InvalidateLayout(); } }
	/// How much larger the child is shown.
	float GetScale() const { return m_Scale; }
	void SetChild(std::unique_ptr<Widget> child) { m_Child = std::move(child); if (m_Child) SetupParentChild(this, m_Child.get()); InvalidateLayout(); }
	/// The child, or null.
	Widget* GetChild() const { return m_Child.get(); }

	/// A point of the box where the child sees it.
	glm::vec2 ToChildSpace(const glm::vec2& p) const override { return m_Origin + (p - m_Origin) / m_Scale; }
	/// A point the child sees, in the box.
	glm::vec2 FromChildSpace(const glm::vec2& p) const override { return m_Origin + (p - m_Origin) * m_Scale; }

	glm::vec2 ComputeDesiredSize() const override
	{
		if (!m_Child) return { 0, 0 };
		glm::vec2 d = m_Child->ComputeDesiredSize();
		m_Child->SetCachedDesiredSize(d);
		return d * m_Scale;
	}

	void ArrangeChildren(const Geometry& geom, ArrangedChildren& out) const override
	{
		if (!m_Child) return;
		m_Origin = geom.LocalToAbsolute({ 0, 0 });
		out.Add(m_Child.get(), geom.MakeChild({ 0, 0 }, geom.LocalSize / m_Scale));
	}

	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext& style) const override
	{
		if (!m_Child || !IsVisibleForPaint(m_Child->GetVisibility())) return layerId;
		ArrangedChildren arranged;
		ArrangeChildren(geom, arranged);
		int clip = ApplyWidgetClipping(this, drawList, args.InheritedClipIndex, m_Origin, geom.LocalSize);
		const size_t firstElement = drawList.Elements.size(), firstClip = drawList.ClipRects.size();
		PaintArgs childArgs = args;
		if (clip >= 0)
		{
			const glm::vec4 rect = drawList.ClipRects[(size_t)clip];
			const glm::vec2 at = ToChildSpace({ rect.x, rect.y });
			clip = drawList.PushClip({ at.x, at.y, rect.z / m_Scale, rect.w / m_Scale });
		}
		childArgs.InheritedClipIndex = clip;
		WidgetStyleContext cs = style;
		cs.ColorAndOpacity *= m_Child->GetRenderTint();
		cs.ColorAndOpacity.a *= m_Child->GetRenderOpacity();
		FontCache* fonts = UIApplication::IsValid() ? UIApplication::Get().GetFontCache() : nullptr;
		const float outer = fonts ? fonts->GetPaintScale() : 1.0f;
		if (fonts) fonts->SetPaintScale(outer * m_Scale);
		const int top = m_Child->OnPaint(childArgs, arranged[0].Geom, drawList, layerId, cs);
		if (fonts) fonts->SetPaintScale(outer);
		drawList.ScaleFrom(firstElement, firstClip, m_Origin, m_Scale);
		return top;
	}

	void ForEachChild(std::function<void(Widget*)> fn) override { if (m_Child) fn(m_Child.get()); }

private:
	float m_Scale = 1.0f;
	mutable glm::vec2 m_Origin{ 0.0f }; // of the last arrange, which every hit test runs
	std::unique_ptr<Widget> m_Child;
};


} // namespace wisp
