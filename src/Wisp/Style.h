#pragma once

#include "Wisp/DrawList.h"
#include "Wisp/StyleTokens.h"
#include <glm/glm.hpp>

namespace wisp {

// ---- Macros ----------------------------------------------------------------

#define WISP_STYLE_TYPE(StyleName) \
	static constexpr const char* StyleTypeName = #StyleName;

// ---- Margin (reusable padding type) ----------------------------------------

struct Margin
{
	float Left = 0, Top = 0, Right = 0, Bottom = 0;
	bool operator==(const Margin&) const = default;
};

// ---- ButtonStyle -----------------------------------------------------------

struct ButtonStyle
{
	WISP_STYLE_TYPE(ButtonStyle)
	Brush Normal;
	Brush Hovered;
	Brush Pressed;
	Brush Disabled;
	Margin ContentPadding{ 8, 4, 8, 4 };
	glm::vec2 PressedContentOffset{ 0, 0 };
	// Rounded by default; 0 = a flat row.
	float CornerRadius = tokens::RadiusSmall;
	/// How thick the line around it is; 0 draws none.
	float OutlineWidth = 0.0f;
	/// The line's colour.
	glm::vec4 OutlineTint{ 0.0f };
	/// The ring around it while the keys have brought the focus to it; none with an alpha of 0.
	glm::vec4 FocusTint = tokens::Accent;
	bool operator==(const ButtonStyle&) const = default;
};

// ---- CheckBoxStyle ---------------------------------------------------------

struct CheckBoxStyle
{
	WISP_STYLE_TYPE(CheckBoxStyle)
	Brush BoxUnchecked;
	Brush BoxChecked;
	Brush BoxHovered;
	Brush CheckMark;
	/// The box while it is checked and under the mouse.
	Brush BoxCheckedHovered{ tokens::AccentHover };
	/// The line around it while it is not checked.
	glm::vec4 BorderTint = tokens::BorderStrong;
	/// The same line under the mouse.
	glm::vec4 BorderHoveredTint = tokens::TextMuted;
	/// The ring around it while the keys have brought the focus to it.
	glm::vec4 FocusTint = tokens::Accent;
	float BoxSize = 15;
	Margin LabelPadding{ 6, 0, 0, 0 };
	bool operator==(const CheckBoxStyle&) const = default;
};

// ---- SliderStyle -----------------------------------------------------------

struct SliderStyle
{
	WISP_STYLE_TYPE(SliderStyle)
	Brush Track;
	Brush Fill;
	Brush Thumb;
	Brush ThumbHovered;
	Brush ThumbDragged;
	/// The line around the track.
	glm::vec4 TrackBorderTint = tokens::Border;
	/// The line around the thumb.
	glm::vec4 ThumbBorderTint = tokens::BorderStrong;
	/// The same line under the mouse and while it is dragged.
	glm::vec4 ThumbBorderHoveredTint = tokens::Accent;
	/// The ring around the thumb while the keys have brought the focus to it.
	glm::vec4 FocusTint = tokens::Accent;
	float TrackHeight = 4;
	float ThumbSize = 13;
	bool operator==(const SliderStyle&) const = default;
};

// ---- ProgressBarStyle ------------------------------------------------------

struct ProgressBarStyle
{
	WISP_STYLE_TYPE(ProgressBarStyle)
	Brush Track;
	Brush Fill;
	Brush Marquee;
	bool operator==(const ProgressBarStyle&) const = default;
};

// ---- EditableTextStyle -----------------------------------------------------

struct EditableTextStyle
{
	WISP_STYLE_TYPE(EditableTextStyle)
	Brush Background;
	Brush HoveredBackground;
	Brush FocusedBackground;
	glm::vec4 SelectionTint = tokens::WithAlpha(tokens::Accent, 0.38f);
	glm::vec4 CaretTint = tokens::TextPrimary;
	glm::vec4 BorderTint = tokens::Border;
	glm::vec4 BorderHoveredTint = tokens::BorderStrong;
	glm::vec4 FocusTint = tokens::Accent;
	glm::vec4 TextTint = tokens::TextPrimary;
	glm::vec4 PlaceholderTint = tokens::TextMuted;
	/// The space between its edge and the text.
	glm::vec2 Padding{ 6.0f, 4.0f };
	/// How round its corners are.
	float CornerRadius = tokens::RadiusSmall;
	bool operator==(const EditableTextStyle&) const = default;
};

// ---- PopupMenuStyle ---------------------------------------------------------

/// How a list that pops up looks, a menu or what a Dropdown opens.
struct PopupMenuStyle
{
	/// The card it is on.
	WISP_STYLE_TYPE(PopupMenuStyle)
	Brush Background{ tokens::Popup };
	/// The line around the card.
	glm::vec4 BorderTint = tokens::BorderStrong;
	/// A row under the mouse or picked by the keys.
	Brush Hovered{ tokens::AccentFill };
	/// A row that is pressed.
	Brush Pressed{ tokens::AccentFillPressed };
	/// A row's words.
	glm::vec4 TextTint = tokens::TextPrimary;
	/// The words, icon and check of a row under the mouse.
	glm::vec4 TextHoveredTint = tokens::TextOnAccent;
	/// Shortcuts, headings and what stands in the empty filter.
	glm::vec4 MutedTint = tokens::TextMuted;
	/// The icon ahead of a row's words.
	glm::vec4 IconTint = tokens::TextSecondary;
	/// The check of a row that is on, and the line of the filter being typed in.
	glm::vec4 AccentTint = tokens::Accent;
	/// The filter's field.
	Brush Field{ tokens::Field };
	/// The line around the empty filter.
	glm::vec4 FieldBorderTint = tokens::Border;
	/// How high a row is.
	float RowHeight = 26.0f;
	/// How round the card's corners are.
	float CornerRadius = tokens::RadiusMedium + 1.0f;
	/// Whether both look the same.
	bool operator==(const PopupMenuStyle&) const = default;
};

// ---- DropdownStyle ---------------------------------------------------------

/// How a Dropdown's closed box looks.
struct DropdownStyle
{
	/// The box.
	WISP_STYLE_TYPE(DropdownStyle)
	Brush Background{ tokens::Field };
	/// The box under the mouse.
	Brush HoveredBackground{ tokens::FieldHover };
	/// The line around it.
	glm::vec4 BorderTint = tokens::Border;
	/// The line under the mouse.
	glm::vec4 BorderHoveredTint = tokens::BorderStrong;
	/// The line while it is open or has the focus.
	glm::vec4 FocusTint = tokens::Accent;
	/// The words.
	glm::vec4 TextTint = tokens::TextPrimary;
	/// The arrow.
	glm::vec4 IconTint = tokens::TextSecondary;
	/// The space between its edge and the words.
	glm::vec2 Padding{ 8.0f, 4.0f };
	/// How round its corners are.
	float CornerRadius = tokens::RadiusSmall;
	/// The list it opens.
	PopupMenuStyle Popup;
	/// Whether both look the same.
	bool operator==(const DropdownStyle&) const = default;
};

// ---- PanelStyle (used by Border) -------------------------------------------

struct PanelStyle
{
	WISP_STYLE_TYPE(PanelStyle)
	Brush Background;
	Margin Padding{ 8, 8, 8, 8 };
	bool operator==(const PanelStyle&) const = default;
};

// ---- TabStyle (dock TabWell / DockTab) --------------------------------------

struct TabStyle
{
	WISP_STYLE_TYPE(TabStyle)
	Brush Active;
	Brush Inactive;
	Brush Hovered;
	Brush ContentBackground;
	glm::vec4 LabelTint{ 0.8f, 0.8f, 0.85f, 1.0f };
	glm::vec4 LabelActiveTint{ 1.0f, 1.0f, 1.0f, 1.0f };
	Brush CloseButton;
	glm::vec4 CloseTint{ 0.6f, 0.6f, 0.65f, 1.0f };
	float TabHeight = 34.0f;
	Margin TabPadding{ 10, 0, 10, 0 };
	bool operator==(const TabStyle&) const = default;
};

// ---- DockStyle (dividers, floating panels, drop targets) -------------------

struct DockStyle
{
	WISP_STYLE_TYPE(DockStyle)
	Brush Divider;
	float DividerThickness = 5.0f;
	float DividerGrabPad = 6.0f;
	Brush FloatingTitleBar;
	Brush FloatingTitleBarInactive;
	glm::vec4 FloatingTitleTint{ 0.8f, 0.8f, 0.85f, 1.0f };
	float FloatingTitleHeight = 30.0f;
	glm::vec4 DropPreviewTint{ 0.2f, 0.45f, 0.9f, 0.30f };
	Brush DiamondIdle;
	Brush DiamondHovered;
	glm::vec4 DiamondTint{ 0.8f, 0.8f, 0.85f, 1.0f };
	glm::vec2 FloatingMinSize{ 240.0f, 160.0f };
	bool operator==(const DockStyle&) const = default;
};

// ---- ColourPickerStyle ------------------------------------------------------

struct ColourPickerStyle
{
	WISP_STYLE_TYPE(ColourPickerStyle)
	glm::vec4 SwatchBorder{ 0.45f, 0.45f, 0.55f, 1.0f };
	glm::vec4 SwatchBorderHovered{ 0.7f, 0.7f, 0.8f, 1.0f };
	glm::vec4 SwatchBorderPressed{ 0.95f, 0.95f, 1.0f, 1.0f };
	float SwatchBorderWidth = 1.0f;
	glm::vec4 PopupBackground{ 0.09f, 0.09f, 0.13f, 1.0f };
	glm::vec4 BarThumb{ 1.0f, 1.0f, 1.0f, 1.0f };
	float BarThickness = 14.0f;
	glm::vec2 PlaneSize{ 160.0f, 160.0f };
	glm::vec2 WheelSize{ 180.0f, 180.0f };
	float PopupPadding = 8.0f;
	glm::vec4 LabelTint{ 0.8f, 0.8f, 0.85f, 1.0f };
	bool operator==(const ColourPickerStyle&) const = default;
};

} // namespace wisp
