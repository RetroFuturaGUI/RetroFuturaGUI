// RetroFuturaGUI's binding for Goose: the app's C interface (its main.cpp), bound from its library by name when the
// program starts. "DemoAppNative" is opened as each system names it (libDemoAppNative.so, DemoAppNative.dll,
// libDemoAppNative.dylib) by the system's loader. On the desktop the host program finds it beside itself (its rpath, or
// Windows' own search), and on Android the app loaded it already as it started.
//
// Goose code may not be called back by C while it is inside a call to C, so a slot can't be a Goose function the library
// calls. A widget's signal queues an event number instead (connect_event), and the host takes the numbers between its
// frames: run() runs the frames and hands each number to its block, then ends the app once the start window closes.
//
// A scene's widgets are made anew each time it loads, and a path no widget has does nothing, so a widget's events are
// connected when its scene loads: connect_scene_event queues a number then, before the scene's first frame.
//
//     rfg::connect_scene_event("MainScene", MAIN_SCENE_LOADED);
//     rfg::run()
//     {
//         if it == MAIN_SCENE_LOADED
//         {
//             rfg::connect_event("MainWindow/MainScene/RootContainer/OtherScrollView/NoteButton", rfg::ON_CLICK, NOTE_CLICKED);
//         }
//         else if it == NOTE_CLICKED
//         {
//             print("Note was clicked");
//         }
//     };
//
// Widgets are named by their full path: window, scene, container(s), widget
import os;
namespace rfg;

// WidgetAction
let ON_CLICK: i32 = 0;
let ON_RELEASE: i32 = 1;
let ON_MOUSE_ENTER: i32 = 2;
let ON_MOUSE_LEAVE: i32 = 3;
let WHILE_HOVER: i32 = 4;
let ON_TEXT_CHANGED: i32 = 5;
let ON_ENTER_PRESSED: i32 = 6;
let ON_ENTER_RELEASED: i32 = 7;

// ColorState
let ENABLED: u32 = 0;
let DISABLED: u32 = 1;
let CLICKED: u32 = 2;
let HOVER: u32 = 3;
let SELECTED: u32 = 4;
let INVALID: u32 = 5;

// FillType
let SOLID: u32 = 0;
let LINEAR_SHIFT: u32 = 1;
let RADIAL_SHIFT: u32 = 2;
let CONIC_SHIFT: u32 = 3;

// Event numbers go from 0 to MAX_EVENT_COUNT - 1 (DynamicLibWidgetManager::MaxEventCount). poll_event gives NO_EVENT when none is queued
let MAX_EVENT_COUNT: i32 = 256;
let NO_EVENT: i32 = -1;

struct Rgba { r: f32, g: f32, b: f32, a: f32 }

// C interface as main.cpp exports it. Text is NUL-terminated c-string
extern "DemoAppNative" 
{
    fn SetWorkingDirectory(dir: const u8&);
    fn InitRetroFuturaGUI();
    fn RunFrame() -> bool;
    fn Terminate();
    fn ConnectEvent(id: const u8&, action: i32, eventNumber: i32);
    fn DisconnectEvent(id: const u8&, action: i32, eventNumber: i32);
    fn ConnectSceneEvent(sceneName: const u8&, eventNumber: i32);
    fn DisconnectSceneEvent(sceneName: const u8&, eventNumber: i32);
    fn PollEvent() -> i32;
    fn SetRotation(id: const u8&, x: f32, y: f32, z: f32);
    fn SetPosition(id: const u8&, x: f32, y: f32, z: f32);
    fn SetSize(id: const u8&, width: f32, height: f32);
    fn SetEnabled(id: const u8&, enabled: bool, emitSignal: bool);
    fn SetBackgroundColors(id: const u8&, colors: const Rgba&, colorCount: u32, state: u32);
    fn SetBackgroundFillType(id: const u8&, fillType: u32);
    fn SetBackgroundGradientOffset(id: const u8&, offset: f32);
    fn SetBackgroundGradientAnimationSpeed(id: const u8&, speed: f32);
    fn SetBackgroundGradientDegree(id: const u8&, degree: f32);
    fn SetBackgroundGradientRotationSpeed(id: const u8&, speed: f32);
    fn SetWindowBackgroundImageTextureID(id: const u8&, textureID: u32);
    fn SetBorderColors(id: const u8&, colors: const Rgba&, colorCount: u32, state: u32);
    fn SetBorderFillType(id: const u8&, fillType: u32);
    fn SetBorderGradientOffset(id: const u8&, offset: f32);
    fn SetBorderGradientAnimationSpeed(id: const u8&, speed: f32);
    fn SetBorderGradientDegree(id: const u8&, degree: f32);
    fn SetBorderGradientRotationSpeed(id: const u8&, speed: f32);
    fn SetWindowBorderImageTextureID(id: const u8&, textureID: u32);
    fn SetTextColors(id: const u8&, colors: const Rgba&, colorCount: u32, state: u32);
    fn SetTextFillType(id: const u8&, fillType: u32);
    fn SetText(id: const u8&, text: const u8&, emitSignal: bool);
}

