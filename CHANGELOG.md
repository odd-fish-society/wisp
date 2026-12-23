# Changelog

Each release is an annotated tag (`v0.x.0`, or `v0.x.y` for a release of
fixes only) whose message is the entry below. Versions before 1.0 may change
the API; every entry says what callers need to change.

## Unreleased

Curve and gradient editors, and the layout panels a visual editor needs. A
disabled widget (`SetEnabled(false)`) now takes no input and no focus.

- `wisp::CurveEditor` edits a curve over 0..1 (tmath's `CurveKey`): drag
  keys and their slopes, add keys with a double-click or a right-click,
  remove them with a right-click or Delete; `OnEdited` while a drag runs,
  `OnCommitted` once it ends.
- `wisp::GradientEditor` edits a colour gradient (tmath's `GradientStop`):
  click the bar to add a stop, drag its marker, right-click or Delete to
  remove it, and edit the selected stop's colour and alpha with its swatch.
- Their headless models, `wisp::curve::CurveModel` and `GradientModel`
  (keys and stops in order, the selection kept on its item across a move,
  the hit tests), tested in `wisp_tests`.
- A menu, a tooltip or any popup opened near the window's right or bottom
  edge moves back inside the window (`UIApplication::ShowPopupAt`).
- tmath is pinned after 0.2.1 (its curves and gradients).
- `LineLayout`, `LayerLayout` and `GridLayout` keep their children in the same
  slots (space around, size, limits, alignment, share of the room, opacity),
  and take children in, out and to another place while they live.
- `ScaleBox` works: its child lives in a space of its own, is painted scaled
  with its text made at the size it is seen at, and gets the pointer where it
  sees it. `UIApplication::ToWidget` and `ToWindow` go between the two.
- `ButtonStyle` has an outline, `Button::SetStyle` sets it whole, `TextBlock`
  takes another font (`SetFont`) and an alignment (`SetAlign`), and `Image`
  keeps its picture's shape (`SetFit`).
- A `Dropdown` has a style of its own, `DropdownStyle`, instead of a panel's;
  a `ScrollBox` can want its content's height (`SetFitContent`), and a
  `Border` takes a padding for each side.
- `code::EditorModel` says whether there is something to undo or redo.
- `wisp::FindWords` finds where words were painted, for a test that uses the
  interface by what is read on it.
- An `EditableText` keeps its words inside the field and follows the caret
  along a line too long for it.
- Text under a `ScaleBox` stands on whole pixels, so its letters share a line.
- `EditorModel::CanUndo` / `CanRedo`, and `kit::AddEmptyState` takes the width
  its hint wraps at.
- A `Button` tells when it is hovered, unhovered, pressed, released, clicked,
  double-clicked, focused and unfocused (`SetOnHovered` and the rest), and
  whether it is hovered or pressed now. A press that is dragged off it and back
  clicks, as buttons do elsewhere, and its release is told before its click.
- While a widget has the mouse, nothing beside it is entered. A widget that is
  disabled under the pointer is left, one that is enabled there is entered, and
  what was under the pointer is left when that leaves the window.
- `Widget::OnMouseCaptureLost` is told to a widget whose captured mouse is taken
  away, and `Widget::OnFocusClick` is Enter or Space on the focused one, which a
  disabled widget no longer gets.
- A `Slider` tells when the mouse takes hold of it and lets go
  (`SetOnCaptureBegin`, `SetOnCaptureEnd`), its arrow keys move it by its step
  and tell, and Enter leaves it where it is. `EditableText::SetOnFocusLost`
  tells when a field is left, and `Dropdown::SetOnOpening` before its list opens.
- A press of the mouse elsewhere ends the typing in an `EditableText`, before
  what was pressed is told (`Widget::EndsOnPressElsewhere`). A Save button finds
  what was typed.
- The keyboard focus has a ring of its own on buttons, checkboxes and sliders,
  in place of looking like the mouse. It shows once Tab or an arrow key moves
  the focus and goes with the next press of the mouse
  (`UIApplication::IsFocusVisible`).
- Popup menus have a style, `PopupMenuStyle`, and a `Dropdown` opens its list in
  its own style's (`DropdownStyle::Popup`). Checkboxes and sliders take every
  colour they draw with from their style, and fields and dropdowns their padding
  and corners.
- A `ValueBox` takes what was typed as soon as it is left, and can show words in
  place of 0 (`SetZeroText`).
- A dock panel can say which panel it opens beside (`PanelDef::Beside`), and a
  `Dropdown` under a `ScaleBox` opens a list as large as it is seen.
- A dock well can have its window's whole room: double-click a tab, or
  `DockState::Maximize`. The button at the end of its tabs, or a panel brought up
  in another well, ends it.
- `ScrollBox::ScrollIntoView` and `ScrollBox::Reveal` scroll just as far as it
  takes to show a widget. Moving the focus with Tab or the arrow keys does it.
- `EditableText` treats a letter of more than one byte as one: Backspace,
  Delete, the arrow keys, a click and the drawn caret were a byte apart.

## 0.10.0

The UI on high-dynamic-range targets. Callers need no change: a target of
the format Init was given draws exactly as before.

- On a target of half or single floats (a swapchain presenting extended
  linear sRGB, scRGB) every UI shader decodes its sRGB colours and scales
  them so white reads `RhiRenderer::SetLinearWhite`'s value (1 by default;
  2.5375 puts it at 203 nits), so the interface reads the same as in
  standard dynamic range. Blending then happens in linear light.
- `RhiRenderer::PrepareTarget(format)` makes the pipelines for another
  target format (at most four); `RhiFrameClient` prepares each window's
  `TargetFormat` in its update, so a window whose swapchain changes format
  keeps drawing. `RenderBatches` and `RhiFrameClient::Draw` take the
  target's format (B8G8R8A8 by default); a format never prepared draws
  nothing.

## 0.9.0

Text prompts. Callers need no change.

- `MessageBox::ShowTextPrompt(fc, fh, fontSize, title, message, initial,
  acceptLabel, onAccept)` asks for one line (a name). The field starts
  with `initial` selected, so typing replaces it. Enter or the accept
  button hands the text to `onAccept`, which returns why it cannot be used
  (shown under the field; the prompt stays open) or an empty string (the
  prompt closes). Escape, Cancel or a click outside close it with no
  action.
- `EditableText::SetOnCommitted` makes Enter (without Shift) hand the text
  to a callback instead of toggling the edit state, `SetOnCancelled` makes
  Escape call one, and `SelectAll` selects the whole text.
- Fixed: a popup closed from a key stayed open. `RequestDismissPopups`
  flushed only after mouse events; Enter in a prompt's field, and Enter or
  Space on a focused dialog button, now close it too.
- Fixed: a wrapped `TextBlock` line could begin with a space. Painting drew
  the space that overflowed a line at the start of the next one;
  `MeasureText` already ended the line there.
- New icons: `TerrainSculpt`, `TerrainSmooth` and `TerrainFlatten` (and
  their codepoints), and every icon in `Icons.h` now has a user doc.

## 0.8.1

A fix only; callers need no change.

- Fixed: a tint or gradient channel past 1 or below 0 wrapped when the
  batcher made it a vertex byte (a colour swatch showing an HDR colour of
  1.25 drew dark); it now saturates.

## 0.8.0

The Markdown parser is Lantern's. Needs Lantern 0.1.0. `wisp::doc`
(`Wisp/Doc/Markdown.h`) is `lantern::md` (`lantern/Markdown.h`): the same
parser and document tree under a new name; `DocView` takes a
`lantern::md::Document`.

- The code tokenizers are Lantern's too (`lantern/Code.h`, `lantern::code`:
  `ITokenizer`, `Token`, `TokenKind`, `LuauTokenizer`, `LuauSyntax`):
  `CodeEditor` and `DocView`'s `Tokenizer` hook take them. The `wisp_text`
  plugin and its suite are gone; link `lantern/code` instead.
