#pragma once
// The layout panels an interface made in an editor is built from: every one
// keeps its children in the same slots, and a child can be put in, taken out
// and moved while the panel lives.
#include "Wisp/Core.h"
#include "Wisp/DrawList.h"
#include "Wisp/Style.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace wisp {

/// Where a panel puts one of its children.
struct LayoutSlot
{
	Margin    Space;                 // around the child
	glm::vec2 Size{ 0.0f };          // 0: the child's own, an axis each
	glm::vec2 MinSize{ 0.0f };       // 0: none
	glm::vec2 MaxSize{ 0.0f };       // 0: none
	Alignment Align;                 // in the room it has; Fill takes all of it
	float     Fill = 0.0f;           // in a line: its share of the room left over (0: only its size)
	float     Opacity = 1.0f;        // of everything in it
	/// Whether both place a child the same way.
	bool operator==(const LayoutSlot& o) const
	{
		return Space == o.Space && Size == o.Size && MinSize == o.MinSize && MaxSize == o.MaxSize && Align.H == o.Align.H && Align.V == o.Align.V
			&& Fill == o.Fill && Opacity == o.Opacity;
	}
};

// How much a disabled child fades.
inline constexpr float kDisabledOpacity = 0.4f;

/// A panel whose children can be put in, taken out and moved while it lives, each in a LayoutSlot.
class LayoutPanel : public Widget
{
public:
	/// How many children it has.
	size_t GetChildCount() const { return m_Children.size(); }
	/// A child by its place.
	Widget* GetChild(size_t index) const { return m_Children[index].Child.get(); }
	/// How a child is placed.
	const LayoutSlot& GetSlot(size_t index) const { return m_Children[index].Slot; }
	/// Places a child another way.
	void SetSlot(size_t index, const LayoutSlot& slot)
	{
		if (m_Children[index].Slot == slot)
			return;
		m_Children[index].Slot = slot;
		InvalidateLayout();
	}
	/// The child's place, or the child count for one it does not have.
	size_t IndexOf(const Widget* child) const
	{
		return (size_t)(std::find_if(m_Children.begin(), m_Children.end(), [&](const Entry& e) { return e.Child.get() == child; }) - m_Children.begin());
	}

	/// Puts a child after the others and returns it.
	Widget* AddChild(std::unique_ptr<Widget> child, const LayoutSlot& slot = {}) { return InsertChild(m_Children.size(), std::move(child), slot); }
	/// Puts a child at `index` (at most the child count) and returns it.
	Widget* InsertChild(size_t index, std::unique_ptr<Widget> child, const LayoutSlot& slot = {})
	{
		Widget* raw = child.get();
		SetupParentChild(this, raw);
		m_Children.insert(m_Children.begin() + (std::ptrdiff_t)std::min(index, m_Children.size()), Entry{ std::move(child), slot });
		InvalidateLayout();
		return raw;
	}
	/// Takes a child out and gives it to the caller.
	std::unique_ptr<Widget> ReleaseChild(size_t index)
	{
		std::unique_ptr<Widget> child = std::move(m_Children[index].Child);
		m_Children.erase(m_Children.begin() + (std::ptrdiff_t)index);
		ClearParent(child.get());
		InvalidateLayout();
		return child;
	}
	/// Moves a child to `to`, its place once it is there.
	void MoveChild(size_t from, size_t to)
	{
		if (from == to)
			return;
		Entry entry = std::move(m_Children[from]);
		m_Children.erase(m_Children.begin() + (std::ptrdiff_t)from);
		m_Children.insert(m_Children.begin() + (std::ptrdiff_t)std::min(to, m_Children.size()), std::move(entry));
		InvalidateLayout();
	}
	/// Destroys every child.
	void ClearChildren() { m_Children.clear(); InvalidateLayout(); }

