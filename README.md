# RetroFuturaGUI

<!--img width="1280" height="722" alt="demo" src="https://github.com/user-attachments/assets/5d6a6bc7-6c49-4432-8ad6-d2fa5d9db9fd" /-->


RetroFuturaGUI is a signal-slot-based GUI framework written in C++. It merges retro-inspired and modern aesthetics with backward/forward compatibility - hence its name.
The framework is designed for cross-platform use, and its logic can be compiled into a dynamic library, making it accessible from other languages while ensuring compatibility with past, current, and future standards.

https://github.com/user-attachments/assets/537efcf5-85a5-435b-9611-534dfc619f59

https://github.com/user-attachments/assets/9d4e9ba8-d4bf-451e-a5da-26ed630720c5 

https://github.com/user-attachments/assets/0a458df8-0ce0-441d-a0c7-6457e8449a6b







## Why?
There are many C++ GUI frameworks available, but most come with one or more drawbacks: restrictive licensing, enforced use of proprietary containers, inflexible window layouts, limited design capabilities, or poor cross-platform support, often confined to C++ only.
RetroFuturaGUI aims to break these barriers!



## Roadmap
| # | Name | Depends on | Current State |
|------|-----|------------| ---- |
| 1 | Button, Label, Window, MainWindow, Image, Lasagna (3-D Grid), WindowBar with Buttons |  | ✅ |
| 2 | dll/so/dylib compilation for C# and Python support, Widget ID manager | 1 | ✅ | 
| 3 | Linux Support, Font Manager | 2 | ✅ | 
| 4 | More Widgets, Scene, SceneLoader, AudioPlayback, Popups, Tooltip, FileExplorer, Big Refactor | 1 | ✅ | 
| 5 | .bechaml markup language for GUI design 🥣 (**B**eautifully **E**xtended **C**ascading but **H**airbally **A**pplication **M**arkup **L**anguage), StylingManager with flavors, DropShadow, InnerShade | 4 | ✅ |
| 6 | VS Code extension and Jetbrains Plugin with project generator/manager | 5 | ✅ | 
| 7 | Pre-built Prefabs (StepperSlider, SpinBox, Table with Sliders (ScrollTable), Carousel,  Extended Color Pickers, MediaPlayer, LabeledCheckBox) | 6 | ✅ |
| 8 | Interoperability API Exporter | 7 | ✅ |
| 9 | Aesthetics: Flat Design ✅, Frutiger Aero (Win Vista/7, 2000s video game platforms and games), Frutiger Metro, Y2K Futurism ✅, Vaporwave, Outrun/Synthwave ✅, Neumorphism, Glassmorphism/Liquid Glass, Constructivism, Comic/Anime/LoFi, Bauhaus, ... | 8 | | 
| 10 | Android (without Android Studio) ✅, MacOS, iOS support | 8 | | 
| 11 | dll/so/dylib compilation for C ✅, Rust ✅, Zig, Java, JavaScript, TypeScript, Go, Ruby, Lua, Swift, Carbon, Gleam, Goose ✅ | 8 | | 
| 12 | GCN and RVL support (libogc (devkitPro)) | 8 | | 
| 13 | XBox series Support (all XBox consoles, not just the Series series, du'h) (DirectX), DirectX for Windows | 8 | | 
| 14 | Dreamcast support (OpenGL 1.5 + PVR APi) | 8 | | 
| 15 | Café OS support (GX2 (devkitPro)) | 8 | | 
| 16 | Citrus support (citro3d/citro2d (devkitPro)) | 8 | | 
| 17 | Switch support (deko3d (devkitPro)) | 8 | | 
| 18 | PS2 (ps2gl), PS3 (RSXGL), PS4 (OpenOrbis/GNMX/GNM), PS5 (Vulkan) support | 8 | | 

### WIP in detail
- .bechaml (milestone 5). Seven file kinds, the root element naming the kind: Project (read by CMake), AppSettings, Dictionary, Flavors, Aesthetic (the look of the scenes that include it), Scene, Window. Rules address one widget (#OkButton), a flavor (.primary), a widget type (Button) or every widget (*): `#OkButton.Border:Hover = Dictionary.Colors.HoveredLook`. In a scene, a widget's own values come before its flavors, then the Aesthetic's type entries, then .default, then the built-in look. The files are never read at run time: Roux (the config tool, its own repository) turns them into C++ before the build, shaped so hot reload stays possible later. Planned in the .bechaml and Roux repositories. What the library needs:
  - Schema.json: the widget types, parts, settings, setters and value types the generator may call, with a compile check calling every setter in it
  - Widgets built and styled from generated code, building kept apart from styling
- Popups
  - Linux is untested: the owner is set with XSetTransientForHint, and whether the popup stays off the taskbar is up to the window manager
- FileExplorer
  - Linux takes dropped files only once let go, through GLFW: nothing shows where they would land while they hover, and they are always copied (Windows marks the folder under the pointer and moves or copies as Windows does). While rows are dragged out, the system runs the drag in a loop of its own, so the app's windows don't draw until the drop
  - Linux can't drag files out yet: a drag past the window's edge stays the explorer's own
  - From another language it opens over the main window only, and with an extensions string: the named filters stay C++-only. The Python binding (Python 3.14) opens it, gets UTF-8 paths back and can open a follow-up explorer from the result callback
  - Once in five runs, a Cancel click on an explorer opened from another explorer's result callback did nothing (from Python, the first run after a build); not reproduced since
  - Linux is untested: PlatformBridge::FileSystem's Linux side (listing, watching, the trash) and the in-app clipboard are written but have never been compiled


### Implemented Features
<details><summary>CLICK TO EXPAND</summary>

- Styling (every widget, Window, Tooltip and ContextMenu)
  - A widget's look is a set of parts reached by getters: `button.GetBackground().SetColors(...)`, `textBox.GetBorder().SetWidth(...)`, `label.GetText().SetFontFamily(...)`. Beyond Background, Border and Text, widgets hand out their own: GetIndicator and GetGraph (Slider, ProgressBar, Histogram, LineDiagram), GetCheckmark (CheckBox), GetArrow and GetList (drop-downs), GetItemText (ComboBox), GetPreview (ExtendedComboBox), GetItemStyle and GetSeparatorLine (MenuBar), GetFieldStyle and GetCloseButton (WindowTab), GetTrackStyle, GetCellStyle, GetHeaderStyle, GetCellCheckBox and GetSelectionBand (Table), GetHoverText, GetPointMarker and GetLineLabels (LineDiagram, Line3dGraph), GetBoxFaces and GetXAxis, GetYAxis and GetZAxis (GraphHolder), GetHorizontalAxis and GetVerticalAxis (Histogram, LineDiagram), GetPlaceholder, GetCaret and GetSelectedArea (text boxes, Table)
  - Colors per state (Enabled, Disabled, Hover, Clicked, Selected, Invalid), each a list of colors: solid, animated Linear, Radial and Conic Shift gradients, raster patterns (Dotted, Checkered, Striped, Grid), fog, glass, images and recolorable SVGs, grayscale masks
  - Shape: corner radii per corner, each corner rounded or cut off straight (SetCutCorners, the radius as the length cut off), a skew that leans the side edges into a parallelogram while the text stays upright (SetSkew; shadows, glows and a Button's press area lean with it), border widths and gaps, and a gap between the border and the background (SetBorderGap on the widget, per side), which moves over its own transition
  - Effects on backgrounds, borders and text, each with every fill and colors per state that follow their part's state (a state without colors shows the Enabled ones):
    - Drop shadow (GetDropShadow()): angle, distance, blur and scale
    - Glow (GetGlow()): light fading outward over a width. A border glows inward too while it has a gap to the background; EnableGlowOverBackground and EnableGlowOverBorder decide whether the border's and the background's glow cover the other
    - Inner glow (GetInnerGlow()): light fading inward over a width; set off by an angle and a distance in a dark color, it is an inner shadow
    - Flash (GetGlow().GetFlash(), GetInnerGlow().GetFlash()): while the widget is in a color state, a glow's opacity and radius run through steps: a flash-up, a loop repeated a number of times or for as long as the state lasts, and an ending back to the glow's own look, each section timed as a whole. When the state ends, the loop finishes its run before the ending, so a short click still shows the whole flash; a glow that isn't shown still flashes. A text's glows flash their opacity only
    - Their angles, distances, blurs, widths and scales move over the Effects transition. A text renders its effect glyphs once per blur, width and offset, so for those it crossfades from the glyphs at the old values to the new ones; its shadow's angle, distance and scale move as on rectangles
  - Text: any installed font family, weight and slant, sizes in pixels or points, alignment, padding, outline, vertical flow, color emoji, shaping and right-to-left scripts (see Text Renderer)
  - Transitions carry colors, corner radii, positions, sizes, rotations, opacity, border gaps and the effects' geometry to new values over time (see Animation)
- Widgets
  - Label: shows text; it can scroll it through like a ticker (SetScrollSpeed, pixels per second): a horizontal text to the left, a vertical one upward, the other way for a negative speed, cut off the text's padding inside the edges it runs through. It comes back in on the far side once it has left, or repeats right behind itself (EnableScrollRepeat, SetScrollRepeatGap), so it never runs empty
  - SeparatorLine: a line dividing content, with an optional caption set into it: its alignment places the gap (Left or Right SetTextEdgePadding from that end, Center in the middle), the gap stays on the line, and a caption longer than the line is cut at its ends, showing its start, middle or end as aligned. A caption flowing in columns (GetText().SetFlow) makes the line vertical: Left keeps the gap SetTextEdgePadding from the top, Right from the bottom, and the columns are centered across the line
  - Button: click, release, hover, mouse enter and leave actions (OnClick, OnRelease, WhileHover, OnMouseEnter, OnMouseLeave) and a text
  - CheckBox: a boolean value toggled by clicking (OnValueChanged), the Button's actions, optionally mirroring a bool owned elsewhere (EnableInheritedValue)
  - RadioButton and RadioButtonGroup: options of which only one is picked; the group builds and owns its buttons and their labels in a grid (AddRadioButton, GetRadioButton, RemoveRadioButton)
  - ComboBox: picks one text item from a drop-down list (AddItem, SetItemText, RemoveItem, SetIndex, OnIndexChanged, OnItemClicked). With a caption it is a menu, items can be disabled, and the open list covers the widgets around it. SetIndex clamps to the last item and says whether OnIndexChanged fires; removing items keeps the selection on its item, and removing the selected one hands it to the item moving into its place. The list shows up to SetMaxVisibleItemCount rows (8 by default), scrolls by the wheel and opens with the selected item in view; the closed box cuts its text off before the arrow, and a disabled box shows its text disabled and closes its list
  - StringList: texts in rows and columns, all in one style (GetItemText). The markup lists the items (Items={ ... }); the code sets one by its place through std::format (SetItem(0, "Left stick X: {:+.3f}", x), checked at compile time, its arguments numbers, bools or strings), adds and removes them (AddItem, RemoveItem, ClearItems) and reads them back (GetItem, GetItemCount). The rows share the height and the columns (SetColumns) the width; SetFlow fills down each column first or across each row. An unchanged text isn't shaped again, so values set every frame cost nothing while they stay
  - ExtendedComboBox: a drop-down whose rows are whole widgets (AddItem&lt;T&gt;, RemoveItem), with the same row cap and wheel scrolling; removing rows keeps the selection on its row, and a removed selected row hands it to the row moving into its place, as in the ComboBox
  - TextBox and MultilineTextBox: typing with the system's key repeat, Backspace deleting a whole emoji sequence or flag (a diacritic goes on its own), the caret placed by clicks and arrow keys, mouse-drag selection, select all, copy, cut and paste, read-only mode and a placeholder (OnTextChange, OnEnterPressed, OnEnterReleased, OnCopy, OnPaste). The keys go to the text box clicked last, in any window. A TextBox can hold a typed value; a TextBox holding a number takes caps and a step (SetMinValue, SetMaxValue, SetStepSize, StepValue, StepUp, StepDown): SetValue and the steps stay within the caps, and typed text outside them marks it invalid; FitsExpectedType tells whether the text reads as its type
    - Insert mode (the Insert key): typing overwrites the characters after the caret, up to the line's end, and the caret becomes a block behind the character it replaces, reaching halfway into the gaps beside it, in columns too (a bar under it in Table cells)
    - The caret can glide to its new place (GetCaret().SetMoveTransition): every move takes the same time however far it goes, and moves coming faster than that, as with a held arrow key or fast typing, take only the time between them, so the caret keeps pace
  - Slider: a value of any numeric type between a min and a max, set by dragging the indicator, clicking the track or stepping, horizontal or vertical, either direction (OnValueChanged, OnValueSet); StepUp and StepDown step it from a button, as markup can call them (OnClick=@Volume.StepUp)
  - ProgressBar: a Slider's value and display without the dragging
  - Knob: a Slider's value, range, step and signals on a round dial that turns through up to 320° (SetSweep), from the minimum at the lower left over the top to the maximum at the lower right; a press turns it toward the pointer, a drag keeps turning it, the wheel steps it while hovered
  - Their indicator is a Stroke (square corners), a Circle (round, its diameter the smaller of its two sizes) or a Pill (its size kept, rounded fully at the shorter sides); the indicator and the graph stay inside the track's border, following its width when it changes; SetInnerPadding keeps the contents of all four (indicator, graph, bars, lines) further from the border, leaving the background and border in place
  - Histogram: one bar per value of a bound array, read every frame, so data updated in place shows live (SetData); the bars fill the space inside the border and the inner padding evenly, BarInterstice apart
  - LineDiagram: one line per bound data set, live like the Histogram; the hovered line is highlighted with its nearest value, labels at the lines' starts, on hover or both (SetLineLabelMask) and hexadecimal values on request; signals tell which line and data point the pointer hovers or presses (OnHoverChanged, OnHoverEnded, OnPointClicked; GetHoveredPoint asks at any time); lines of different lengths are spaced by the longest set or each stretched across the whole track (SetLineSpacing); a glow all around the lines, their ends and turns included, in their own colors or the glow's (GetLineGlow, EnableGlowLineColor); translucent lines blend once where their pieces overlap at a turn; lines, scatter markers or both (SetGraphMask with LineGraphMask::Line | LineGraphMask::Scatter); the marker on every data point a cross, circle, square, diamond or a triangle pointing left, right, up or down, in its line's color or its own, growing with the hovered line (GetPointMarker)
  - 3D graphs: a GraphHolder inside an Environment is a box whose axes (SetAxisRange) every graph in it draws through, so graphs added to one holder lie over each other for a combined view; it shows its back faces, the lines across them, and each axis' line, numbers and title on the box's lowest or leftmost edge, upright however it is turned (GetXAxis, GetYAxis, GetZAxis, GetBoxFaces); dragging turns it, and the wheel or a pinch over it zooms along every axis, a double-click zooming back (SetInteractionMask with GraphInteractionMask::DragRotation and Zoom, SetViewRotation, SetZoom, SetZoomLimits, OnAxisRangesChanged); what zooming takes past the box is cut at its faces, per fragment (Shader::VolumeClipScope), so the clip distances stay the ClipScopes'; its Environment shows it in perspective (SetPerspective) or flat (Environment::SetOrthographic); other widgets such as Models sit in it at a point of the data (AddWidget with a placement in the axes' values); in markup its graphs go inside `<Items>`, without a place
  - Line3dGraph (an I3dGraph, as the surface and label graphs to come): LineDiagram's lines in 3D, one per bound set of points, as wide on the screen however far away; lines, scatter markers or both (SetGraphMask); markers, labels and the hover text upright on the screen, the labels at the lines' starts, on hover or both (SetLineLabelMask); hover and click signals as LineDiagram's; the line glow
  - Moving graphs by bound values (a Line3dGraph's and a Surface3dGraph's GetDisplacement, a Line3dGraph's GetPulse, any Glow's SetLevel), such as an audio's bands, history and loudness (AudioPlayback::GetLevel): added as the points are laid out each frame, the data untouched; a 3D line's glow is drawn strongest first in bands of coverage, so a glow far wider than the line's pieces stays smooth
  - Math (Misc/Math.hpp): Sine, Cosine, Tangent, Cotangent and their inverses in degrees, exact at multiples of 90° and any angle, with the basics, powers, Pi, Tau, Euler, GoldenRatio and CurrentTime (the frame's milliseconds since start), in f64; FormulaGrid: a grid of values worked out from a formula once a frame, written in .bechaml as a string (Values="0.5 + 0.35 * Math.Sine(720 * Column)") that Roux turns into C++
  - Surface3dGraph (an I3dGraph): a grid of heights as a surface through the box, its columns along X and its rows along Z (SetData, SetGridRange), each point colored by its height through a color map (GetColorMap) over the data's lowest to highest height or a fixed range (SetColorRange); lines along its rows and columns on request (GetGridLines)
  - Diagram axes (Histogram, LineDiagram): GetHorizontalAxis numbers the points or bars by index, GetVerticalAxis the values from MinValue to MaxValue (in hexadecimal for whole numbers while ShowHexNumbers is on); each has a title running along it, range numbers, range lines across the plot and an axis line, all styled as parts. The step between the numbers is the smallest of 1, 2 or 5 times a power of ten whose numbers don't crowd each other, or SetRangeStep's. Shown axes take their room from the plot inside the widget, hidden ones none, and they turn with a vertical widget while their text stays upright
  - ColorPicker: picks a color from a field of every hue, with brightness and optional alpha (SetColor, SetBrightness, SetAlpha, OnColorChanged)
  - ColorPreview: a color over a checkerboard, so transparency reads as such; the dual preview (EnableDualPreview, off by default) shows the same color fully opaque on its other half, side by side or stacked
  - Table: a grid of text, number, color, checkbox and image cells. A big table's tracks and text cells can be built on another thread as a Table::Content and handed over at once (SetContent), which returns the old ones to free elsewhere
    - Cells are typed by what is assigned to them, and editable text cells work like a TextBox, per cell; read-only tracks
    - Row selection (single or multiple, Alt and Shift, a drag band), dragging the selection, keyboard navigation (arrows, Home, End, PageUp, PageDown, Ctrl+A), the mouse wheel and scrolling from outside (a Slider); TableScrollBars keeps a table and the Sliders that scroll it in step both ways, called once a frame (Follow): their ranges follow the content, their indicators the share in view, and a slider is disabled while its axis fits
    - Rename-style editing from code (EditCell, EndEdit), Enter keeps and Escape cancels (OnCellEditEnded)
    - Tab and Shift+Tab keep the edit and open the next or previous editable text cell in reading order, wrapping around, skipping read-only tracks and other cell kinds; the new cell's text is selected, it scrolls into view and its row becomes the selected one. Without an edit, Tab opens the selected row's first editable cell and Shift+Tab its last. The arrow keys move the caret within a cell
    - Star and Fixed track sizes, headers on any side, alternating track colors, double-click and slow double-click (OnRowDoubleClicked, OnRowSlowDoubleClicked)
    - Track states: the track under the pointer shows its Hover colors and the pressed one its Clicked colors, over Selected; checkbox cells' checkmarks take the tracks' icon colors; the header bands get an outer border
    - Costs the same however many rows it holds: only what is in view is drawn, through a pool of shared elements
  - Image: shows a picture file (stb_image formats and SVG) or a decoded picture, its aspect ratio kept; pictures can be decoded on another thread
  - Video: plays a video with its sound (Play, Pause, Stop, Seek, IsPlaying; an audio file's cover art doesn't count as a video) and hands out the sound's levels and frequency bands
  - SvgImage: shows an SVG at any size, its named paths recolorable; it fits the widget at its own proportions, stretches to it (a frame over a whole scene) or covers it (SetImageFit). Rasterized, or drawn from its paths as meshes: sharp at any size and under perspective, a few KB instead of a picture (SvgDrawMode, chosen when it is created); drawn as meshes, a glow around all its shapes together (GetGlow()), fading by the distance to their edges
  - Model: loads 3D models with their textures (Assimp), or in their material's color without one, with a wireframe along the edges of their polygons that can glow (GetWireframe().SetColors, GetWireframe().GetGlow()); what it draws of its meshes is a mask, their textures, a color of its own (SetColor, gray by default, tinting the textures with both) and the wireframe (SetDrawMask(ModelDrawMask::Color | ModelDrawMask::Wireframe)), on the whole model or per mesh (ModelMesh::SetDrawMask, SetColor); a mesh drawn as lines alone shows the edges it doesn't hide or all of them (Wireframe::SetEdges)
  - Tooltip and ContextMenu: every widget can have a tooltip (SetTooltipText), in its own font, the default tooltip font (Tooltip::SetDefaultFontFamily), or else FontManager's default font (FontManager::GetDefaultFontFamily) and a context menu of items and submenus (AddContextMenuItem, AddContextMenuNode); a click on an item closes the menu and reports its index path from the root list down (Connect_OnItemClicked, GetClickedPath), a submenu's row only opens its list. Both open only in the window the cursor is in, at the cursor: for a widget seen through an EnvironmentView, in the view's window
- Containers
  - Every container builds and owns its widgets (AddWidget&lt;T&gt;(name, placement, arguments)), finds them by name (GetWidget&lt;T&gt;) and removes them safely, even from their own slots (RemoveWidget)
  - Lasagna (three-dimensional successor of Grid): lays widgets out in rows, columns and layers, with spans and sizing policies. SetAxisDefinition (or one axis at a time) changes the tracks, their number included, keeping each widget in its cell and span; a widget reaching past the new last track is removed, and its name returned; with two or more layers each is at least 1 px deep, so the widgets of neighbouring layers never mix, under perspective (1 px for the whole window) too. A placement's padding keeps a filling widget that many pixels inside its cell on each side; a negative padding lets it reach past the cell, as a frame behind the content does to meet the window's edges under perspective, where its deeper layer shows slightly smaller. Layers draw from the back to the front, so a translucent widget blends over what lies behind it
  - Prefab: a group of widgets in a root container of its own, treated as one widget: a Lasagna by default, whose rows, columns and layers can be changed after construction, or any other container (SetRootContainer, which generated code calls)
  - Predefined prefabs, source/Prefabs/<Name>/: <Name>.bechaml, the C++ Roux generates from it in generated/ (GenerateLibrary.cmd or .sh runs Roux's library command; Roux is ROUX, else ../Roux), and code written by hand in code/; CMake picks up every prefab folder. A scene places one as <Prefab:StepperSlider Name="Volume" …>, its widgets set by name (<@ActualSlider …>) or by type (<Button …>). First: StepperSlider, a Slider between a step-down and a step-up Button, F32 from 0 to 1 unless an instance gives the Slider another Type. SpinBox: a TextBox holding a number between a step-down and a step-up Button, an I32 from 0 stepping by 1 without caps until an instance sets them on the TextBox. ColorSetup: a ColorPicker, a ColorPreview, H, S, V and A sliders, a hex TextBox and a TextBox per component, shown as RGB(A) 0 to 255, HSV(A) in degrees and percent or RGBF(A) 0 to 1 as its mode ComboBox says, and an Alpha CheckBox that adds or takes away the alpha slider and the fourth component; laid out like Dear ImGui's color picker, all of it showing the same color whichever one the user changed. LabeledCheckBox: a CheckBox with its text beside it, a flat Button whose click toggles the box (CheckBox::Toggle); an instance sets the text on @Caption and the value on @Box. MediaPlayer: plays video and audio files, a video on its screen, an audio file as its sound's frequency bands in a Histogram there unless the instance turns the spectrum off (<@Spectrum Enabled=False/>), with the file's name and Previous, Play/Pause, Stop, Next and Open buttons below; Open picks one or more files in the FileExplorer, which the player remembers in order, and Previous and Next go round them; its code (GetCode&lt;MediaPlayerCode&gt;()) hands a scene the open file's path (GetOpenPath) and tells it when another one opens (OnFileOpened), so the scene can show its metadata. ScrollTable: a Table with a vertical Slider down its right side and a horizontal one along its bottom, each shown only while the table overflows on that axis, in step with the table through TableScrollBars; an instance sets the table on @Content and fills it from code through placed._Content, and its code sets the sliders' thickness in pixels (GetCode&lt;ScrollTableCode&gt;()->SetScrollBarThickness, 14 by default)
  - A prefab's code: <Slot>s and OnBuild=Slots.Initialize in its .bechaml make Roux write a <Name>Code_p base with the slots, and <Name>Code written by hand derives from it (created once, later only given missing slots). The prefab owns that object (Prefab::AdoptCode takes an IPrefabCode, GetCode<T>() hands it out), its widgets connect to the slots, and OnBuild runs once they all are built. OnUpdate=Slots.X runs a slot once a frame (Prefab::Connect_OnUpdate), for code that follows what changes by itself, like a playback ending
  - Environment: a 3D room in which widgets and models sit freely, scaled into its rectangle, optionally clipped, with its own perspective if wanted
  - Carousel: widgets on a ring inside an Environment that turns one place at a time (Next, Previous, SetFrontIndex the shorter way round, OnFrontChanged), around X, Y or Z (SetAxis), over its own transition (SetTurnTransition); every widget faces the eye wherever it is on the ring, through an EnvironmentView's camera too, and draws back to front, and only the ring's near half takes the pointer. A widget that animates itself goes into a Node on the ring, which faces the eye while the widget keeps its motions inside it
  - EnvironmentView: shows an Environment, usually one in another window, through a camera of its own (SetWorld, SetCamera(eye, target, up) in the world's units, SetPerspective(fieldOfView) or SetOrthographic(height)): one world, owned once, seen from several windows, so whatever changes in it shows in every view. The pointer over a view reaches the world's widgets through the camera: hover, clicks, drags, the wheel, typing and open drop-down lists work there as in their own window, once a frame wherever the pointer is, and a press keeps going where it began. The world is drawn into a picture the view shows like any widget, so it tilts, fades and is cut with what it sits in, at as many pixels as the view spans in its window, tilt and perspective included, so it stays sharp up close; a ScrollView or Table in the world cuts its content in a view too, while an Environment's own clipping keeps to its rectangle in its window
  - ScrollView: scrolls its widgets by dragging, the mouse wheel, touchpad swipes and pinch, along X, Y or into the depth (Z); nested ScrollViews each take what they can scroll; a widget resized after it was added moves the ones after it
  - MenuBar: a bar of flexible cells holding widgets; a cell can move or undock the window. Items keep their own size, except in a Star cell, which stretches its item along the bar to its share; the bar's corners lying in a rounded corner of the window round with it (the window's radius less how far in they lie), squaring with the window's where docked windows meet; SetInnerPadding (top, right, bottom, left) keeps the cells clear of the bar's edges, the background and border staying in place
  - Tab: pages (root containers it owns, AddPage&lt;T&gt;; in markup each page is a container inside &lt;Tab&gt; with Title="…" for its field, its Name without one) in a strip of fields, selected, reordered by dragging and removed by their cross (ShowCloseButtons); SetContentCornerRadii rounds its bottom corners
  - WindowTab: windows as tabs in a strip, selected, reordered, closed, pulled out and dropped back in by dragging (where the cursor is, a preview field making room there), drawn the way ImGui draws docked windows; tabs nest: a window holding windows in tabs goes into another WindowTab, and a tabbed window takes windows into its own (never one it lies inside); Ctrl+Tab and Ctrl+Page Down select the next tab, Ctrl+Shift+Tab and Ctrl+Page Up the previous one, as in browsers (in the strip of the window that has the keyboard; a nested strip switches by mouse); SetContentCornerRadii rounds the docked window's corners
  - Tab and WindowTab share their strip through ITab: the fields and their look (GetFieldStyle, GetCloseButton, title font and colors), their sizes, selecting, dragging to reorder and the close buttons. Fields that don't fit at their minimum width scroll: by the wheel over the strip, by arrows at its ends (GetScrollButton, an IconButton like the close buttons) shown while fields are hidden on their side (held, they keep scrolling), and to a field as it is selected, dragged past an end or dropped in as a window
- WidgetRegistry: every widget is found from anywhere by its path ("MainWindow/MainScene/RootContainer/OkButton") or the path's hash (GetPathHash, Fnv1aHash), also as its type (Find< Button>); renames are followed
- Flavors (StylingManager), named style rules like CSS classes: a flavor sets colors per state, corner radii, cut corners, border widths, a background's, a border's or a text's image, every shader setting (fill, raster, glass, fog and their noise, masks, gaps, pixelation, CRT), the drop shadow, glow and inner glow (GetDropShadow() and so on, shown, colors per state, numbers, fill), and a text's font family, size, slant and weight, alignment, padding, flow, emoji tint, mask span and outline (GetText().GetOutline(): width, colors per state, fill), for its widgets' background, border and text; for the widget itself it sets the transitions (SetTransition, over the global default), the border gap (SetBorderGap), the inner padding of Sliders, ProgressBars, Histograms and LineDiagrams (SetInnerPadding) and a Label's scrolling (SetScrollSpeed, EnableScrollRepeat, SetScrollRepeatGap); the parts inside a widget have named getters, mirroring the widgets' own (GetIndicator().GetBackground(), GetGraph(), GetList().GetHighlight(), GetItemStyle(), GetSeparatorLine(), GetFieldStyle(), GetCloseButton(), GetScrollButton(), GetSelectionBand(), GetHoverText(), GetHorizontalAxis() and GetVerticalAxis(), and a graph holder's GetXAxis(), GetYAxis() and GetZAxis() (GetTitle(), GetRangeNumbers(), GetRangeLines(), GetAxisLine()), GetBoxFaces(), GetPointMarker(), GetLineLabels().GetText(), GetPlaceholder(), GetPreview(), GetCheckmark(), GetArrow(), GetCloseButton().GetIcon(), GetCaret(), GetSelectedArea(), GetItemText() (colors, and font, alignment and padding too), and a table's GetTrackStyle(n) for its nth track variant, GetCellStyle(), GetHeaderStyle(), GetCellCheckBox()); a window takes flavors as well (Window::AddFlavor: its background, border and transitions; a docked window still squares the corners where it meets others); a widget takes several in order (AddFlavor(".primary")), any time after it is made. Each value shows the widget's own setting if set, else the first of its flavors that sets it, else .default, else the widget type's built-in look; widgets don't own what they take from a flavor, so a change to the flavor shows on all of them at once
- Scopes (StylingManager::GetScope), CSS-like styles for the widgets inside the library's popups, one per popup type (StyleScope::Message, Warning, Error, Value, File for the FileExplorer and its prompts) plus the shared Popup scope: an entry per widget type is a flavor (GetScope(StyleScope::File).GetEntry(WidgetTypeID::Button).GetBorder().SetColors(white, ColorState::Hover)), and accessors single out what a type alone can't, like CSS pseudo-classes (StyleAccessor::On for a toggle that is on, used inside the library only, Icon and Title for a message popup's icon and bar title, whose entries GetScope(...).GetIcon() and GetTitle() reach; IWidget::SetStyleAccessors). A field holding no valid value uses the Invalid color state instead (IWidget::SetInvalid). A widget in a popup takes its popup type's entries, then the shared Popup scope's (the accessor entries before the plain one each time), then its own flavors, .default and its built-in look. The library's own looks (the accent of an on toggle, an invalid field's red Invalid border, each message kind's accent and icon) are entries it adds only when the app hasn't defined them. Scopes set the popups' fonts, alignment and padding too, which are built-in there: the FileExplorer measures its rows, columns, header and place buttons from the fonts its Table and Buttons show, and the message and value popups their description, and they lay themselves out again when a scope or flavor changes them while open
- Aesthetics (StylingManager::GetAesthetic), named looks for whole scenes: entries by widget type that a scene's widgets take after their own flavors and before .default (Scene::SetAesthetic, or Window::SetAesthetic for the window's scenes without one), and entries per popup type for the popups opened from them, which come before the library's own scopes (GetAesthetic("ColorfulPop", StyleScope::File)). A popup takes the Aesthetic of the window it was opened from, or of the scene that opens it through the overloads taking it first (Window::OpenPopup(scene, ...), PushPopup(scene, popup)). An entry may borrow flavors (Flavor::AddFlavor), asked right after it. The library ships its own Aesthetics and flavors (source/Aesthetics/, source/Flavors/, generated into source/Styling/generated/ by GenerateLibrary and registered by RetroFuturaGUI::RegisterStyles): FlatDesign so far, with FlatDesignAccent
- Window
  - Several windows sharing fonts, images and shaders; rounded corners and transparency to the desktop
  - Moving, resizing and maximizing; docking windows to each other's edges (like the columns of Niri) or into tabs, by API or by dragging with a preview. A minimized window leaves its group (the windows beside it close the gap, those docked to it stay free where they are) and comes back free at its length from before docking; a maximized one fills the screen alone and goes back into its place when restored
  - Three passes per frame: Interact (input), Update (per-frame work) and Draw
  - The window's actions as slots any widget's signal can call: CloseWindow, Minimize, ToggleMaximize and Undock
  - Files dropped from other programs (OnFilesDropped)
  - A layout file like imgui.ini (RetroFuturaGUI.ini) restores positions, sizes, docking and tabs between runs
  - Holds Scenes, docked to an edge or as overlays; a scene can take another's place in the draw order (InsertScene)
  - Shows the title of the last of its scenes that has one (Scene::SetTitle), else its own, and tells its scenes when it changes (Scene::OnTitleChange), so a title bar follows the scene shown
- Scenes
  - A named group of widgets under a window with its own root container: Window / Scene / Container / Widgets. SetLasagnaAxis builds a root Lasagna, or changes the tracks of the one already there, keeping its widgets
  - Active or inactive, docked to an edge of the window (a menu bar, a status bar) or covering it as an overlay; each is drawn cut to its area, so a widget reaching past it never covers a neighbouring scene
  - Per-frame and input signals (OnUpdate, OnInteract), and lifecycle signals: OnLoad when the scene joins its window, OnUnload when it leaves (closed by SceneLoader::CloseScene, unregistered or removed), OnActivate and OnDeactivate with SetActive
  - Scene::SetEnabled disables every widget in the scene (shown disabled, no input, an edit in a text box or Table ends) and gives each its own state back when enabled again, emitting OnEnable/OnDisable only if asked. Overlay scenes stay click-through by design; a modal overlay disables the scene beneath it this way
  - The root container is any container (IContainer: Lasagna, Environment, ScrollView, Prefab, MenuBar, RadioButtonGroup, ExtendedComboBox, Tab, WindowTab); a new container implements IContainer to be one. A closed scene is freed by the release hook its owner registered (SceneLoader::SetReleaseHook), and OnUnload tells an owner without one
  - Assets: what a scene's widgets load through ResourceManager (images, SVGs, 3D models with their material textures) counts as the scene's, and SceneLoader::AddAsset(scene, path, AssetKind) loads more ahead; an asset is freed once the last open scene counting it has closed and its widgets are gone, while one loaded outside any scene stays until ResourceManager::Free. A scene's setup opens a SceneLoader::AssetScope right after CreateScene so its widgets' loads count. 3D models are imported once and shared by every Model showing the file (ResourceManager::GetModel). Images by path on text and outlines as on backgrounds (SetImage), loaded when they aren't yet (ResourceManager::GetTextureID)
  - Loading screens: SceneLoader::AddAsset loads on up to four loading threads (reading, image and SVG decoding, model import) and uploads on the GL thread at the end of DrainPending, about 4 ms a frame, so the screen keeps its frame rate; it works for a scene not created yet (by its ID), whose widgets then find their files loaded once it is built. SceneLoadingProgress reports ready/total, a failed file counting as done; a widget asking for a file still in preparation gets it finished at once instead of loading it twice
- Popups
  - Popup&lt;Ts...&gt;: a window of its own that closes with values of any types (Close, Connect_OnResult) or is dismissed (Dismiss, Connect_OnDismiss)
  - One popup stack per window; the windows below the top popup take no input, like under a native modal dialog. The top popup takes the keys, and Escape dismisses it, closing an open drop-down list first (a popup that takes Escape itself, like the FileExplorer, overrides dismissesOnEscape)
  - Window::OpenPopup(PopupTypes, summary, description): the library's own Message, Warning and Error popups. The kind in the bar ("Information", "Warning", "Error"), an icon, the summary in bold on one line and the description wrapped below it, the window as tall as the text; OK and Enter close it (OnResult), the bar's close button and Escape dismiss it (OnDismiss). Each kind's accent (window and bar border, title) and icon come from its scope (StyleScope::Message, Warning, Error: Window, MenuBar, Label:title, Button:icon), whose entries the app can change or define first
  - Window::OpenPopup(PopupTypes::Value, title, description, fields...) (include ValuePopup.hpp): asks for values, one ValueField { ._Label, ._Value } each, the types deduced from them: numbers (a text box that checks the number; OK stays disabled and the field is invalid, showing its scope's red Invalid border, while it isn't one of its type), std::string, bool (a check box), glm::vec4 (a color picker with brightness and alpha sliders and a preview), ValueRange<T> (a slider showing its number) and ValueChoice (a combo box of texts, handing back the index). OK and Enter close it with the values in the fields' order (Connect_OnResult); Cancel, the bar's close button and Escape dismiss it
  - Window::OpenPopup(PopupTypes::File, FileExplorerRequest { ... }): opens the FileExplorer as the request describes, every field defaulted (title "File Explorer", 1000x680, the home folder, single file, all files, the app's default font at 18 pt); filters replace the extensions when given. Connect_OnResult hands over the chosen paths
  - Styled like everything else: a popup's window takes flavors as every window does (Window::AddFlavor, or .default for all of them), and its bar is one of its scene's widgets. The FileExplorer and its prompts give their widgets a built-in look, so flavors and .default override it; their fonts, alignment and padding stay their own, since the explorer's layout is measured from them, and the open folder's place button keeps its accent color
- Animation
  - Transitions for colors (the effects' too), corner radii, positions, sizes, rotations, opacity, border gaps and the effects' angle, distance, blur, width and scale (Effects; an angle turns the way the numbers run, so 0 to 360 is a full turn): a global default per property (Transitions::SetDefault), overridable per widget (SetTransition), with easing (Linear, EaseIn, EaseOut, EaseInOut). Off until set
  - Worked out from the clock, so they run the same at any frame rate; layout changes stay instant
  - Moving fills run by the clock too: gradient animation (runs through all colors per second) and rotation (degrees per second), raster animation and fog drift (pixels per second; a raster can move at a speed of its own per color state, such as only while hovered, and goes back to where it started when that state ends; the width curve stays put on the shape while the pattern moves through it), and SVG icon gradients; something drawn more than once a frame doesn't move faster
  - Fades: widget opacity (SetOpacity), tooltips, context menus and drop-down lists fade in and out, popups and the docking preview through the native window's opacity
  - Motions: a widget turns, scales or moves along an axis by itself (RotateX/Y/Z, ScaleX/Y/Z, MoveX/Y/Z), between two values at a speed per second, a number of times or for ever, eased, every other run going back if it alternates; rotations turn around the widget's own axes, as in a 3D modeling program. All the time, or while the widget is in a state (hovered, clicked, ...), finishing its run once it leaves it; flavors carry them too. StopMotions and StartMotions pause and resume them. Follow keeps a widget on a sibling in its Environment, turned like it, at an offset in that widget's own frame. A Model takes hover and click through the boxes around its meshes
- Third dimension
  - Every widget can be rotated around all three axes with everything in it; the pointer stays exact at any tilt, a WindowTab with the window in its selected tab too: its content turns and tilts with it, keeps its own perspective and is cut to the content area
  - Perspective per window (Window::SetPerspective) and per Environment; clipping that follows the tilt
- FileExplorer
  - A popup that browses the file system and closes with the chosen paths: Open(startPath, flags, ".cpp, .hpp")
  - Single file, multiple files, folder or save mode; places, history, an address box, sorting, filters, a View menu switching thumbnails, extensions and hidden files ("Show thumbnails" while off, "Hide thumbnails" while on); typing in the list jumps to the name as in the system's file manager (letters within a second make one name, one letter again steps to the next name starting with it); every row shows its type icon, or with thumbnails on the picture, video still or cover art once ready; where the list is too narrow (thumbnails, a large font), Type, then Size, then Modified give way so the names keep about ten characters
  - File operations: new folder, rename, delete to the recycle bin or permanently, cut, copy and paste through the system clipboard, drag and drop in and out (on Windows the folder under dragged files is marked, and they move or copy as Windows decides: Shift moves, Ctrl copies, otherwise a move within a drive), undo and redo (Ctrl+Z, Ctrl+Y); a Replace puts the replaced item in the recycle bin, so Undo brings it back
  - Previews and thumbnails of images, songs (cover art) and videos, decoded by a separate, restricted helper process. The details below a preview list the most telling first and scroll, with a scrollbar beside them while they don't fit. A video's still is decoded once, at the keyframe before 10% in and at the pane's size, for the pane and its thumbnail alike
  - Listing and file operations run off the GUI thread, and the folder shown is watched for changes
- Media Playback
  - AudioPlayback: plays WAV, AIFF, FLAC and MP3 (miniaudio) and Opus, Vorbis and audio in Ogg, Matroska/WebM and MP4 (FFmpeg); HCA with keys and tracker modules (libopenmpt). Seeking in milliseconds, seamless loops between loop points, volume, speed, per-channel levels and frequency bands, and a history of the last spectra as a grid (SetFrequencyHistoryLength, GetFrequencyHistory) that a Surface3dGraph or a Line3dGraph binds to as a waterfall; CloseAudioFile unloads a file StartPlaying opens again, PlayOrPause; IsPlaying, IsPaused and IsStopped, which .bechaml can test while the app runs (<if @Music.IsPlaying is True>); signals when it starts or stops playing, plays to its end and moves on (OnPlayingChanged, OnPlaybackFinished, OnPositionChanged); a scene holds one in markup as <Audio>
    - AudioStream decrypts HCA blocks itself (HcaCipher) before they reach FFmpeg: FFmpeg 9 decrypts type 56 only when handed the key through its demuxer's options, and type 1 not at all (7.1.1 misread the header and never decrypted). FFmpeg is never handed the key, so nothing is decrypted twice.
    - FFmpeg doesn't trim HCA's encoder delay and padding, so an HCA file decodes to its block count times 1024 samples; the sample count and loop points in AudioMetadata count the same way, so they match what plays
  - AudioMetadata and VideoMetadata: everything a file says about itself without playing it - tags, chapters, loops, cover art, codecs, length
    - DecodeCoverArt decodes PNG only with an FFmpeg built with zlib (vcpkg's ffmpeg[zlib] feature), since FFmpeg's PNG decoder needs it; without, a PNG cover decodes to nothing
  - Royalty-free codecs only by default (RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY), so a build can't ship a codec it isn't licensed for
    - With the royalty-free checks on (the default), Decoder::Open refuses anything outside the codec allowlist in DecodingPolicy.hpp, so a build can't quietly start distributing a decoder it isn't licensed for. NonCommercialUseCodecs names the encumbered ones (H.264, HEVC, VVC, VC1, AAC) so a refusal can say which codec it refused and why. The FFmpeg build itself is LGPL 2.1 with GPL and nonfree off, and has to stay dynamically linked
    - ADX, HCA and Nintendo DSP ADPCM aren't on the royalty-free list, so they decode only with the checks off. Each addition to the list is a deliberate licensing decision rather than a code change
  - Untrusted files are decoded in a restricted helper process, the parsers are fuzzed (tools/fuzz) and the decoding libraries kept current
  - On Windows, paths outside the system's code page need an app manifest setting activeCodePage to UTF-8 and MSVC's /utf-8
- ResourceManager: picture files loaded once and shared until freed (GetTexture, Free); every SVG user gets its own copy (CreateSvgTexture)
- Shaders
  - Built from modules, one program per rectangle class and fill
  - Fills: Solid, Linear Shift, Radial Shift, Conic Shift, animated, up to 256 colors
  - Effects on every fill: glass, rounded or cut corners, raster (Dotted, Checkered, Striped, Grid), fog, background gaps, border gaps, images and masks
  - Glass and fog noise settings (SetGlassNoise, SetFogNoise): cell sizes in pixels, the glass's distortion, smoothing (Linear, Cubic, Quintic) and a seed
  - Pixelation of whatever was drawn behind, 3D models included (SetPixelateBlockSize on Background, Graph and Plane): the window under the plane is copied right before it draws and shown in square blocks on the plane's own grid, so they tilt with it; the fill's alpha decides how much of it shows. It shows only what was drawn before it
  - A CRT look of whatever was drawn behind (SetCrtEffect with a CrtEffect on the same parts): red and blue pulled apart sideways by a displacement in pixels, and dark horizontal scanlines of a given width and alpha; never pixelated, it takes the pixelation's place where both are set
  - Drop shadows, glows and inner glows of rectangles from the shape's own distance field (Shadow.fs, with GLOW and INNER_GLOW), in one draw each and rounded or cut like the shape
  - Anti-aliased rectangle edges: rounded and cut corners, turned, tilted and perspective edges, borders, shadows and glows fade over one screen pixel; straight edges of flat rectangles land on whole pixels, so thin lines stay crisp
  - Anti-aliased lines with mitered joins (Polyline)
- Text Renderer
  - All of Unicode, glyphs rendered when first shown; installed font families with their weights and slants, variable fonts, fallback fonts per character
  - Character sets (FontManager::AddCharset, SetCharsetFont): the Unicode blocks an app's scripts need, each added to a font and size the first time a text there shows one of its characters, from the font itself, so only the blocks used are loaded. The set's font draws the characters the font lacks
  - Shaping with HarfBuzz (kerning, ligatures, emoji sequences), right-to-left scripts (SheenBidi), color emoji including gradient emoji (COLR v1), vertical flow; word wrapping (EnableWordWrap: after the last space that fits, inside a word longer than the line); text held at the middle, top or bottom of its box (Text::SetAnchor with a TextAnchor); letter spacing between clusters, so marks stay on their letters (SetLetterSpacing)
  - Every fill and effect inside the glyphs, outlines, images and masks (metal text); images and masks stretched, filled, fitted or repeated (ImageFit::Repeat, for seamless textures)
  - Drop shadows, glows and inner glows: their glyphs are blurred on the CPU into the glyph pages, once per blur, width and offset
  - Glyph jitter ("boiling" letters, as in hand-drawn captions; GetText().SetGlyphJitter per color state): each glyph moves, scales and turns around its middle by itself, snapping or gliding from pose to pose, worked out in the vertex shader so its outline, shadow and glows move with it. Off by default
- Signals: thread-safe Connect/Disconnect, synchronous (Emit) and threaded (EmitAsync) dispatch
- BackgroundWork: a worker thread whose results are handed back on the GUI thread
- PlatformBridge (cross-platform system layer, Windows and Linux)
  - Keyboard, mouse, wheel and pinch input; clipboard; recycle bin; dragging files out; system fonts; monitors; child processes; window owners and taskbar buttons
- Cross Language Capabilities
  - dll/so/dylib compilation, widgets addressed by their full path ("MainWindow/MainScene/RootLasagna/TestButton", found through WidgetRegistry, so a freed widget is never reached and an unknown path warns), position, size and rotation in 3D, enabling, the main background's, border's and text's colors, fill types and gradients for every widget that has them, text with emitSignal, signals of Buttons, Labels and TextBoxes through C callbacks, the FileExplorer
  - C#, Python and Rust bindings

</details>
  



### ToDos independent of milestones
<details><summary>CLICK TO EXPAND</summary>
<li>Aesthetics (.bechaml plan 7.1): Synthwave, Y2KFuturism and ColorfulPop to come, their demo scenes switched to them; Prefab: entries in an Aesthetic; Dictionaries (named values borrowed live), after which the Aesthetics' shared colors move into the library's Dictionary; the fonts in Roux's Assets tab (.bechaml plan 5.1)</li>
<li>.bechaml conditions (.bechaml plan 2.10), what's left after the platform ones: Orientation, which needs a signal when a window turns between landscape and portrait (taller than wide, on desktop too) and a way to move a widget to another Lasagna cell and span once it's placed, so Roux can apply a branch's values again when it turns; conditions in Project.bechaml (HostPlatform) and App Settings, written by Roux's tabs in place of the platform blocks</li>
<li>Interoperability and bindings (roadmap 8 and 11)</li>
  <ul>
  <li>Flavors: C exports and bindings (the C++ side is complete)</li>
  <li>Add more widget interactions to the DynamicLibWidgetManager</li>
    <ul>
    <li>The rest of the decoration settings: corner radii and cut corners, raster, glass, fog, masks, images by path, the effects (drop shadow, glow, inner glow), pixelate and CRT, fonts and alignment</li>
    <li>Signals beyond Buttons, Labels and TextBoxes: CheckBox, ComboBox, Slider, Table and the others, with the values they carry</li>
    <li>Values to read back (GetText, a CheckBox's state, a Slider's value)</li>
    </ul>
  <li>The C# and Rust bindings are out of step with the exports, which the Python binding follows (2026-11-12): SetRotation takes x, y and z, SetPosition and the fill types (SetBackgroundFillType, SetBorderFillType, SetTextFillType) are new, SetEnabled and SetText take emitSignal, and widgets are named by their full path. The C# binding still calls the old signatures</li>
  <li>Goose binding, built the way Goose's documentation describes its interoperability</li>
  <li>Test Carbon compatibility</li>
  <li>Bring the interoperability binding (DYNLIB_MODE, DynamicLibWidgetManager, the C#, Python and Rust bindings) up to date with scenes and the window mechanisms. Last on the list, since it builds on the items above</li>
    <ul>
    <li>The exported functions reach single widgets and the one MainWindow only. Scenes (create, close, activate, reserve an edge), several windows, docking, WindowTabs and popups can't be used from another language yet</li>
    <li>Callbacks are void(*)() only, apart from the file explorer's paths (PathsCallbackType), so signals that carry values - WindowTab's OnSelectionChanged with its Window*, other popups' results - have no way out</li>
    <li>The Rust binding doesn't compile: new() moves the Library into the struct and then borrows it for its symbols, and the libloading::Symbol fields have no lifetime. Its file explorer parts were checked on their own</li>
    </ul>
  </ul>
<li>Controllers (PlatformBridge's Controllers, DemoApp's ControllerScene). XInput on Windows is built and tested with an Xbox 360 pad (2026-12-09)</li>
  <ul>
  <li>Linux (evdev) and Android (input events, InputDevice through JNI) are written but never compiled or run</li>
  <li>Windows pads that aren't XInput (PlayStation, Switch Pro, generic USB) through raw HID, as the Wii Remote is read</li>
  <li>The Wii Remote is built on Windows (2026-12-10). Left: reading it on Linux through hid-wiimote's evdev devices, confirming that the camera's dots move the right way (the 3D view on DemoApp's Wii Remote page shows it), Nunchuk and Classic Controller</li>
  <li>Fishtank VR (docs/Fishtank.md): the scene part, the eye offset, the head tracker (heading set by facing the bar and A, MotionPlus with stillness from the camera), the sensor bar anywhere on the desk, ScreenManager (EDID sizes) and the other screens (companion windows with an off-axis EnvironmentView, placed from the hand-written [FishtankVR] sections of RetroFuturaGUI.ini) are built and tried on a two-screen box (2026-12-10/11). Left: the heading still gathers error with two dots (four IR points, or the Wii Remote fixed at the screens and the LEDs worn, would remove it), tuning the smoothing and the easing, the camera's left/right direction, the screen settings popup and the warning on a changed setup, refreshing the screens on a display change, an angled main screen, LookAt</li>
  <li>GameCube controllers: the GameCubeButton/GameCubeAxis types, accessors and DemoApp's GameCube page are there, but no system reads one yet</li>
  <li>Reading the rumble another program sends through XInput (for mirroring haptics, as MungPlex does): its own module in the project's <code>RumbleReadback/</code> (kept out of the library since the DLL injection trips antivirus); its ControllerScene integration is commented out for now, so DemoApp reads no rumble (uncomment the readback in ControllerScene, its .bechaml panel and the RumbleReadback block in CMakeLists.txt, then regenerate). Verified end to end against a test program that imports XInputSetState. Known gap: programs that resolve XInput via GetProcAddress and call through their own pointer (Dolphin, many games) have no import to patch, so an inline hook of XInputSetState's body (e.g. MinHook) is the next step</li>
  </ul>
<li>Animation Engine: what transitions don't cover yet (colors, corner radii, positions, sizes, rotations, opacity, border gaps and the effects' geometry have them, see Animation)</li>
  <ul>
  <li>Per-cell hover in elements drawn once per cell (Table cells, MenuBar items, WindowTab fields, ComboBox items), which needs a shown state per cell</li>
  <li>SVG icon colors (checkmark, drop-down arrow, tab close icon), whose every change rasterizes the SVG again; raster and fog colors</li>
  </ul>
<li>Shaders</li>
  <ul>
  <li>LineDiagram and Polyline: where points sit closer together than the line is wide, the inner side of a mitered corner can fold back over the previous segment</li>
  <li>Anti-aliasing of the cuts inside a shape: border gaps, background gaps and the wave line are still cut hard, while the edges and corners fade over a pixel</li>
  <li>Pixelate and CRT: only Plane-based parts have them (Background, Graph), not Border or Text; untested under tilt and perspective, which the shaders account for</li>
  <li>Glass could show the live copy of the window behind, as Pixelate and CRT do, instead of a fixed backdrop image set by the app</li>
  <li>optimize shader handling</li>
    <ul>
    <li>only pass parameters on initialization and on parameter value change. Skipping uploads that repeat what the program holds doesn't pay off: 620 of the 948 uploads per frame do, but comparing each value cost as much as the uploads it saved (Debug, 2026-10-26). Uniform buffers per rectangle, updated only on a change, could get there</li>
    </ul>
  </ul>
<li>General refactor across the framework</li>
  <ul>
  <li>windows.h still reaches Table.hpp and FileExplorer.hpp, through PlatformBridge's Definitions.hpp, for the PB_KEY_* values of their key members. Resolve this entirely once Android support is tackled. NOMINMAX keeps its min and max macros out everywhere, but its other macros still come along. Only PlatformBridge can offer key names without windows.h</li>
  <li>The build copies ShaderSource next to the executable but never removes anything there, so renamed or deleted shaders (RadialGradient.glsl, the old Border*.fs) stay behind. Mirror the folder instead of copying over it</li>
  </ul>
<li>Overload Background::SetImage so it also takes a Texture*, letting a texture that is already loaded (ResourceManager::GetTexture, a decoded picture) be a background, the window's included, and with it the glass backdrop GetBackgroundImageId hands out, without going through a path</li>
<li>A stylable loading screen for scenes built from .bechaml. A scene asked for is built once its files are loaded (.bechaml plan, section 8), and until then the current scene keeps running with nothing showing the wait. A complex task:</li>
  <ul>
  <li>Styled like any other scene, through flavors and Aesthetics: its background, a progress bar following SceneLoadingProgress, its text</li>
  <li>Named in the markup, per window or per scene, with a default when none is named</li>
  <li>When it shows: only once loading takes longer than a short delay, so a quick swap doesn't flash it</li>
  </ul>
<li>PlatformBridge::Input on Linux: the wheel and the pinch (done on Windows), untested and never compiled</li>
  <ul>
  <li>The wheel only reaches the window keys go to, since PlatformBridge selects button events on that window alone; it has to come from every window of the app, like the Windows message hook</li>
  <li>Two-finger stretch (pinch) on touchpads and touchscreens needs XInput 2.4 gesture events (XI_GesturePinchUpdate) and libXi; only Ctrl+wheel pinches so far</li>
  </ul>
<li>Wiki/Documentation</li>
<li>Switchable C++ modules (RETROFUTURAGUI_MODULES), needed once PS2 support is tackled (its tooling is older than C++20). One CMake option builds the library as one module where the toolchain supports it, and as headers everywhere else (PS2, older toolchains). Proven on a slice (IncludeHelper, the transitions. RetroFuturaGUI.cppm, ModuleExternals.hpp, RFG_EXPORT). What's left: the RFG_EXPORT markers and .cpp preambles for the rest of the library, the CMake option, module builds in CI, the DemoApp on import, and how VS Code's IntelliSense copes. One module rebuilds everything on any header change; partitions could narrow that. PlatformBridge stays plain headers</li>
<li>SVGs on meshes, once they are needed: SvgTexture keeps only the SVG data - the picture, the masks of recolored paths and their colors - and the geometry that shows it binds to that data in one universal way, whether it is the quad inside SvgImage or a Mesh. Today SvgTexture owns the quad it draws on, so a Mesh can't show a recolored SVG</li>
<li>SVGs drawn from their paths (SvgImage with SvgDrawMode::Mesh, built 2026-11-22: own reader, Clipper2 and earcut, 12-byte vertices, edges smoothed by the distance to them). The Y2K scene's backdrop and emblem went from 411 MB to 130 MB in Debug. What's left:
  <ul>
  <li>What the meshes can't draw yet, left out with a warning: gradients by url(#), filters, masks, clip paths, patterns, markers, embedded images, text; dashes are drawn solid</li>
  <li>Opacity on a group, or on a shape painting both fill and stroke, is multiplied into each paint, so where they overlap inside it they show through each other: needs the group drawn on its own first</li>
  <li>A stroke under a non-uniform transform keeps one width</li>
  <li>Drawn as meshes, a group's id recolors nothing, only a shape's own id does; the raster mask covers the whole group</li>
  <li>earcut (ISC) needs its notice in an app's third-party notices, once there is such a list</li>
  <li>Open: whether the other SvgTexture users (Icon, Background's SVG image) draw from paths too, or keep the lunasvg raster for what the meshes can't draw</li>
  <li>SvgImage's glow: a rasterized SvgImage shows none; no flavor reaches it (it has no StylePart); it surrounds the whole drawing, hidden paths (a fill without colors) included</li>
  </ul>
<li>3D models' meshes (ModelMesh, .bechaml plan 2.9), what comes after setting them from markup:</li>
  <ul>
  <li>The animations a model file brings itself: a glTF's keyframes, a skinned character's bones. The library plays none of them yet; today a mesh moves only by the motions markup and flavors give it</li>
  <li>Hit testing against a mesh's triangles instead of the box around it: a mesh inside another's box (the cassette's reels inside its shell's) can't be hovered or clicked by boxes. With triangles, a see-through part in front (the cassette's window) catches the pointer first, so either a texture's transparency counts or a mesh can be left out of hit testing</li>
  <li>Follow onto a mesh (<code>&lt;Follow Widget=@Cassette.Reel_Left …/&gt;</code>), so a widget or a Node stays on a turning part</li>
  </ul>
<li>Custom icons from images. A Button shows an SVG icon (SetIconPath, GetIcon, built 2026-11-27, colored whole through the SVG's whole-drawing layer); flavors style it with <code>&lt;Icon Colors=…/&gt;</code> (StylePart::Icon); what's left: raster images (PNG) as icons, icons beside a button's text instead of over it, and icons on other widgets</li>
<li>Tab: the strip runs along the top only; strips along the other edges</li>
<li>Color states in their order, Disabled, Invalid, Clicked, Hover, Selected, Enabled: a selected item shows Hover while hovered and Clicked while pressed, and Selected again once the pointer leaves or the press ends. Today a selected Tab or WindowTab field and a selected Table row show Selected whatever the pointer does (ITab::fieldStyleState, Table's row state)</li>
<li>WindowTab</li>
  <ul>
  <li>The clip planes around a WindowTab (a ScrollView or a clipping Environment it lies in) don't cut the tabbed window's content, which is drawn in a space of its own; a turned WindowTab's docking preview is the box around the turned content area</li>
  <li>Linux is untested: a window in a tab keeps its native window, hidden, under the content area for its input, and whether X11 moves and reports an unmapped window the same way is unverified</li>
  </ul>
<li>Clipping: nested clips in one frame and depth cut to their overlap, but only two differently tilted ones count at once: a third drops the outermost, since the shaders measure the 8 clip planes GL guarantees. Cutting through the stencil buffer instead would lift the limit (8 bits of nesting) at a draw per clipping container; whether that complicates things later is open</li>
<li>FileExplorer</li>
  <ul>
  <li>The preview's row for playback controls stays empty until playing is built</li>
  <li>Its widgets are sized from the window size given to the constructor, so resizing the explorer's window doesn't refit them. Fine for now; once more design decisions are made, widgets that belong together (two buttons, say) can sit in a prefab that keeps its size, which fixes alignment while the widgets keep theirs</li>
  <li>A cloud file that isn't on this computer is previewed only when its provider downloads just the ranges read (PARTIAL or PROGRESSIVE in the Cloud Files API: the headers and one picture); one that downloads whole files (FULL, such as kDrive) shows "Not on this computer" with the file's details. The partial case hasn't been tried, for want of such a provider here</li>
  <li>Huge folders still take a while to list on the worker before they show: in a Debug build WinSxS (40048 entries) about 4.8 s (reading 0.33 s, filtering 0.11 s, sorting 2 s, writing the rows' texts 2 s, building the cells 0.27 s), System32 (4787) about 0.56 s. The frame that shows them is cheap already (about 45 ms and 30 ms). Two steps would cut the wait to an estimated 0.6-0.8 s for WinSxS:
    <ul>
    <li>Sort keys worked out once per entry (the name folded for case, its digit runs) instead of folding character by character in each of the sort's ~600 000 comparisons</li>
    <li>Rows' texts and cells written only for the rows in view and a margin, filled as they scroll into view, the way thumbnails are. Every entry is still read, filtered and sorted, since the scrollbar, sorting by a column, jumping to a typed name, Select all, Shift ranges and the status line's count need them all; names stay cheap for the jump</li>
    </ul>
  </li>
  </ul>
<li>Audio formats, once they're needed</li>
  <ul>
  <li>MIDI (needs a synthesizer such as TinySoundFont - and a SoundFont whose sample sources are clear for commercial use) and chiptune formats each need a new dependency</li>
  </ul>
<li>Glyph jitter (GlyphJitter, .bechaml/Plan.md 2.14), what's left</li>
  <ul>
  <li>A stagger, so glyphs or words change one after another instead of all at once; jitter per word as well as per glyph; the seed as a setting</li>
  <li>The texts outside WidgetText: tab titles, a ComboBox's items (ItemTextStyle) and the 3D graphs' labels</li>
  <li>Borrowing a GlyphJitter from the Dictionary, once Roux generates Dictionary references</li>
  </ul>
<li>A caption background following the text's lines: a rounded box per line, merged into one stepped shape with rounded outer corners and curved inner joins where lines of different lengths meet; it stays still while the letters move</li>
<li>Naming that may confuse: across code, comments and docs</li>
  <ul>
  <li>Say "font family" instead of "face" where a family is meant</li>
  <li>Write "code-point" instead of "code point"</li>
  </ul>
<li>Fonts: less memory and faster text (found 2026-11-14 by reading the code, not measured yet)
  <ul>
  <li>Glyph pages grow by whole pages (the first 1 MB, the later ones 4 MB), and a full shelf row is never reused. Growing a page in place would start smaller still, but moves glyphs, so every text mesh would have to be built again, or the glyph coordinates kept in pixels and scaled in the shader</li>
  <li>A cache of shaped runs, by font, size and string, would help tables and the FileExplorer, which repeat many strings. A text is shaped once per change now, but every text still shapes its own</li>
  <li>Smaller: indexed or instanced glyph quads, the depth function read back from GL for every mesh drawn, effect glyphs kept for every blur and width ever shown (no limit while one is animated), values kept twice in Glyph</li>
  </ul>
</li>
<li>Bitmap fonts for GameCube and Wii: an IGlyphSource that hands out fixed sizes (GetPixelSizes) and can't shape; FontManager, Text and the size conversions are ready for one</li>
<li>A fallback font collection compiled for the library, so that something is always rendered whatever fonts a system has installed: a font a project names but the system lacks, and characters no installed font covers, fall back to it (.bechaml plan 5.1)</li>
- AudioPlayback / MediaSource / Decoder
  - Packet owns an AVPacket's lifetime, but MediaSource::ReadPacket still takes a raw AVPacket* and leaves the unref to the caller. A Frame wrapper and a reader that runs the send / receive / drain / flush-after-seek protocol behind one call aren't built yet, so every caller currently repeats it by hand
  - A reader built on FindBestStream drops the packets of every other stream. That's right for audio alone; audio and video from one file will need a packet queue per stream
  - A WAV, FLAC or MP3 with loop points plays through FFmpeg instead of miniaudio: miniaudio's streamed sounds loop without a gap only over the whole file (a seek inside a stream is asynchronous, and its cursor wraps at the file's end, not the loop's). Loop points set on a file miniaudio plays reopen it through FFmpeg, which restarts its audio briefly
  - HCA cipher type 1 (the fixed table) is built but untested, for want of a sample file
  - Tracker modules seek to the nearest row, not the exact sample (libopenmpt seeks by pattern position), and their length is libopenmpt's estimate: a song played once runs a few hundredths of a second past it, to the end of its last row. SetLoopPoints refuses a module, which loops by its own patterns
  - AudioMetadata doesn't read the Opus vendor string (it sits in OpusTags, which FFmpeg skips) or APE tags; WAV loops come from the first smpl loop only, and RF64/BW64/RIFX files aren't scanned for smpl at all
  - The decoder helper restricts itself on Windows only (low integrity, no programs of its own, 1 GB at most, ending with the program); on Linux it runs as a separate process with the program's rights. The preview pane shows the picture the helper decoded, so the program never opens a video just to show it; playing one in the pane (still to come) will open it in the program, only once the helper decoded a frame of it without crashing
  - StreamProbing::HeadersOnly reads what the container's headers say; the bit rate a full probe would estimate from the packets stays 0 for files whose headers don't carry one
  - AHX and ADX encoding types other than 3 read but don't decode - FFmpeg has no AHX support at all, and its ADX decoder takes standard ADX only. Encrypted ADX decodes to noise without FFmpeg noticing, so AdxMetadata::_Decodable has to gate playback
  - One sound at a time. AudioPlayback owns a single ma_sound so it can be sought and queried, which means opening a second file replaces the first. Layered UI sounds want a second, fire-and-forget path alongside it
  - GetDuration costs differ by format: an MP3 (decoded by miniaudio) has to be decoded whole to answer, so cache it rather than poll it
  - Playback speed shifts pitch with it, because it is resampling rather than time-stretching. miniaudio has no time-stretcher at all; pitch-preserving speed would mean routing through FFmpeg's `atempo` filter, which is already compiled into the build
  - Negative speeds do nothing - miniaudio drops any pitch <= 0, silently, through a void function. Reverse playback isn't a rate at all: it needs the decoded audio reversed by frame (not by sample, or the channels swap) behind a custom data source, which also gives up streaming
  - Levels are linear RMS with no dB helper, so a meter bound straight to them sits low and barely moves - music averages well under 0.3. A 20*log10 mapping belongs either in the meter widget or beside GetChannelVolume
  - The meter's decay is a fixed constant per processed block, so its feel shifts with the device's buffer size instead of with wall-clock time
- 3D Graphing
  - Use Enfironments to display 3D graphs
    - Labels at points (Label3dGraph)
    - Surface3dGraph: the hovered height in the hover text and hover and click signals as Line3dGraph's, lighting by the surface's slope, a color bar beside the box showing which color is which height
  - Aesthetic entries for GraphHolder and Line3dGraph (FlatDesign and the others); until then a scene gives their texts a font
  - Each axis' numbers follow the axis' step, so a step of 1 shows "0" beside another axis' "0.0"
- Diagram axes: names under the points or bars (Monday, Tuesday, ...), as a second row under the horizontal axis' numbers
- A listing let go (the explorer closed, or another folder asked for) stops at its next check, between entries and rows, and on Windows its blocked file system call is cancelled (CancelSynchronousIo, where the driver supports it). GlfwTerminate waits up to 300 ms for such jobs. The sort can't stop partway (about 2 s for WinSxS in Debug), and a call stuck in the system longer than the wait, or any blocked call on Linux, is still cut off at exit, which only reads, so it harms nothing
- Replace string parameters with string_view where possible
</details>

#### Nice-to-have's
- Better (relative) Viewports
- Custom text renderer with many IANA character sets

### Known Bugs
- SvgTexture.cpp
  - Draw() switches the depth test off for its whole draw so that its coplanar mask passes can blend over the base layer. That also lets any SVG drawn later in the frame paint over whatever is already there, whatever the z - an SvgImage in a later Lasagna cell paints over a widget reaching into it, for instance. Keeping the test on and using GL_LEQUAL for the mask passes would keep the blending and respect depth. An SvgImage drawn as meshes does the same around its meshes
- Glow (Shadow.fs, GlowRectangle)
  - A thin seam shows between a border and its glow, on the outer edge and on the inner one toward a gap, even with frame and glow in the same color. On the frame's faded edge pixel the glow fills what the frame leaves uncovered, but the frame is drawn over it and hides part of that too, so the pixel comes out about 20 % dimmer. Raising the glow there by the caster's opacity (uCasterOpacity, ShadowCaster::_Opacity from IRectangle::GetLowestAlpha) brought back a whitish seam instead, not yet understood. Widgets' borders and backgrounds have the same seam, the window's frame shows it most

### Is AI used in this project?
AI is often used for repititive tasks like adding code comments to functions, classes, and structs and updating this readme's ToDo and feature list. Shaders are mostly written by AI and AI is sometimes used for finding bugs and to assist with complicated calculations. The architecture of font loading and Scene management was partially planned with AI. AudioMetadata.hpp/cpp are entirely written by AI. YUV to RGB conversion was done by AI. Multi-window support, transparent windows, window docking, window tabs and popups were written by AI, following a design of mine
