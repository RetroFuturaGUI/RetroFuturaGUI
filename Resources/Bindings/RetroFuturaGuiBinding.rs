use libloading::Library;
use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int, c_uint, c_float};

#[repr(i32)]
#[derive(Debug, Clone, Copy)]
pub enum WidgetAction {
    OnClick = 0,
    OnRelease,
    OnMouseEnter,
    OnMouseLeave,
    WhileHover,
    OnTextChanged,
    OnEnterPressed,
    OnEnterReleased,
    Unknown = -1,
}

#[repr(u32)]
#[derive(Debug, Clone, Copy)]
pub enum ColorState {
    Enabled = 0,
    Disabled,
    Clicked,
    Hover,
    Selected,
    Invalid,
}

pub type Callback = extern "C" fn();

/// How a background, border or text spreads its colors: one color, or a gradient across them.
#[repr(u32)]
#[derive(Debug, Clone, Copy)]
pub enum FillType {
    Solid = 0,
    LinearShift,
    RadialShift,
    ConicShift,
}

/// A color as the library takes it. red, green, blue and alpha, each from 0 to 1.
pub type Rgba = [f32; 4];

/// Gets UTF-8 paths, valid during the call only: paths_from_callback copies them.
pub type PathsCallback = extern "C" fn(*const *const c_char, u32);

/// FileExplorer::FileExplorerFlags, bit for bit. Combine them with |.
pub mod file_explorer_flags {
    pub const SINGLE_FILE: u32 = 0;
    pub const MULTI_FILE: u32 = 1;
    pub const FOLDER: u32 = 1 << 1;
    pub const WRITE_FILE: u32 = 1 << 2;
    pub const SHOW_HIDDEN_FILES: u32 = 1 << 3;
    pub const SHOW_FILE_EXTENSIONS: u32 = 1 << 4;
    pub const THUMBNAILS: u32 = 1 << 5;
    pub const IMAGE_PREVIEW: u32 = 1 << 6;
    pub const MEDIA_PREVIEW: u32 = 1 << 7; // audio and video metadata, cover art, the frame from 10% in
    pub const NEW_FOLDER: u32 = 1 << 8;
    pub const RENAME: u32 = 1 << 9;
    pub const DELETE: u32 = 1 << 10; // to the recycle bin
    pub const DELETE_PERMANENTLY: u32 = 1 << 11; // Shift+Delete, after a confirmation
    pub const COPY_AND_MOVE: u32 = 1 << 12; // cut, copy, paste
    pub const DRAG_AND_DROP: u32 = 1 << 13;
    pub const UNDO: u32 = 1 << 14;
    pub const ASK_ON_NAME_CLASH: u32 = 1 << 15; // pasting asks Replace, Skip or Keep both; without it a clash keeps both
    pub const SKIP_DELETE_CONFIRMATION: u32 = 1 << 16; // Delete permanently without confirmation
    pub const PREVIEWS: u32 = IMAGE_PREVIEW | MEDIA_PREVIEW;
    pub const FILE_OPERATIONS: u32 = NEW_FOLDER | RENAME | DELETE | COPY_AND_MOVE | DRAG_AND_DROP | UNDO;
}

/// Copies the paths a PathsCallback gets.
///
/// # Safety
/// Only with the arguments the callback was called with, while it runs.
pub unsafe fn paths_from_callback(paths: *const *const c_char, path_count: u32) -> Vec<String> {
    (0..path_count as usize)
        .map(|index| unsafe { CStr::from_ptr(*paths.add(index)) }.to_string_lossy().into_owned())
        .collect()
}

/// The app's library as each system names it. Android loaded it already as the app started, and finds it by its name
#[cfg(target_os = "windows")]
const LIBRARY_FILE: &str = "DemoAppNative.dll";
#[cfg(target_os = "macos")]
const LIBRARY_FILE: &str = "libDemoAppNative.dylib";
#[cfg(target_os = "android")]
const LIBRARY_FILE: &str = "libDemoAppNative.so";
#[cfg(not(any(target_os = "windows", target_os = "macos", target_os = "android")))]
const LIBRARY_FILE: &str = "./libDemoAppNative.so";