	/// Paints the children, faded by their slot and when they are disabled.
	int OnPaint(const PaintArgs& args, const Geometry& geom, DrawList& drawList, int layerId, const WidgetStyleContext& style) const override
	{
		PaintArgs childArgs = args;
		childArgs.InheritedClipIndex = ApplyWidgetClipping(this, drawList, args.InheritedClipIndex, geom.LocalToAbsolute({ 0, 0 }), geom.LocalSize);
		ArrangedChildren arranged;
		ArrangeChildren(geom, arranged);
		int top = layerId;
		size_t at = 0;
		for (const Entry& entry : m_Children)
		{
			// (Arranged in the children's order, without the collapsed ones.)
			if (!IsVisibleForLayout(entry.Child->GetVisibility()))
				continue;
			const ArrangedChild& placed = arranged[at++];
			const float opacity = entry.Slot.Opacity * (entry.Child->IsEnabled() ? 1.0f : kDisabledOpacity);
			if (!IsVisibleForPaint(entry.Child->GetVisibility()) || opacity <= 0.0f)
				continue;
			WidgetStyleContext childStyle = style;
			childStyle.ColorAndOpacity *= entry.Child->GetRenderTint();
			childStyle.ColorAndOpacity.a *= entry.Child->GetRenderOpacity();
			const size_t first = drawList.Elements.size();
			const int reached = entry.Child->OnPaint(childArgs, placed.Geom, drawList, m_Stacks ? top : layerId, childStyle);
			if (opacity < 1.0f)
				drawList.FadeFrom(first, opacity);
			top = std::max(top, reached + (m_Stacks ? 1 : 0));
		}
		return top;
	}

	/// Visits the children in their order.
	void ForEachChild(std::function<void(Widget*)> fn) override
	{
		for (Entry& entry : m_Children)
			fn(entry.Child.get());
	}

protected:
	struct Entry
	{
		std::unique_ptr<Widget> Child;
		LayoutSlot Slot;
	};

	// `stacks`: the children lie over each other, so each draws above the one before.
	explicit LayoutPanel(bool stacks) : m_Stacks(stacks) {}

	static glm::vec2 SpaceOf(const LayoutSlot& slot) { return { slot.Space.Left + slot.Space.Right, slot.Space.Top + slot.Space.Bottom }; }
	static float Clamped(const LayoutSlot& slot, float size, int axis)
	{
		if (slot.MaxSize[axis] > 0.0f)
			size = std::min(size, slot.MaxSize[axis]);
		return std::max(size, slot.MinSize[axis]);
	}
	// Measures a child and keeps what it wants, its slot's size and limits
	// applied; without the space around it.
	static glm::vec2 Measure(const Entry& entry)
	{
		glm::vec2 size = entry.Child->ComputeDesiredSize();
		entry.Child->SetCachedDesiredSize(size);
		return Wanted(entry);
	}
	static glm::vec2 Wanted(const Entry& entry)
	{
		glm::vec2 size = entry.Child->GetCachedDesiredSize();
		for (int axis = 0; axis < 2; axis++)
			size[axis] = Clamped(entry.Slot, entry.Slot.Size[axis] > 0.0f ? entry.Slot.Size[axis] : size[axis], axis);
		return size;
	}
	// Puts a child in the room `at`..`at + room`.
	static void Place(const Entry& entry, const Geometry& geom, const glm::vec2& at, const glm::vec2& room, ArrangedChildren& out)
	{
		const LayoutSlot& slot = entry.Slot;
		const glm::vec2 inner = glm::max(room - SpaceOf(slot), glm::vec2(0.0f));
		const glm::vec2 wanted = Wanted(entry);
		const int side[2] = { (int)slot.Align.H, (int)slot.Align.V }; // Fill, start, middle, end
		glm::vec2 size, offset;
		for (int axis = 0; axis < 2; axis++)
		{
			// A size that is given wins over Fill, and stands in the middle.
			const bool fill = side[axis] == 0 && slot.Size[axis] <= 0.0f;
			size[axis] = fill ? Clamped(slot, inner[axis], axis) : wanted[axis];
			const float left = inner[axis] - size[axis];
			offset[axis] = side[axis] == 1 ? 0.0f : side[axis] == 3 ? left : left * 0.5f;
			if (fill && left <= 0.0f)
				offset[axis] = 0.0f;
		}
		out.Add(entry.Child.get(), geom.MakeChild(at + glm::vec2(slot.Space.Left, slot.Space.Top) + offset, size));
	}