// The text with a NUL after it for C
fn c_string(text: const u8[:]) -> u8[>..]
{
    var terminated: u8[>..] = [];
    terminated.append(text);
    terminated.push(0);
    return terminated;
}

// Whether Android runs the program. Goose can't ask the system, so RetroFuturaGUI's Android host (AndroidGooseHost.c) starts it with --rfg-android
fn is_android() -> bool
{
    for argument in args()
    {
        if argument == "--rfg-android"
        {
            return true;
        }
    }

    return false;
}

// Where the app's files lie. The program's folder on the desktop. Android ignores it. the app's own folder holds them
fn set_working_directory(dir: const u8[:])
{
    let c_dir = c_string(dir);
    SetWorkingDirectory(c_dir[0]);
}

// Opens the app's windows after set_working_directory
fn init()
{ 
    InitRetroFuturaGUI();
}

// Runs one frame and waits out the rest of its 60th of a second. false when running none, once the start window closed. Terminate comes next
fn run_frame() -> bool
{
    RunFrame()
}

// Ends the app after its last frame
fn terminate()
{
    Terminate();
}

// Runs the frames until the start window closes, handing the block each event number the frame queued, oldest first, then ends the app
fn run<F>()
{
    while RunFrame()
    {
        loop
        {
            let event_number = PollEvent();
            guard event_number != NO_EVENT else{ break; }
            F(event_number);
        }
    }

    Terminate();
}

// Has the widget's signal for the action queue the event number. Numbers from 0 to MAX_EVENT_COUNT - 1. The library warns about any other and connects nothing
fn connect_event(id: const u8[:], action: i32, event_number: i32)
{
    let c_id = c_string(id);
    ConnectEvent(c_id[0], action, event_number);
}

fn disconnect_event(id: const u8[:], action: i32, event_number: i32)
{
    let c_id = c_string(id);
    DisconnectEvent(c_id[0], action, event_number);
}

// Queues the event number each time the scene loads, and at once when it's loaded already. Wehn to connect its widgets'
// events and set them up. Scenes are named as in their .bechaml ("MainScene"). Kept across the scene's loads
fn connect_scene_event(scene_name: const u8[:], event_number: i32)
{
    let c_name = c_string(scene_name);
    ConnectSceneEvent(c_name[0], event_number);
}

fn disconnect_scene_event(scene_name: const u8[:], event_number: i32)
{
    let c_name = c_string(scene_name);
    DisconnectSceneEvent(c_name[0], event_number);
}

// The oldest queued event number, or NO_EVENT. run() takes them itself. This is for a host that runs its own frames
fn poll_event() -> i32
{ 
    PollEvent()
}

fn set_rotation(id: const u8[:], x: f32, y: f32, z: f32)
{
    let c_id = c_string(id);
    SetRotation(c_id[0], x, y, z);
}