/// The app's C interface (its main.cpp), each function looked up once. Widgets are named by their full path, as the library
/// finds them: "MainWindow/MainScene/RootContainer/NoteButton". A path no widget has does nothing
pub struct RetroFuturaGuiBinding {
    // The functions below point into it: it lives as long as they're used
    _lib: Library,

    set_working_directory: unsafe extern "C" fn(*const c_char),
    init_retro_futura_gui: unsafe extern "C" fn(),
    draw: unsafe extern "C" fn(),

    connect_slot: unsafe extern "C" fn(*const c_char, Callback, c_int, bool),
    disconnect_slot: unsafe extern "C" fn(*const c_char, Callback, c_int),

    set_rotation: unsafe extern "C" fn(*const c_char, c_float, c_float, c_float),
    set_position: unsafe extern "C" fn(*const c_char, c_float, c_float, c_float),
    set_size: unsafe extern "C" fn(*const c_char, c_float, c_float),
    set_enabled: unsafe extern "C" fn(*const c_char, bool, bool),

    set_background_colors: unsafe extern "C" fn(*const c_char, *const c_float, c_uint, c_uint),
    set_background_fill_type: unsafe extern "C" fn(*const c_char, c_uint),
    set_background_gradient_offset: unsafe extern "C" fn(*const c_char, c_float),
    set_background_gradient_animation_speed: unsafe extern "C" fn(*const c_char, c_float),
    set_background_gradient_degree: unsafe extern "C" fn(*const c_char, c_float),
    set_background_gradient_rotation_speed: unsafe extern "C" fn(*const c_char, c_float),
    set_window_background_image_texture_id: unsafe extern "C" fn(*const c_char, c_uint),

    set_border_colors: unsafe extern "C" fn(*const c_char, *const c_float, c_uint, c_uint),
    set_border_fill_type: unsafe extern "C" fn(*const c_char, c_uint),
    set_border_gradient_offset: unsafe extern "C" fn(*const c_char, c_float),
    set_border_gradient_animation_speed: unsafe extern "C" fn(*const c_char, c_float),
    set_border_gradient_degree: unsafe extern "C" fn(*const c_char, c_float),
    set_border_gradient_rotation_speed: unsafe extern "C" fn(*const c_char, c_float),
    set_window_border_image_texture_id: unsafe extern "C" fn(*const c_char, c_uint),

    set_text_colors: unsafe extern "C" fn(*const c_char, *const c_float, c_uint, c_uint),
    set_text_fill_type: unsafe extern "C" fn(*const c_char, c_uint),
    set_text: unsafe extern "C" fn(*const c_char, *const c_char, bool),

    open_file_explorer: unsafe extern "C" fn(*const c_char, i32, i32, *const c_char, u32, *const c_char, Option<PathsCallback>, Option<Callback>) -> bool,
}

/// A C string for the call. Text with a NUL inside can't cross into C: it's cut there.
fn c_string(text: &str) -> CString {
    let end = text.find('\0').unwrap_or(text.len());
    CString::new(&text[..end]).unwrap_or_default()
}

