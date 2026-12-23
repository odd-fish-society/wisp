#pragma once
#include "Wisp/Core.h"
#include "Wisp/DrawList.h"

namespace wisp {

// ---- Image ------------------------------------------------------------------

// How a picture fills room of another shape.
enum class ImageFit : uint8_t
{
	Stretch, // all of the room, out of shape
	Whole,   // as large as fits, in the middle
	Cover,   // all of the room, its edges cut off
};

class Image : public Widget
{
public:
	WISP_WIDGET_TYPE(Image)

	Image(const Brush& brush) : m_Brush(brush) {}

	glm::vec2 ComputeDesiredSize() const override
	{
		if (m_OverrideSize.x > 0) return m_OverrideSize;
		return { 64.0f, 64.0f }; // default, caller should set size
	}

	void ArrangeChildren(const Geometry&, ArrangedChildren&) const override {}

	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext& style) const override
	{
		glm::vec2 absPos = geom.LocalToAbsolute({ 0, 0 });
		Brush b = m_Brush;
		b.Tint *= style.ColorAndOpacity;
		glm::vec2 size = geom.LocalSize;
		if (m_Fit != ImageFit::Stretch && m_PictureSize.x > 0.0f && m_PictureSize.y > 0.0f && size.x > 0.0f && size.y > 0.0f)
		{
			const glm::vec2 ratio = size / m_PictureSize;
			if (m_Fit == ImageFit::Whole)
			{
				const glm::vec2 shown = m_PictureSize * std::min(ratio.x, ratio.y);
				absPos += (size - shown) * 0.5f;
				size = shown;
			}
			else
			{
				// The part of the picture that covers the room, from its middle.
				const glm::vec2 part = ratio / std::max(ratio.x, ratio.y);
				const glm::vec2 uv = b.UVMax - b.UVMin;
				b.UVMin += uv * (1.0f - part) * 0.5f;
				b.UVMax = b.UVMin + uv * part;
			}
		}
		drawList.AddImage(layerId, absPos, size, b, args.InheritedClipIndex);
		return layerId;
	}

	void SetOverrideSize(const glm::vec2& s) { m_OverrideSize = s; InvalidateLayout(); }
	// `pictureSize`: the picture's own, whose shape Whole and Cover keep.
	void SetFit(ImageFit fit, const glm::vec2& pictureSize) { m_Fit = fit; m_PictureSize = pictureSize; }
	void SetBrush(const Brush& brush) { m_Brush = brush; }
	const Brush& GetBrush() const { return m_Brush; }

private:
	Brush     m_Brush;
	glm::vec2 m_OverrideSize = { 0, 0 };
	ImageFit  m_Fit = ImageFit::Stretch;
	glm::vec2 m_PictureSize = { 0, 0 };
};


} // namespace wisp