// The widget's center in its window's pixels, and its depth
fn set_position(id: const u8[:], x: f32, y: f32, z: f32)
{
    let c_id = c_string(id);
    SetPosition(c_id[0], x, y, z);
}

fn set_size(id: const u8[:], width: f32, height: f32)
{
    let c_id = c_string(id);
    SetSize(c_id[0], width, height);
}

fn set_enabled(id: const u8[:], enabled: bool, emit_signal: bool = false)
{
    let c_id = c_string(id);
    SetEnabled(c_id[0], enabled, emit_signal);
}

fn set_background_colors(id: const u8[:], colors: const Rgba[:], state: u32)
{
    guard colors.len > 0 else { return; }
    let c_id = c_string(id);
    SetBackgroundColors(c_id[0], colors[0], colors.len as u32, state);
}

fn set_background_fill_type(id: const u8[:], fill_type: u32)
{
    let c_id = c_string(id);
    SetBackgroundFillType(c_id[0], fill_type);
}

fn set_background_gradient_offset(id: const u8[:], offset: f32)
{
    let c_id = c_string(id);
    SetBackgroundGradientOffset(c_id[0], offset);
}

fn set_background_gradient_animation_speed(id: const u8[:], speed: f32)
{
    let c_id = c_string(id);
    SetBackgroundGradientAnimationSpeed(c_id[0], speed);
}

fn set_background_gradient_degree(id: const u8[:], degree: f32)
{
    let c_id = c_string(id);
    SetBackgroundGradientDegree(c_id[0], degree);
}

fn set_background_gradient_rotation_speed(id: const u8[:], speed: f32)
{
    let c_id = c_string(id);
    SetBackgroundGradientRotationSpeed(c_id[0], speed);
}

fn set_window_background_image_texture_id(id: const u8[:], texture_id: u32)
{
    let c_id = c_string(id);
    SetWindowBackgroundImageTextureID(c_id[0], texture_id);
}

fn set_border_colors(id: const u8[:], colors: const Rgba[:], state: u32)
{
    guard colors.len > 0 else { return; }
    let c_id = c_string(id);
    SetBorderColors(c_id[0], colors[0], colors.len as u32, state);
}

fn set_border_fill_type(id: const u8[:], fill_type: u32)
{
    let c_id = c_string(id);
    SetBorderFillType(c_id[0], fill_type);
}

fn set_border_gradient_offset(id: const u8[:], offset: f32)
{
    let c_id = c_string(id);
    SetBorderGradientOffset(c_id[0], offset);
}

fn set_border_gradient_animation_speed(id: const u8[:], speed: f32)
{
    let c_id = c_string(id);
    SetBorderGradientAnimationSpeed(c_id[0], speed);
}

fn set_border_gradient_degree(id: const u8[:], degree: f32)
{
    let c_id = c_string(id);
    SetBorderGradientDegree(c_id[0], degree);
}

fn set_border_gradient_rotation_speed(id: const u8[:], speed: f32)
{
    let c_id = c_string(id);
    SetBorderGradientRotationSpeed(c_id[0], speed);
}

fn set_window_border_image_texture_id(id: const u8[:], texture_id: u32)
{
    let c_id = c_string(id);
    SetWindowBorderImageTextureID(c_id[0], texture_id);
}


fn set_text_colors(id: const u8[:], colors: const Rgba[:], state: u32)
{
    guard colors.len > 0 else { return; }
    let c_id = c_string(id);
    SetTextColors(c_id[0], colors[0], colors.len as u32, state);
}

fn set_text_fill_type(id: const u8[:], fill_type: u32)
{
    let c_id = c_string(id);
    SetTextFillType(c_id[0], fill_type);
}

// A TextBox's value, any other widget's main text
fn set_text(id: const u8[:], text: const u8[:], emit_signal: bool = false)
{
    let c_id = c_string(id);
    let c_text = c_string(text);
    SetText(c_id[0], c_text[0], emit_signal);
}