impl RetroFuturaGuiBinding {
    /// Loads the app's library and looks up its functions.
    pub fn new() -> Result<Self, libloading::Error> {
        unsafe {
            let lib = Library::new(LIBRARY_FILE)?;

            // The function pointers are copied out of the symbols, and stay valid as long as the library is loaded
            Ok(RetroFuturaGuiBinding {
                set_working_directory: *lib.get(b"SetWorkingDirectory\0")?,
                init_retro_futura_gui: *lib.get(b"InitRetroFuturaGUI\0")?,
                draw: *lib.get(b"Draw\0")?,

                connect_slot: *lib.get(b"ConnectSlot\0")?,
                disconnect_slot: *lib.get(b"DisconnectSlot\0")?,

                set_rotation: *lib.get(b"SetRotation\0")?,
                set_position: *lib.get(b"SetPosition\0")?,
                set_size: *lib.get(b"SetSize\0")?,
                set_enabled: *lib.get(b"SetEnabled\0")?,

                set_background_colors: *lib.get(b"SetBackgroundColors\0")?,
                set_background_fill_type: *lib.get(b"SetBackgroundFillType\0")?,
                set_background_gradient_offset: *lib.get(b"SetBackgroundGradientOffset\0")?,
                set_background_gradient_animation_speed: *lib.get(b"SetBackgroundGradientAnimationSpeed\0")?,
                set_background_gradient_degree: *lib.get(b"SetBackgroundGradientDegree\0")?,
                set_background_gradient_rotation_speed: *lib.get(b"SetBackgroundGradientRotationSpeed\0")?,
                set_window_background_image_texture_id: *lib.get(b"SetWindowBackgroundImageTextureID\0")?,

                set_border_colors: *lib.get(b"SetBorderColors\0")?,
                set_border_fill_type: *lib.get(b"SetBorderFillType\0")?,
                set_border_gradient_offset: *lib.get(b"SetBorderGradientOffset\0")?,
                set_border_gradient_animation_speed: *lib.get(b"SetBorderGradientAnimationSpeed\0")?,
                set_border_gradient_degree: *lib.get(b"SetBorderGradientDegree\0")?,
                set_border_gradient_rotation_speed: *lib.get(b"SetBorderGradientRotationSpeed\0")?,
                set_window_border_image_texture_id: *lib.get(b"SetWindowBorderImageTextureID\0")?,

                set_text_colors: *lib.get(b"SetTextColors\0")?,
                set_text_fill_type: *lib.get(b"SetTextFillType\0")?,
                set_text: *lib.get(b"SetText\0")?,

                open_file_explorer: *lib.get(b"OpenFileExplorer\0")?,

                _lib: lib,
            })
        }
    }

    /// Where the app's files lie: the program's folder on the desktop. Android keeps the app's own folder whatever it gets
    pub fn set_working_directory(&self, dir: &str) {
        let c_dir = c_string(dir);
        unsafe { (self.set_working_directory)(c_dir.as_ptr()) }
    }

    pub fn init_retro_futura_gui(&self) {
        unsafe { (self.init_retro_futura_gui)() }
    }

    /// Runs the windows until they close
    pub fn draw(&self) {
        unsafe { (self.draw)() }
    }

    /// Calls the callback when the widget's signal for the action fires. Several may be connected to one action
    pub fn connect_slot(&self, id: &str, callback: Callback, action: WidgetAction, is_async: bool) {
        let c_id = c_string(id);
        unsafe { (self.connect_slot)(c_id.as_ptr(), callback, action as c_int, is_async) }
    }

    pub fn disconnect_slot(&self, id: &str, callback: Callback, action: WidgetAction) {
        let c_id = c_string(id);
        unsafe { (self.disconnect_slot)(c_id.as_ptr(), callback, action as c_int) }
    }

