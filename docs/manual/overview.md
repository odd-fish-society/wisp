---
title: Overview
section: guide
order: 0
---

Wisp is a retained-mode UI library for real-time applications and the
tools around them: widgets, layout, popups and menus, drag and drop,
animation, a docking system with torn-out windows, a code editor and a
document viewer. Wisp builds each window's frame into draw batches; the
program's renderer records them.

## The libraries

- **`wisp::wisp`** - the UI: `UIApplication`, the widgets
  (`Wisp/Widgets.h`, `Wisp/Components/`, `Wisp/Composites/`), the
  declarative builder (`Wisp/Declarative.h`), docking (`Wisp/Docking/`),
  the graph view (`Wisp/Graph/`), the code editor's model and widget
  (`Wisp/Code/`, coloured by Lantern's tokenizers), the document view
  (`Wisp/Components/DocView.h`, painting Lantern's Markdown) and the panel
  kit (`Wisp/Kit/`).
- **`wisp::rhi`** - Wisp drawn through Hearth's GPU layer: `RhiRenderer`
  and the frame client a window's presenter runs.
- **`wisp/applet`**, **`wisp/im`**, **`wisp/fonts`** - a small program on
  Hearth's `App` with no engine (`wisp::Applet`), an immediate-mode layer
  over the retained widgets, and the built-in fonts.

Wisp stands on Hearth (the platform, the host seam, the GPU layer), tmath
and Lantern. The reference pages come from Wisp's headers.