- `DocView::ScrollToAnchor` and a page's anchors use the parser's heading
  anchors (`lantern::md::Block::Anchor`, unique in the page).
- The docs are built with Lantern (`docs.cluau`: an overview page and the
  headers' reference); CI runs `lantern check`, and each release attaches
  the docs database and publishes the site to GitHub Pages.
- Kiln includes Lantern's workspace from its pin. The CMake build has no
  Lantern build to call, so it builds `lantern::core` from the pinned
  sources (`-DWISP_LANTERN_DIR` uses a checkout), and `lantern::code`
  with it, unless the host has the targets.
- Builds with Kiln 0.7 or later (Lantern's workspace includes cluau's,
  which needs it).

## 0.7.0

Wisp on WebGPU, and the gallery in a browser. Needs Hearth 0.16.0.
`RhiRenderer::WrapImage(void* nativeImage, ...)` is
`WrapTexture(rhi::TextureHandle, width, height)`, and `Init` takes the
targets' colour format (default B8G8R8A8).

- The UI shaders carry a WebGPU form: each GLSL source has a
  `WISP_TARGET_WEBGPU` branch (the texture as group 0's texture and
  sampler, the y flipped for WebGPU's clip space), whose WGSL - glslang,
  then tint - is committed beside the SPIR-V. The Vulkan SPIR-V is
  unchanged but for the rounded box's fragment shader, which takes the
  outline's derivative before its branch (WGSL's uniformity rule; the same
  pixels). The CMake shader tools fetch the pinned Dawn release's tint
  (`-DWISP_TINT` names another) and check both forms.
- The text and image pipelines bind their texture through a resource table
  (`SetResources`); nothing binds the global set by hand.
- `WrapTexture` wraps a program's texture as a one-mip view sampled
  linearly and clamped (what the native-image wrapper did, on both
  devices).
- The Applet names no Vulkan type; in a browser no panel tears out into a
  window of its own (`CanOpenWindows` is false), and the colour picker
  cannot sample the screen.
- The gallery starts through `hearth::App::Main`, and `wisp_gallery_web`
  builds it for the web (from a workspace with a web toolchain and an
  `emdawnwebgpu` plugin).
- `RhiRenderer` records each frame from the textures taken when that frame
  was prepared (per frame slot, beside the staging buffers), never from the
  shared atlas handle or texture table: the next frame's prepare on the loop
  thread could rebuild the atlas while the record read it, binding an
  invalid handle or a new atlas against the old glyph positions.

## 0.6.0

Wisp builds on Hearth 0.14.0. A host that reached Hearth's Vulkan presenter
through `Wisp/Rhi/RhiFrameClient.h` includes it itself.

- Hearth is pinned at 0.14.0, for Kiln and for CMake. Its GPU layer
  changed between 0.7.0 and 0.14.0 (resource tables, texture usage flags,
  one presenter interface for Vulkan and WebGPU); Hearth's CHANGELOG.md
  says what a host that uses it directly changes.
- `RhiFrameClient.h` includes only Hearth's backend-neutral
  `hearth/rhi/Presenter.h` (the frame-client types), not the Vulkan
  `WindowPresenter.h`, and the frame client no longer includes Hearth's
  Vulkan device.

## 0.5.1

Wisp builds on Hearth 0.7.0. Existing callers don't need to change.

- Hearth is pinned at 0.7.0, for Kiln and for CMake; it builds on loom
  0.21.2 (from 0.9.0). Wisp calls no loom API itself, but a host that
  runs its own thread pool for Hearth's `App` needs loom 0.21 or later
  (Hearth's CHANGELOG.md says what changed).

## 0.5.0

Wisp builds with Kiln. Existing callers don't need to change.

- Wisp builds with [Kiln](https://github.com/odd-fish-society/kiln) 0.6 or
  later (`kiln build wisp_text_tests wisp_tests wisp_rhi_gpu_tests
  wisp_gallery`), which fetches Hearth and tmath, includes their
  workspaces (so their libraries come too) and fetches RapidJSON, stb and
  hamr, each at its pin, into the checkout's `.kiln/` folder. The `wisp`
  plugin's modules are `wisp` (the UI and its renderer on Hearth's GPU
  layer), `fonts` and `applet` (with the `wisp_applet` feature) and `im`
  (with `wisp_applet` or `wisp_im`); `wisp_text` is a plugin of its own,
  and so are the gallery and each suite, each with its target. A Kiln workspace that includes Wisp's
  and Hearth's or tmath's itself, or has a plugin for one of their
  libraries, uses its own. The CMake build stays, at the same pins; its
  examples build in `build-cmake/`, because `build/` holds the Kiln
  targets.
- Wisp builds on Hearth 0.6.0 and tmath 0.2.0, and the suite's test
  library is hamr 0.2.1.
- Wisp is under the Odd Fish Society License.

## 0.4.0

The immediate-mode layer. Every change is an addition: no caller needs to
change.

- `wisp::im` (`Wisp/Im/Immediate.h`): `ImmediateHost`, a widget whose
  frame function describes its content every frame through `im::Context`.
  Calls are matched by id to retained widgets (created the first time,
  updated after, destroyed when no call reaches them); results are what
  the widget saw since the last frame. Layout scopes (rows, columns, a
  scroll box, fields, collapsible sections, tree nodes, tables) and the
  calls `Text`, `Heading`, `KeyValue`, `Button`, `Checkbox`, `Radio`,
  `Slider`, `DragFloat`, `DragInt`, `InputText`, `Dropdown`, `ColourEdit`,
  `ProgressBar`, `Plot`, `Image` and `Widget<T>` for any retained widget.
  A 500-widget frame costs about 0.02 ms in a release build.
- `UIApplication::AddFrameCallback(anchor, fn)` / `RemoveFrameCallback`: a
  function run at the start of each frame of the window holding `anchor`,
  before its animation tick and layout.
- `BoxPanel::ReleaseChild`, `InsertChild`, `GetChild`;
  `kit::MakeSectionHeading` and `kit::MakeKeyValue` (the heading and the
  key/value row as widgets; `AddSectionHeading`/`AddKeyValue` use them);
  `TextBlock::GetText`, `Spacer::SetSize`, `Image::SetBrush`/`GetBrush`.
- `wisp_gallery --widgets immediate` builds the Widgets panel with
  `wisp::im`; CI requires its capture to equal the retained panel's.

## 0.3.0

Applets: Wisp as a program of its own, on Hearth's `hearth::App`.

- Built on Hearth 0.5.0.
- `wisp::applet` (`Wisp/Applet/Applet.h`): `wisp::Applet` starts the
  application with `RhiRenderer`, puts the main window's `RhiFrameClient`
  on the app's presenter, routes the platform's events to Wisp by window,
  and is the dock's `WindowHost` (a torn-out panel gets its own window and
  presenter; none offscreen). `--input-script <json>` plays recorded input
  (move, click, down, up, wheel, key, text by frame) as platform events,
  and a capture waits for its last frame.
- `wisp::fonts` (`Wisp/Fonts/HouseFaces.h`): JetBrains Mono Regular,
  Medium and SemiBold and TinyIcons built in, added with the icon fallback
  (`AddHouseFaces`) and set as the font roles (`ApplyHouseFaces`). The
  arrays are generated from `fonts/ttf/` (`cmake -DMODE=update -P
  fonts/Embed.cmake`); CI checks them.
- `wisp_gallery` (`gallery/`): every base widget, the dock with a panel in
  a second window, the code editor, a graph canvas, the charts and the
  document view. CI captures it offscreen on lavapipe, twice, and compares
  the two.
- The GPU suite draws: an applet's root read back from the offscreen
  image, and the input script clicking a button.

Nothing changes for callers of 0.2. Wisp needs Hearth 0.5.0 (for
`hearth::app`; `-DWISP_APPLET=OFF` builds without the applet and the
gallery).

## 0.2.0

Wisp's GPU renderer: TinyEngine's UI renderer and frame client, as
`wisp::rhi`.

- Built on Hearth 0.3.0.
- `wisp::rhi` (the `WISP_RHI` option, on by default): the UI drawn with
  Hearth's GPU layer.
  - `RhiRenderer`: an `IUIRenderer` that builds its pipelines from the
    built-in shaders and keeps its textures on Hearth's device.
    `WrapImage` shows an image the program owns.
  - `RhiFrameClient`: one of Hearth's `FrameClient`s. It builds a window's
    batches in the update and records them in a "Wisp UI" pass over the
    swapchain. `Draw` records them into a pass of the program's own (an
    offscreen target).