    /// The rotation about the x, y and z axes, in degrees.
    pub fn set_rotation(&self, id: &str, x: f32, y: f32, z: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_rotation)(c_id.as_ptr(), x, y, z) }
    }

    pub fn set_position(&self, id: &str, x: f32, y: f32, z: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_position)(c_id.as_ptr(), x, y, z) }
    }

    pub fn set_size(&self, id: &str, width: f32, height: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_size)(c_id.as_ptr(), width, height) }
    }

    pub fn set_enabled(&self, id: &str, enabled: bool, emit_signal: bool) {
        let c_id = c_string(id);
        unsafe { (self.set_enabled)(c_id.as_ptr(), enabled, emit_signal) }
    }

    pub fn set_background_colors(&self, id: &str, colors: &[Rgba], state: ColorState) {
        let c_id = c_string(id);
        unsafe { (self.set_background_colors)(c_id.as_ptr(), colors.as_ptr().cast(), colors.len() as c_uint, state as c_uint) }
    }

    pub fn set_background_fill_type(&self, id: &str, fill_type: FillType) {
        let c_id = c_string(id);
        unsafe { (self.set_background_fill_type)(c_id.as_ptr(), fill_type as c_uint) }
    }

    pub fn set_background_gradient_offset(&self, id: &str, offset: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_background_gradient_offset)(c_id.as_ptr(), offset) }
    }

    pub fn set_background_gradient_animation_speed(&self, id: &str, speed: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_background_gradient_animation_speed)(c_id.as_ptr(), speed) }
    }

    pub fn set_background_gradient_degree(&self, id: &str, degree: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_background_gradient_degree)(c_id.as_ptr(), degree) }
    }

    pub fn set_background_gradient_rotation_speed(&self, id: &str, speed: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_background_gradient_rotation_speed)(c_id.as_ptr(), speed) }
    }

    pub fn set_window_background_image_texture_id(&self, id: &str, texture_id: u32) {
        let c_id = c_string(id);
        unsafe { (self.set_window_background_image_texture_id)(c_id.as_ptr(), texture_id) }
    }

    pub fn set_border_colors(&self, id: &str, colors: &[Rgba], state: ColorState) {
        let c_id = c_string(id);
        unsafe { (self.set_border_colors)(c_id.as_ptr(), colors.as_ptr().cast(), colors.len() as c_uint, state as c_uint) }
    }

    pub fn set_border_fill_type(&self, id: &str, fill_type: FillType) {
        let c_id = c_string(id);
        unsafe { (self.set_border_fill_type)(c_id.as_ptr(), fill_type as c_uint) }
    }

    pub fn set_border_gradient_offset(&self, id: &str, offset: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_border_gradient_offset)(c_id.as_ptr(), offset) }
    }

    pub fn set_border_gradient_animation_speed(&self, id: &str, speed: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_border_gradient_animation_speed)(c_id.as_ptr(), speed) }
    }

    pub fn set_border_gradient_degree(&self, id: &str, degree: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_border_gradient_degree)(c_id.as_ptr(), degree) }
    }

    pub fn set_border_gradient_rotation_speed(&self, id: &str, speed: f32) {
        let c_id = c_string(id);
        unsafe { (self.set_border_gradient_rotation_speed)(c_id.as_ptr(), speed) }
    }

    pub fn set_window_border_image_texture_id(&self, id: &str, texture_id: u32) {
        let c_id = c_string(id);
        unsafe { (self.set_window_border_image_texture_id)(c_id.as_ptr(), texture_id) }
    }

    pub fn set_text_colors(&self, id: &str, colors: &[Rgba], state: ColorState) {
        let c_id = c_string(id);
        unsafe { (self.set_text_colors)(c_id.as_ptr(), colors.as_ptr().cast(), colors.len() as c_uint, state as c_uint) }
    }

    pub fn set_text_fill_type(&self, id: &str, fill_type: FillType) {
        let c_id = c_string(id);
        unsafe { (self.set_text_fill_type)(c_id.as_ptr(), fill_type as c_uint) }
    }

    pub fn set_text(&self, id: &str, text: &str, emit_signal: bool) {
        let c_id = c_string(id);
        let c_text = c_string(text);
        unsafe { (self.set_text)(c_id.as_ptr(), c_text.as_ptr(), emit_signal) }
    }

    /// Opens a file explorer over the main window, with flags from file_explorer_flags. on_result gets the chosen paths
    /// (read them with paths_from_callback), on_dismiss hears it closed without. None for start_path starts in the working
    /// directory, None for extensions ("*.cpp, .hpp" for instance) lists every file
    #[allow(clippy::too_many_arguments)]
    pub fn open_file_explorer(&self, title: &str, width: i32, height: i32, start_path: Option<&str>, flags: u32, extensions: Option<&str>, on_result: Option<PathsCallback>, on_dismiss: Option<Callback>) -> bool {
        let c_title = c_string(title);
        let c_start_path = start_path.map(c_string);
        let c_extensions = extensions.map(c_string);
        unsafe {
            (self.open_file_explorer)(
                c_title.as_ptr(),
                width,
                height,
                c_start_path.as_ref().map_or(std::ptr::null(), |path| path.as_ptr()),
                flags,
                c_extensions.as_ref().map_or(std::ptr::null(), |list| list.as_ptr()),
                on_result,
                on_dismiss,
            )
        }
    }
}