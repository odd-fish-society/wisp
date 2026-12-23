// What a button tells, through the application as a window would drive it: a
// renderer that draws nothing, and frames asked for by hand.

#include "Wisp/Application.h"
#include "Wisp/Components/Button.h"
#include "Wisp/Components/EditableText.h"
#include "Wisp/Components/Layout.h"
#include "Wisp/Renderer.h"

#include "hamr/test.h"

#include <memory>
#include <string>
#include <utility>

namespace wisp::button_tests {

	class NoRenderer : public IUIRenderer
	{
	public:
		uint64_t CreateTexture(uint32_t, uint32_t, const uint8_t*) override { return 1; }
		void UpdateTexture(uint64_t, uint32_t, uint32_t, uint32_t, uint32_t, const uint8_t*) override {}
		void DestroyTexture(uint64_t) override {}
		std::unique_ptr<WindowRenderState> CreateWindowState() override { return nullptr; }
		void PrepareFrame(const BatchedDrawData&, WindowRenderState&, uint64_t) override {}
	};

	// Two buttons 100 wide and high, side by side, that write down what they
	// tell. (It draws nothing: a batch would want a render state.)
	struct Window
	{
		std::string Heard;
		Button* A = nullptr;
		Button* B = nullptr;
		LayerLayout* Root = nullptr;

		Window()
		{
			UIApplicationDesc desc;
			desc.Renderer = std::make_unique<NoRenderer>();
			UIApplication::Init(std::move(desc));
			auto root = std::make_unique<LayerLayout>();
			Root = root.get();
			A = Add("a", 0.0f);
			B = Add("b", 100.0f);
			UIApplication::Get().SetRootWidget(std::move(root));
			Move(300, 300);
		}
		~Window() { UIApplication::Shutdown(); }

		Button* Add(const char* name, float x)
		{
			auto button = std::make_unique<Button>();
			ButtonStyle none;
			none.Normal.Tint = none.Hovered.Tint = none.Pressed.Tint = none.FocusTint = glm::vec4(0.0f);
			button->SetStyle(none);
			const auto tell = [this, name](const char* what) { return [this, name, what]() { Heard += std::string(name) + what + " "; }; };
			button->SetOnClicked(tell(":clicked")).SetOnDoubleClicked(tell(":double")).SetOnPressed(tell(":pressed")).SetOnReleased(tell(":released"));
			button->SetOnHovered(tell(":hovered")).SetOnUnhovered(tell(":unhovered")).SetOnFocused(tell(":focused")).SetOnUnfocused(tell(":unfocused"));
			LayoutSlot slot;
			slot.Size = { 100.0f, 100.0f };
			slot.Align = { HAlign::Left, VAlign::Top };
			slot.Space.Left = x;
			return static_cast<Button*>(Root->AddChild(std::move(button), slot));
		}
		void Frame() { UIApplication::Get().UpdateWindow(nullptr, 400, 400, m_Frame++, nullptr); }
		void Move(float x, float y)
		{
			UIApplication::Get().SetMousePosition(nullptr, { x, y });
			Frame();
		}
		void Down(int button = 0) { UIApplication::Get().OnMouseButtonDown(nullptr, button); }
		void Up(int button = 0) { UIApplication::Get().OnMouseButtonUp(nullptr, button); }
		std::string Take() { return std::exchange(Heard, {}); }

	private:
		uint32_t m_Frame = 0;
	};

	TEST_CASE("wisp button: hovered, pressed, released, clicked and unhovered, in that order")
	{
		Window w;
		CHECK(w.Take().empty());
		w.Move(50, 50);
		CHECK(w.Take() == "a:hovered ");
		CHECK(w.A->IsHovered());
		w.Move(60, 50);
		CHECK(w.Take().empty());
		w.Down();
		CHECK(w.Take() == "a:pressed ");
		CHECK(w.A->IsPressed());
		w.Up();
		CHECK(w.Take() == "a:released a:clicked ");
		CHECK_FALSE(w.A->IsPressed());
		w.Move(150, 50);
		CHECK(w.Take() == "a:unhovered b:hovered ");
		w.Move(150, 300);
		CHECK(w.Take() == "b:unhovered ");
	}

	TEST_CASE("wisp button: a press that leaves it is released without a click, and clicks when it is back")
	{
		Window w;
		w.Move(50, 50);
		w.Down();
		w.Take();
		w.Move(150, 50); // over the other, which hears nothing while this one has the mouse
		CHECK(w.Take() == "a:unhovered ");
		CHECK(w.A->IsPressed());
		w.Up();
		CHECK(w.Take() == "a:released ");
		w.Frame();
		CHECK(w.Take() == "b:hovered ");

		w.Move(50, 50);
		w.Down();
		w.Move(150, 50);
		w.Move(50, 50);
		w.Take();
		w.Up();
		CHECK(w.Take() == "a:released a:clicked ");
	}