	std::vector<Entry> m_Children;

private:
	bool m_Stacks;
};

/// Its children one after another, down or across, with a gap between them.
class LineLayout : public LayoutPanel
{
public:
	/// A column when `down`, else a row.
	WISP_WIDGET_TYPE(LineLayout)
	explicit LineLayout(bool down) : LayoutPanel(false), m_Axis(down ? 1 : 0) {}
	/// The space between two children.
	void SetGap(float gap) { if (gap != m_Gap) { m_Gap = gap; InvalidateLayout(); } }
	/// Whether it is a column.
	bool IsDown() const { return m_Axis == 1; }

	/// The size its children need.
	glm::vec2 ComputeDesiredSize() const override
	{
		glm::vec2 total(0.0f);
		int count = 0;
		for (const Entry& entry : m_Children)
		{
			if (!IsVisibleForLayout(entry.Child->GetVisibility()))
				continue;
			const glm::vec2 size = Measure(entry) + SpaceOf(entry.Slot);
			total[m_Axis] += size[m_Axis] + (count++ > 0 ? m_Gap : 0.0f);
			total[1 - m_Axis] = std::max(total[1 - m_Axis], size[1 - m_Axis]);
		}
		return total;
	}

	/// Gives each child its place.
	void ArrangeChildren(const Geometry& geom, ArrangedChildren& out) const override
	{
		// What the children that fill share is what the others leave. One that
		// meets its limit takes that much, and the rest share again.
		float left = geom.LocalSize[m_Axis], shares = 0.0f;
		int count = 0;
		std::vector<std::pair<const Entry*, float>> sizes; // < 0: still shares
		for (const Entry& entry : m_Children)
		{
			if (!IsVisibleForLayout(entry.Child->GetVisibility()))
				continue;
			left -= count++ > 0 ? m_Gap : 0.0f;
			const float space = SpaceOf(entry.Slot)[m_Axis];
			if (entry.Slot.Fill > 0.0f)
			{
				shares += entry.Slot.Fill;
				left -= space;
				sizes.push_back({ &entry, -1.0f });
				continue;
			}
			const float size = Wanted(entry)[m_Axis] + space;
			left -= size;
			sizes.push_back({ &entry, size });
		}
		for (bool settled = false; !settled && shares > 0.0f;)
		{
			settled = true;
			const float each = std::max(0.0f, left) / shares;
			for (auto& [entry, size] : sizes)
			{
				if (size >= 0.0f)
					continue;
				const float wanted = each * entry->Slot.Fill, clamped = Clamped(entry->Slot, wanted, m_Axis);
				if (std::abs(clamped - wanted) < 0.01f)
					continue;
				size = clamped + SpaceOf(entry->Slot)[m_Axis];
				left -= clamped;
				shares -= entry->Slot.Fill;
				settled = false;
				break;
			}
		}
		const float each = shares > 0.0f ? std::max(0.0f, left) / shares : 0.0f;
		glm::vec2 at(0.0f), room = geom.LocalSize;
		for (const auto& [entry, size] : sizes)
		{
			room[m_Axis] = size >= 0.0f ? size : each * entry->Slot.Fill + SpaceOf(entry->Slot)[m_Axis];
			if (size < 0.0f)
			{
				// Along the line a child that fills takes its whole share.
				LayoutSlot slot = entry->Slot;
				const glm::vec2 inner = glm::max(room - SpaceOf(slot), glm::vec2(0.0f));
				ArrangedChildren one;
				Place(*entry, geom, at, room, one);
				Geometry placed = one.Children[0].Geom;
				placed.LocalSize[m_Axis] = inner[m_Axis];
				placed.AccumulatedTransform[2][m_Axis] = geom.AccumulatedTransform[2][m_Axis] + at[m_Axis] + (m_Axis == 1 ? slot.Space.Top : slot.Space.Left);
				out.Add(entry->Child.get(), placed);
			}
			else
				Place(*entry, geom, at, room, out);
			at[m_Axis] += room[m_Axis] + m_Gap;
		}
	}

private:
	int   m_Axis;
	float m_Gap = 0.0f;
};

