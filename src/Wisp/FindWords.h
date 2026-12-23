#pragma once
#include "Wisp/Core.h"
#include "Wisp/DrawList.h"

#include <optional>
#include <string_view>

namespace wisp {

// ---- FindWords -------------------------------------------------------------

/// Where words were painted.
struct WordsRect
{
	/// Their upper left corner.
	glm::vec2 Position = { 0.0f, 0.0f };
	/// How wide and high they are.
	glm::vec2 Size = { 0.0f, 0.0f };
	/// Their middle.
	glm::vec2 Centre() const { return Position + Size * 0.5f; }
};

/// Where words were painted, for a test that uses the interface the way a
/// person does, by what is read on it. A line that is exactly `words` is
/// found, or the part of one that is in a colour of its own; an icon is no part
/// of any. `nth` counts from 0 in the order they were painted, with what popups
/// show first. What a clip hides is not there. Spaces are not told apart from
/// none.
std::optional<WordsRect> FindWords(const DrawList& list, std::string_view words, int nth = 0);

} // namespace wisp
