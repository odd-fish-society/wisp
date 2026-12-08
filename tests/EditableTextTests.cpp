// The text field's form callbacks without a window: its keys fired at it
// directly.

#include "Wisp/Components/EditableText.h"

#include "hamr/test.h"

#include <string>

namespace wisp::editable_text_tests {

	constexpr int kEnter = 257;
	constexpr int kEscape = 256;
	constexpr int kShift = 1;

	TEST_CASE("wisp editable text: Enter commits and Escape cancels when the field is a form's answer")
	{
		EditableText field(nullptr, InvalidFont, 14.0f, "Mask 1");
		std::string committed;
		int cancelled = 0;
		field.SetOnCommitted([&](const std::string& text) { committed = text; });
		field.SetOnCancelled([&]() { cancelled++; });

		field.OnKeyDown(kEnter, 0);
		CHECK(committed == "Mask 1");
		field.OnKeyDown(kEscape, 0);
		CHECK(cancelled == 1);

		// Shift+Enter still types a line break, never commits.
		committed.clear();
		field.OnKeyDown(kEnter, kShift);
		CHECK(committed.empty());
		CHECK(field.GetText() == "Mask 1\n");
	}

	TEST_CASE("wisp editable text: SelectAll makes typing replace the text")
	{
		EditableText field(nullptr, InvalidFont, 14.0f, "Old name");
		field.SelectAll();
		field.OnTextInput('N');
		CHECK(field.GetText() == "N");
	}

	TEST_CASE("wisp editable text: without the callbacks Enter and Escape keep their edit behaviour")
	{
		EditableText field(nullptr, InvalidFont, 14.0f, "text");
		CHECK(field.OnKeyDown(kEnter, 0).Handled);
		CHECK(field.OnKeyDown(kEscape, 0).Handled);
		CHECK(field.GetText() == "text");
	}

}
