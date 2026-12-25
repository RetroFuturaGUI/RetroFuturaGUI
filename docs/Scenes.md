# Scenes

A **Scene** is a named group of widgets with its own root Lasagna, belonging to one window.
Use scenes to swap screens at runtime and to build HUDs such as menu bars and status bars.

The hierarchy is `Window / Scene / Container / Widgets`.

Most scenes are written in .bechaml markup, and Roux generates the C++ that builds them (see
[the .bechaml guide](https://github.com/RetroFuturaGUI/.bechaml/blob/main/Guide.md), section 5). This page is the library's side: what that
generated code calls, and what to call when building a scene by hand.

## Scenes from markup

Each generated scene is a class deriving from `GeneratedScene`, which owns its `Scene`; the
generated window owns those classes. Scenes come and go through two slots every generated
scene has:

```cpp
LoadScene("SettingsScene");   //markup: OnClick=Slots.LoadScene(Scenes.SettingsScene)
UnloadScene("MainScene");     //markup: OnClick=Slots.UnloadScene(Scenes.MainScene)
```

Both take effect once the frame is over. A loaded scene is added after the scenes shown, once
its files are loaded; an unloaded one is freed, with the assets no other scene uses. The
window must list the scene in its `<Scene>` entries. The generated frame loop also drains
`SceneLoader` (see Closing a scene), so none of the hand-built steps below are needed.

## Creating a scene

`SceneLoader` creates and registers scenes; **you own what it hands back**.

```cpp
#include "SceneLoader.hpp"

std::unique_ptr<RetroFuturaGUI::Scene> scene
{
    RetroFuturaGUI::SceneLoader::CreateScene("MainScene", window)  // nullptr if the name is taken
};

if(!scene)
    return;

//A scene starts empty - give it a root Lasagna before attaching anything
RetroFuturaGUI::AxisDefinition axis
{
    ._RowDefinition    = { 0.2f, 0.8f },
    ._ColumnDefinition = { 1.0f },
    ._LayerDefinition  = { 1.0f }
};

scene->SetLasagnaAxis(axis, window->GetProjection());
```

The root can also be an Environment, a free 3D room instead of cells, a ScrollView, so the whole
scene scrolls, or a WindowTab, so other windows dock into the scene as tabs. Any root container is
built through the same template, with whatever its constructor takes after the window:

```cpp
RetroFuturaGUI::Environment* room { scene->SetRootContainer<RetroFuturaGUI::Environment>(window->GetProjection()) };
RetroFuturaGUI::WindowTab* tabs { scene->SetRootContainer<RetroFuturaGUI::WindowTab>(window->GetProjection()) };
tabs->AddWindow(otherWindow);   //its native window hides, and this window draws it in the selected tab
```

Keep the `unique_ptr` alive for as long as you look the scene up by name - the loader only
borrows a pointer to it.

## Filling it

A container builds its widgets and owns them. `AddWidget<T>` takes the widget's name, its
place, and whatever `T`'s constructor takes after the window. The container passes on its
projection and window itself.

```cpp
RetroFuturaGUI::Lasagna* root { scene->GetRootContainer<RetroFuturaGUI::Lasagna>() };   //nullptr if the root is another kind

if(!root)
    return;

RetroFuturaGUI::Button* button
{
    root->AddWidget<RetroFuturaGUI::Button>("Ok", RetroFuturaGUI::CellPlacement
    {
        ._Row        = 1,
        ._Column     = 0,
        ._Layer      = 0,
        ._SizingMode = RetroFuturaGUI::SizingMode::FIXED,
        ._RowSpan    = 1,
        ._ColSpan    = 1,
        ._LayerSpan  = 1,
        ._Padding    = 0.0f
    })
};   //nullptr, building nothing, when the name is taken or the cells are.
```

The returned pointer is borrowed. Keep a `WidgetReference<T>` instead where the widget may be
removed while you hold it: it empties itself when the widget is freed, so guard it before use.

```cpp
RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Button> _okButton { button };

if(!_okButton)
    return;
```

`root->RemoveWidget("Ok")` frees the widget's cells at once, so another widget can take them.
The widget itself is destroyed at the start of the next Interact, so a widget's own slot may
remove it.

## Drawing it

```cpp
window->AddScene(scene.get());
```

**Order matters.** Scenes draw in the order they are added, and docked scenes reserve their
space in that same order, so add your menu bar before the content it sits above.
`window->InsertScene(scene.get(), index)` adds one at a given place in that order instead.

Adding a scene emits its `OnLoad`, and `window->RemoveScene(scene.get())` its `OnUnload`.

## Docked or overlay

An **overlay** scene is the default: it covers the whole client area and reserves nothing.
Use it for floating panels and modal dialogs.

A **docked** scene claims a strip along one edge. Everything laid out after it is fitted
around that strip, so a menu bar can neither hide nor swallow clicks meant for the content
behind it.

```cpp
menuBarScene->SetReservedEdge(RetroFuturaGUI::DockEdge::Top, 40.0f);
menuBarScene->ClearReservedEdge();   //back to an overlay
```

Note that an overlay scene does **not** block clicks reaching the scene beneath it - widgets
hit-test themselves, so there is no topmost-wins arbitration. For a modal, disable the lower
scene's widgets, passing `emitSignal = false` so the sweep does not fire every connected slot.

## The screen it shows on

A scene asks through its window which screen it is on: the one holding the window's middle.
`ScreenManager` lists every connected screen, with its place on the desktop, its resolution,
how it is turned and its size in mm as the monitor reports it (0 when it doesn't).

```cpp
const RetroFuturaGUI::Screen* screen { scene->GetScreen() };   //nullptr when the window lies on none

if(!screen)
    return;

const RetroFuturaGUI::Vector2 sizeInMm { screen->GetPhysicalSize() };
const RetroFuturaGUI::ScreenRectangle onScreen { window->GetScreenRectangle() };   //the window, in that screen's pixels

window->Connect_OnScreenChange([]() { /* moved to another screen, or it turned or changed resolution */ }, false);
```

The screens are read the first time they are asked for and again by `ScreenManager::Refresh()`,
which the window layout file calls when it is first read. Nothing calls it on a display change
yet.

## Fishtank VR

A scene with `<FishtankVR>` in its markup shows one of its Environments as seen from where the
viewer's eyes are, on its window's screen and on the other screens the desk sets up (see
[Fishtank.md](Fishtank.md)). Built by hand, the scene's part is made when first asked for:

```cpp
RetroFuturaGUI::FishtankVR& fishtankVR { scene->GetFishtankVR() };
fishtankVR.SetWorld("Backdrop");   //an Environment of this scene, by name, with a perspective of its own
fishtankVR.SetEyeLimit(3.0f);

const std::optional<RetroFuturaGUI::Vector3>& eye { fishtankVR.GetEye() };   //mm from the main screen's middle; nothing without one
const f32 turn { fishtankVR.GetHeadTurn() };                    //degrees the head is turned left
```

It moves the eye right after the scene's `OnUpdate`, on top of the perspective the scene sets,
so a scene that sets its own perspective every frame keeps doing so.

`GetFishtankVR()` exists only while the CMake option `RETROFUTURAGUI_FISHTANK_VR` is on (the
default; Roux sets it from the project's `"FishtankVR"` feature). Off, `source/FishtankVR/` isn't
compiled, so a scene calling it doesn't build.

## Active vs enabled

Two different axes, deliberately:

| | controls | a "no" means |
|---|---|---|
| `Scene::SetActive` | whether the scene draws | it is not drawn and not interactive |
| `IWidget::SetEnabled` | whether a widget reacts, and its `ColorState` | it still draws, greyed out |

So an *active* scene full of *disabled* widgets is exactly the dimmed-behind-a-modal case.
An inactive scene also reserves no space, and is laid out again when reactivated.

Several scenes are active at once - there is no single "current" scene.

A third switch only matters for a window docked into a WindowTab: a scene marked
`ShowInTab(false)` hides, and gives back its strip, while its window sits in a tab. Meant for
the window's own bar, since the tab's field shows the window's title and close button instead.

```cpp
menuBarScene->ShowInTab(false);
```

## Closing a scene

Closing is deferred, which makes it safe to call from a button handler.

```cpp
RetroFuturaGUI::SceneLoader::CloseScene("MenuBarScene");   //marks it; nothing is freed yet
```

Two things must be in place for this to work:

**1. Drain once per frame**, after the windows have drawn:

```cpp
while(!window->WindowShouldClose())
{
    PlatformBridge::Input::NewFrame();
    window->Interact();
    window->Update();
    window->Draw();
    RetroFuturaGUI::SceneLoader::DrainPending();
}
```

`DrainPending` removes each marked scene from its window's draw order - which relayouts, so a
docked scene's strip is handed back - and drops its registry entry.

**2. Register a release hook** so closing also frees the scene, rather than only detaching it:

```cpp
RetroFuturaGUI::SceneLoader::SetReleaseHook(
    RetroFuturaGUI::SceneLoader::GetSceneID("MenuBarScene"),
    [this]() { _myScene.reset(); });   //whatever owns the unique_ptr drops it
```

Without a hook a closed scene stops drawing but stays in memory.

If you destroy a scene's owner directly instead - at shutdown, say - call
`SceneLoader::UnregisterScene(id)` first, or the registry is left holding a freed pointer.

## Ownership at a glance

| thing | owned by |
|---|---|
| `Scene` | whoever called `CreateScene`; a generated scene's class, which its window owns |
| the widgets in it | the container they were added to |
| the root container (Lasagna, Environment, ScrollView or WindowTab) | the `Scene` |
| the windows docked into a WindowTab | whoever created them - the WindowTab only borrows them |
| the registry entry | `SceneLoader` (borrows the scene) |
| the draw order | `Window` (borrows the scene) |

A scene belongs to one window and cannot be shared between two: its widgets are built with
that window's projection and surface.