- The UI shaders' GLSL is in `rhi/shaders/`, with its SPIR-V committed
  beside the renderer. `WISP_SHADER_TOOLS` adds `wisp_shaders_check` and
  `wisp_shaders_update`, built with glslang 16.0.0. CI fails when the
  committed SPIR-V does not match the GLSL.
- The suite gains `wisp_rhi_gpu_tests` (run on Mesa's lavapipe in CI).

Nothing changes for callers of 0.1: `wisp::rhi` is new, and `wisp::wisp`
still names no GPU API.

## 0.1.1

- Built on Hearth 0.1.1: Hearth 0.1.0 names a GLFW commit that can no
  longer be fetched, so Wisp 0.1.0 does not build from source.

Nothing changes for callers.

## 0.1.0

The first release: TinyEngine's UI library as a library of its own, moved
out with its history.

- Built on Hearth 0.1.0 and tmath 0.1.0.
- `wisp::wisp` on Hearth's platform and host seam and on tmath; nothing
  else of the program's is linked.
- `UIApplication::Init(UIApplicationDesc)`: the fonts, the platform, the
  renderer and the render-idle wait are the program's. `UpdateWindow`
  builds a window's frame (into an optional `FrameArena`) and
  `GetFrameBatches` hands its batches to the program's record.
- `IUIRenderer` (`Wisp/Renderer.h`): textures and the per-window
  `WindowRenderState`; the renderer is the program's.
- `WindowHost` (`Wisp/Docking/WindowHost.h`): the OS windows a torn-out
  dock window needs. Without one, torn-out panels stay in the layout.
- `wisp::text`: the Markdown parser and the Luau tokenizer, with no UI.
- The suite on hamr's test library (`wisp_tests`, `wisp_text_tests`).