/// Its children over each other, each held to a side, a corner or the middle
/// by its alignment and the space around it.
class LayerLayout : public LayoutPanel
{
public:
	/// An empty panel.
	WISP_WIDGET_TYPE(LayerLayout)
	LayerLayout() : LayoutPanel(true) {}

	/// The size its children need.
	glm::vec2 ComputeDesiredSize() const override
	{
		glm::vec2 largest(0.0f);
		for (const Entry& entry : m_Children)
			if (IsVisibleForLayout(entry.Child->GetVisibility()))
				largest = glm::max(largest, Measure(entry) + SpaceOf(entry.Slot));
		return largest;
	}

	/// Gives each child its place.
	void ArrangeChildren(const Geometry& geom, ArrangedChildren& out) const override
	{
		for (const Entry& entry : m_Children)
			if (IsVisibleForLayout(entry.Child->GetVisibility()))
				Place(entry, geom, glm::vec2(0.0f), geom.LocalSize, out);
	}
};

/// Its children in rows of `columns` cells. The columns are equally wide; a
/// row is as high as its highest child.
class GridLayout : public LayoutPanel
{
public:
	/// An empty panel of two columns.
	WISP_WIDGET_TYPE(GridLayout)
	GridLayout() : LayoutPanel(false) {}
	/// How many cells a row has, at least one.
	void SetColumns(int columns) { columns = std::max(1, columns); if (columns != m_Columns) { m_Columns = columns; InvalidateLayout(); } }
	/// The space between the cells, across and down.
	void SetGap(const glm::vec2& gap) { if (gap != m_Gap) { m_Gap = gap; InvalidateLayout(); } }

	/// The size its children need.
	glm::vec2 ComputeDesiredSize() const override
	{
		float widest = 0.0f, height = 0.0f, row = 0.0f;
		int count = 0;
		for (const Entry& entry : m_Children)
		{
			if (!IsVisibleForLayout(entry.Child->GetVisibility()))
				continue;
			if (count > 0 && count % m_Columns == 0)
			{
				height += row + m_Gap.y;
				row = 0.0f;
			}
			const glm::vec2 size = Measure(entry) + SpaceOf(entry.Slot);
			widest = std::max(widest, size.x);
			row = std::max(row, size.y);
			count++;
		}
		const float columns = (float)std::min(m_Columns, std::max(count, 1));
		return { widest * columns + m_Gap.x * (columns - 1.0f), height + row };
	}

	/// Gives each child its place.
	void ArrangeChildren(const Geometry& geom, ArrangedChildren& out) const override
	{
		std::vector<const Entry*> shown;
		for (const Entry& entry : m_Children)
			if (IsVisibleForLayout(entry.Child->GetVisibility()))
				shown.push_back(&entry);
		const float width = std::max(0.0f, (geom.LocalSize.x - m_Gap.x * (float)(m_Columns - 1)) / (float)m_Columns);
		float y = 0.0f;
		for (size_t first = 0; first < shown.size(); first += (size_t)m_Columns)
		{
			const size_t last = std::min(first + (size_t)m_Columns, shown.size());
			float height = 0.0f;
			for (size_t i = first; i < last; i++)
				height = std::max(height, Wanted(*shown[i]).y + SpaceOf(shown[i]->Slot).y);
			for (size_t i = first; i < last; i++)
				Place(*shown[i], geom, { (float)(i - first) * (width + m_Gap.x), y }, { width, height }, out);
			y += height + m_Gap.y;
		}
	}

private:
	int       m_Columns = 2;
	glm::vec2 m_Gap{ 0.0f };
};

} // namespace wisp
