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

	TEST_CASE("wisp editable text: a letter of more than one byte is one letter to the keys")
	{
		constexpr int kBackspace = 259, kDelete = 261, kRight = 262, kLeft = 263;
		EditableText field(nullptr, InvalidFont, 14.0f, "");
		field.OnFocusReceived();
		for (const uint32_t letter : { 0x151u, 0x72u, 0x20ACu, 0x1F6A2u }) // two, one, three and four bytes
			field.OnTextInput(letter);
		CHECK(field.GetText() == "\u0151r\u20AC\U0001F6A2");
		field.OnKeyDown(kBackspace, 0);
		CHECK(field.GetText() == "\u0151r\u20AC");
		field.OnKeyDown(kLeft, 0);
		field.OnTextInput('x');
		CHECK(field.GetText() == "\u0151rx\u20AC");
		field.OnKeyDown(kDelete, 0);
		CHECK(field.GetText() == "\u0151rx");
		for (int i = 0; i < 5; i++)
			field.OnKeyDown(kLeft, 0);
		field.OnKeyDown(kRight, 0);
		field.OnKeyDown(kBackspace, 0);
		CHECK(field.GetText() == "rx");
	}

}