	TEST_CASE("wisp button: another button does not take the press away")
	{
		Window w;
		w.Move(50, 50);
		w.Down();
		w.Take();
		w.Down(1);
		w.Up(1);
		w.Move(300, 300);
		CHECK(w.Take() == "a:unhovered ");
		w.Up();
		CHECK(w.Take() == "a:released ");
	}

	TEST_CASE("wisp button: a second click close to the first is a double one, and a third begins again")
	{
		Window w;
		w.Move(50, 50);
		w.Take();
		for (int i = 0; i < 3; i++)
		{
			w.Down();
			w.Up();
		}
		CHECK(w.Take() == "a:pressed a:released a:clicked a:pressed a:released a:clicked a:double a:pressed a:released a:clicked ");
	}

	TEST_CASE("wisp button: the keys focus it and press it, and that is no hover")
	{
		Window w;
		UIApplication& app = UIApplication::Get();
		app.OnKeyDown(nullptr, 258, 0);
		CHECK(w.Take() == "a:focused ");
		CHECK_FALSE(w.A->IsHovered());
		app.OnKeyDown(nullptr, 257, 0);
		CHECK(w.Take() == "a:pressed a:released a:clicked ");
		app.OnKeyDown(nullptr, 258, 0);
		CHECK(w.Take() == "a:unfocused b:focused ");
		w.B->SetEnabled(false);
		app.OnKeyDown(nullptr, 257, 0);
		CHECK(w.Take().empty());
	}

	TEST_CASE("wisp button: the focus is shown once the keys moved it, until the mouse is pressed")
	{
		Window w;
		CHECK_FALSE(UIApplication::IsFocusVisible());
		UIApplication::Get().OnKeyDown(nullptr, 258, 0);
		CHECK(UIApplication::IsFocusVisible());
		w.Move(150, 50);
		CHECK(UIApplication::IsFocusVisible());
		w.Down();
		CHECK_FALSE(UIApplication::IsFocusVisible());
		w.Up();
		UIApplication::Get().OnKeyDown(nullptr, 262, 0);
		CHECK(UIApplication::IsFocusVisible());
	}

	TEST_CASE("wisp button: a press ends the typing in a field before it is told")
	{
		Window w;
		auto made = std::make_unique<EditableText>(nullptr, InvalidFont, 14.0f, "Rope");
		EditableText* field = made.get();
		field->SetFrameless(true); // (it draws nothing)
		field->SetOnFocusLost([&w](const std::string& text) { w.Heard += "left:" + text + " "; });
		LayoutSlot slot;
		slot.Size = { 100.0f, 100.0f };
		slot.Align = { HAlign::Left, VAlign::Top };
		slot.Space.Left = 200.0f;
		w.Root->AddChild(std::move(made), slot);
		w.Move(250, 50);
		w.Down();
		w.Up();
		CHECK(UIApplication::Get().GetFocusWidget() == field);
		w.Move(50, 50);
		w.Take();
		w.Down();
		CHECK(w.Take() == "left:Rope a:pressed ");
		CHECK(UIApplication::Get().GetFocusWidget() == nullptr);
		w.Up();
	}

	TEST_CASE("wisp button: disabled and enabled, and the window left, under a pointer that rests")
	{
		Window w;
		w.Move(50, 50);
		w.Take();
		w.A->SetEnabled(false);
		w.Frame();
		CHECK(w.Take() == "a:unhovered ");
		w.Down();
		w.Up();
		CHECK(w.Take().empty());
		w.A->SetEnabled(true);
		w.Frame();
		CHECK(w.Take() == "a:hovered ");
		w.Down();
		w.Up();
		CHECK(w.Take() == "a:pressed a:released a:clicked ");
		UIApplication::Get().OnCursorEntered(nullptr, false);
		w.Frame();
		CHECK(w.Take() == "a:unhovered ");
	}

	TEST_CASE("wisp button: one that is taken away by its own click is told nothing more")
	{
		Window w;
		w.A->SetOnClicked([&w]() {
			w.Heard += "gone ";
			w.Root->ReleaseChild(0);
		});
		w.Move(50, 50);
		w.Take();
		w.Down();
		w.Up();
		CHECK(w.Take() == "a:pressed a:released gone ");
		w.Frame();
		w.Up();
		CHECK(w.Take().empty());
	}

}
