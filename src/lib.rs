//! A modern immediate-mode GUI that looks finished by default.
//!
//! ```no_run
//! let (mut on, mut volume) = (true, 0.6);
//! megui::run("Hello", 460, 380, |ui| {
//!     ui.window("Hello", || ui.content(|| {
//!         ui.card_toggle("Sound", "volume", &mut on, || {
//!             ui.slider("Volume", &mut volume, 0.0..=1.0);
//!         });
//!     }));
//! }).unwrap();
//! ```
//!
//! Colors are `0xRRGGBBAA`. Icons are names, listed by [`Ui::icons`].

use std::ffi::{c_char, c_int, c_void, CStr, CString};
use std::marker::PhantomData;
use std::ops::RangeInclusive;
use std::path::Path;
use std::sync::atomic::{AtomicBool, Ordering};

pub mod sys;

/// Why MeGUI could not start.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Error(String);
impl std::fmt::Display for Error {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str(&self.0)
    }
}
impl std::error::Error for Error {}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Level { #[default] Info, Success, Warning, Error }
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum ButtonStyle { #[default] Default, Accent, Ghost, Danger, /// Liquid glass.
    Glass }
/// Whether somebody is there, for [`Ui::avatar`] and [`Ui::person`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Presence { #[default] Nothing, Online, Away, Busy }
/// What a placeholder stands for, see [`Ui::skeleton`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Skeleton { #[default] Text, Block, Person }
/// The shape of [`Ui::mask`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Mask { #[default] None, Round, Ellipse, Diamond, Hexagon, Star, Heart, Slant, Arch, Ticket }
/// A side that fades, see [`Ui::mask`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Side { Left = 1, Top = 2, Right = 4, Bottom = 8 }
/// What was done with [`Ui::player`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlayerAction { Play, Back, Next, Seek }
/// The body of [`Ui::model`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Model { #[default] Sphere, Cube, Gem, Pyramid, Torus, Cylinder, Knot, Wave }
/// How [`Ui::model`] draws it.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum ModelStyle { #[default] Wire, Dots, Both, Bold }
/// How [`Ui::voice`] shows a voice.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum VoiceLook { #[default] Ring, Orb, Bars, Line }
/// See [`Ui::microphone_state`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Microphone { #[default] Off, Starts, On, Refused, Missing }
/// An element a person made, see [`elements`].
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Element { pub name: String, pub source: String }
/// The elements people made in MeGUI Hub and keep on this computer. [`Form::insert`] puts the source of one into a form.
pub fn elements() -> Vec<Element> {
    unsafe { (0..sys::mg_element_count()).map(|i| { let name = text(sys::mg_element_name(i)); let source = text(sys::mg_element_text(c(&name).as_ptr())); Element { name, source } }).collect() }
}
/// Keeps a form as an element for this person.
pub fn save_element(name: &str, source: &str) -> Result<(), Error> { if unsafe { sys::mg_element_save(c(name).as_ptr(), c(source).as_ptr()) } == 0 { Err(Error(text(unsafe { sys::mg_error() }))) } else { Ok(()) } }
pub fn remove_element(name: &str) { unsafe { sys::mg_element_remove(c(name).as_ptr()) } }
/// Whether a form is shared, see [`Form::host`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Sharing { #[default] Off, Connecting, Hosting, Joined }
/// A color of the theme.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThemeColor { Background, Background2, Window, Sidebar, Card, Field, Border, Text, TextDim, TextFaint, Accent, Accent2, OnAccent, Danger, Success, Warning, Shadow }
/// Parts of the controls in [`Ui::look`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Look { Theme, Accent, Colors, Size, Shape, Glass, Motion, Sound, Share }
/// Call it once before the app starts: restores what the user chose in [`Ui::look`], and saves each change.
/// `megui::look_file(megui::user_file("My app", "look.txt"))`
pub fn look_file(file: impl AsRef<Path>) { unsafe { sys::mg_look_file(path(file.as_ref()).as_ptr()); } }
/// Offers only these themes in [`Ui::look`].
pub fn look_themes(names: &[&str]) { list(names, |p, n| unsafe { sys::mg_look_themes(p, n) }) }
/// A path in the settings folder of the current user. The folder is made if needed.
pub fn user_file(app: &str, name: &str) -> std::path::PathBuf { text(unsafe { sys::mg_user_file(c(app).as_ptr(), c(name).as_ptr()) }).into() }

/// A size of the theme. See `MG_METRIC_*` in `native/include/megui.h` for what each one does.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Metric { WindowRadius, CardRadius, FieldRadius, FontSize, RowHeight, Padding, Gap, Glass, Glow, Solid, Smoothing, BorderWidth, Shadow, PopupRadius, ButtonRadius, SwitchRadius, CheckRadius, KnobRadius, KnobSize, TrackHeight, Scrollbar, HeaderHeight, IconStroke, MotionSpeed, Bounce, Liquid, GlassBlur, GlassRefraction, GlassDispersion, GlassHighlight, GlassDepth, GlassLight }
/// One change of the look, for [`Ui::styled`] and [`Ui::customize`].
#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Style { /// `0xRRGGBBAA`
    Color(ThemeColor, u32), Metric(Metric, f32) }
/// What people do in the UI, see [`Ui::ui_sounds`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SoundEvent { Hover, Type, Slide, Click, Tab, On, Off, Open, Close, Info, Success, Warning, Error }
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Wave { #[default] Sine, Triangle, Square, Saw, Noise }
/// A sound that is playing.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Voice(c_int);
/// How a sound is played. The default is as it was recorded.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Play { pub volume: f32, pub pitch: f32, /// -1 is left, 1 is right.
    pub pan: f32, pub repeat: bool }
impl Default for Play { fn default() -> Self { Self { volume: 1.0, pitch: 1.0, pan: 0.0, repeat: false } } }
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum SidebarStyle { #[default] Full, Stacked, Icons }
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Direction { SideBySide, Stacked }

/// Where a dock panel goes the first time. `Below` is under the panel before it, `Outside` is a separate window,
/// and `Below` after it adds to that window.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Dock { #[default] Center, Left, Right, Top, Bottom, Below, Float, Outside }
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Ease { Linear, In, #[default] Out, InOut, Back, Elastic, Bounce }
/// How something enters.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Motion { #[default] Fade, Up, Down, Left, Right, Zoom, Pop, Drop, Bounce, Elastic, Shrink, Rise, Glide }

/// Options for text fields.
#[derive(Debug, Clone, Copy, Default)]
pub struct TextOptions { pub password: bool, pub read_only: bool, pub line_numbers: bool, pub code: bool }
impl TextOptions {
    pub const PASSWORD: Self = Self { password: true, read_only: false, line_numbers: false, code: false };
    pub const CODE: Self = Self { password: false, read_only: false, line_numbers: true, code: true };
    fn bits(self) -> u32 { self.password as u32 | (self.read_only as u32) << 1 | (self.line_numbers as u32) << 2 | (self.code as u32) << 3 }
}

/// Options for floating windows.
#[derive(Debug, Clone, Copy, Default)]
pub struct WindowOptions { pub fixed_position: bool, pub fixed_size: bool, pub no_shadow: bool, /// Liquid glass with any theme.
    pub glass: bool }

/// A place on screen for a widget you draw yourself.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Item { pub x: f32, pub y: f32, pub width: f32, pub height: f32, pub hovered: bool, pub held: bool, pub clicked: bool, pub right_clicked: bool }

/// How the numbers of a chart are drawn.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Series { #[default] Line, Area, Bars, Scatter }
#[derive(Debug, Clone, Copy, Default)]
pub struct ChartOptions { /// No panning or zooming.
    pub fixed: bool, pub no_legend: bool }
/// What part of a [`canvas`](Ui::canvas) is visible: the point in its top left corner, and the zoom.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct View { pub x: f32, pub y: f32, pub zoom: f32 }
impl Default for View { fn default() -> Self { Self { x: 0.0, y: 0.0, zoom: 1.0 } } }
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Date { pub year: i32, pub month: i32, pub day: i32 }

/// How [`Ui::health`] looks.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Health { #[default] Auto, Accent, Accent2, Parts }
/// How [`Ui::levels`] looks.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Levels { #[default] Bars, Mirror, Line, Dots }
/// A plan for [`Ui::price`].
#[derive(Debug, Clone, Copy, Default)]
pub struct Plan<'a> { pub price: &'a str, pub per: &'a str, /// Not empty: it stands out.
    pub badge: &'a str, /// An item that begins with `-` is not in it.
    pub items: &'a [&'a str], pub button: &'a str }
/// Music or the sound of a place, see [`Ui::soundtracks`].
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Soundtrack { pub name: String, pub group: String, pub about: String }

/// An image made with [`Ui::create_texture`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Texture(u32);

/// A number a slider can edit: `f32` or `i32`.
pub trait SliderValue: Copy {
    #[doc(hidden)]
    fn slide(label: &str, value: &mut Self, range: RangeInclusive<Self>, format: Option<&str>) -> bool;
}
impl SliderValue for f32 {
    fn slide(label: &str, value: &mut Self, range: RangeInclusive<Self>, format: Option<&str>) -> bool {
        unsafe { sys::mg_slider_float(c(label).as_ptr(), value, *range.start(), *range.end(), c(format.unwrap_or("%.2f")).as_ptr()) != 0 }
    }
}
impl SliderValue for i32 {
    fn slide(label: &str, value: &mut Self, range: RangeInclusive<Self>, format: Option<&str>) -> bool {
        unsafe { sys::mg_slider_int(c(label).as_ptr(), value, *range.start(), *range.end(), c(format.unwrap_or("%d")).as_ptr()) != 0 }
    }
}

/// Text for C. Anything after a NUL is dropped.
fn c(s: &str) -> CString {
    CString::new(s.split('\0').next().unwrap_or("")).unwrap_or_default()
}
fn text(p: *const c_char) -> String {
    if p.is_null() { String::new() } else { unsafe { CStr::from_ptr(p) }.to_string_lossy().into_owned() }
}
fn look_bits(parts: &[Look]) -> u32 { parts.iter().fold(0, |a, &p| a | 1 << p as u32) }
fn path(p: &Path) -> CString { c(&p.to_string_lossy()) }
fn list<R>(items: &[&str], f: impl FnOnce(*const *const c_char, c_int) -> R) -> R {
    let owned: Vec<CString> = items.iter().map(|s| c(s)).collect();
    let pointers: Vec<*const c_char> = owned.iter().map(|s| s.as_ptr()).collect();
    f(pointers.as_ptr(), pointers.len() as c_int)
}
fn flag(value: &mut bool, f: impl FnOnce(*mut c_int) -> c_int) -> bool {
    let mut v = *value as c_int;
    let changed = f(&mut v) != 0;
    *value = v != 0;
    changed
}
/// Lets C choose one of any comparable values.
fn choice<T: PartialEq>(current: &mut T, value: T, f: impl FnOnce(*mut c_int, c_int) -> c_int) -> bool {
    let mut v = (*current == value) as c_int;
    let before = v;
    let result = f(&mut v, 1) != 0;
    if before == 0 && v == 1 { *current = value; }
    result
}
fn index(current: &mut usize, f: impl FnOnce(*mut c_int) -> c_int) -> bool {
    let before = (*current).min(c_int::MAX as usize) as c_int;
    let mut v = before;
    let changed = f(&mut v) != 0;
    if v != before { *current = v.max(0) as usize; }
    changed
}
fn maybe(current: &mut Option<usize>, f: impl FnOnce(*mut c_int) -> c_int) -> bool {
    let mut v = current.map_or(-1, |i| i as c_int);
    let changed = f(&mut v) != 0;
    *current = usize::try_from(v).ok();
    changed
}
fn edit(value: &mut String, room: usize, f: impl FnOnce(*mut c_char, c_int) -> c_int) -> bool {
    let mut buffer = c(value).into_bytes_with_nul();
    buffer.resize(buffer.len() + room, 0);
    let changed = f(buffer.as_mut_ptr().cast(), buffer.len() as c_int) != 0;
    if changed {
        let end = buffer.iter().position(|&b| b == 0).unwrap_or(0);
        *value = String::from_utf8_lossy(&buffer[..end]).into_owned();
    }
    changed
}

/// Fills `stereo` (left, right, left, right) with the next piece of sound. May be called from any thread, see [`Ui::external_sound`].
pub fn sound_mix(stereo: &mut [f32], rate: u32) { unsafe { sys::mg_sound_mix(stereo.as_mut_ptr(), (stereo.len() / 2) as c_int, rate as c_int) } }

/// The core has one global context, so only one app can exist at a time.
static BUSY: AtomicBool = AtomicBool::new(false);
struct Context { close: unsafe extern "C" fn() }
impl Context {
    fn open(close: unsafe extern "C" fn(), start: impl FnOnce() -> c_int) -> Result<Self, Error> {
        if BUSY.swap(true, Ordering::Acquire) { return Err(Error("MeGUI is already running".into())); }
        if start() == 0 {
            let error = Error(text(unsafe { sys::mg_error() }));
            BUSY.store(false, Ordering::Release);
            return Err(error);
        }
        Ok(Self { close })
    }
}
impl Drop for Context {
    fn drop(&mut self) {
        unsafe { (self.close)() };
        BUSY.store(false, Ordering::Release);
    }
}

/// Opens a borderless window and calls `frame` until it is closed. Use [`App`] for more options.
#[cfg(feature = "app")]
pub fn run(title: &str, width: i32, height: i32, frame: impl FnMut(&Ui)) -> Result<(), Error> {
    App::new(title, width, height).run(frame)
}

/// An app window.
#[cfg(feature = "app")]
#[derive(Debug, Clone)]
pub struct App { title: String, width: i32, height: i32, flags: c_int }
#[cfg(feature = "app")]
impl App {
    pub fn new(title: &str, width: i32, height: i32) -> Self {
        Self { title: title.into(), width, height, flags: sys::MG_APP_BORDERLESS | sys::MG_APP_TRANSPARENT }
    }
    fn with(mut self, flag: c_int) -> Self { self.flags |= flag; self }
    /// Uses the title bar of the system.
    pub fn system_frame(mut self) -> Self { self.flags &= !(sys::MG_APP_BORDERLESS | sys::MG_APP_TRANSPARENT); self }
    pub fn fixed_size(self) -> Self { self.with(sys::MG_APP_FIXED_SIZE) }
    pub fn no_vsync(self) -> Self { self.with(sys::MG_APP_NO_VSYNC) }
    /// Renders off-screen.
    pub fn hidden(self) -> Self { self.with(sys::MG_APP_HIDDEN) }
    /// Sleeps while nothing on screen changes.
    pub fn power_save(self) -> Self { self.with(sys::MG_APP_POWER_SAVE) }
    /// Gamepads do not move the focus.
    pub fn no_gamepad(self) -> Self { self.with(sys::MG_APP_NO_GAMEPAD) }
    /// Panels and floating windows cannot leave the app window.
    pub fn square_corners(self) -> Self { self.with(sys::MG_APP_SQUARE) }
    pub fn single_window(self) -> Self { self.with(sys::MG_APP_SINGLE_WINDOW) }

    pub fn run(self, mut frame: impl FnMut(&Ui)) -> Result<(), Error> {
        let _context = Context::open(sys::mg_app_close, || unsafe { sys::mg_app_open(c(&self.title).as_ptr(), self.width, self.height, self.flags as u32) })?;
        let ui = Ui::new();
        while unsafe { sys::mg_app_begin() } != 0 {
            frame(&ui);
            unsafe { sys::mg_app_end() };
        }
        Ok(())
    }
}

/// What kind of window something outside the app needs.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OutsideKind {
    Window,
    /// A menu or list: keep it above the others.
    Popup,
    /// A tooltip or drag label: also let clicks through.
    Label,
}
/// Something that left the app window. See [`Embedded::outside`].
#[derive(Debug, Clone, PartialEq)]
pub struct Outside {
    /// Stays the same as long as it is outside.
    pub id: u32,
    pub kind: OutsideKind,
    /// The place on the desktop, in the units of [`Embedded::outside_frame`].
    pub x: f32,
    pub y: f32,
    pub width: f32,
    pub height: f32,
    /// The size [`Embedded::outside_render`] draws.
    pub pixels: (i32, i32),
    pub title: String,
}

/// Loads an OpenGL function by name.
pub type GlLoader = unsafe extern "C" fn(*const c_char) -> *mut c_void;

/// MeGUI inside your own program, or without any screen for tests.
pub struct Embedded { ui: Ui, _context: Context }
impl Embedded {
    /// Runs without a GPU or a window. Useful for tests.
    pub fn headless() -> Result<Self, Error> {
        Ok(Self { _context: Context::open(sys::mg_embed_shutdown, || unsafe { sys::mg_embed_init(None) })?, ui: Ui::new() })
    }
    /// Draws into the current OpenGL 3.3 context.
    ///
    /// # Safety
    /// An OpenGL 3.3 context must be current here, in every [`frame`](Self::frame) and when this is dropped,
    /// and `loader` must return valid functions for it.
    pub unsafe fn new(loader: GlLoader) -> Result<Self, Error> {
        Ok(Self { _context: Context::open(sys::mg_embed_shutdown, || sys::mg_embed_init(Some(loader)))?, ui: Ui::new() })
    }
    /// Draws to the render target that is bound to a Direct3D 11 context.
    ///
    /// # Safety
    /// `device` must be a valid `ID3D11Device*` and `context` its immediate `ID3D11DeviceContext*`, used only from this thread.
    #[cfg(windows)]
    pub unsafe fn new_d3d11(device: *mut c_void, context: *mut c_void) -> Result<Self, Error> {
        Ok(Self { _context: Context::open(sys::mg_embed_shutdown, || sys::mg_embed_init_d3d11(device, context))?, ui: Ui::new() })
    }
    /// Draws with Direct3D 12. Call [`d3d12_target`](Self::d3d12_target) before every [`frame`](Self::frame) and [`outside_render`](Self::outside_render).
    ///
    /// # Safety
    /// `device` must be a valid `ID3D12Device*` and `queue` the direct `ID3D12CommandQueue*` that the frames are submitted to, used only from this thread.
    /// Every list that MeGUI drew into must be submitted before the next frame and before this is dropped.
    #[cfg(windows)]
    pub unsafe fn new_d3d12(device: *mut c_void, queue: *mut c_void) -> Result<Self, Error> {
        Ok(Self { _context: Context::open(sys::mg_embed_shutdown, || sys::mg_embed_init_d3d12(device, queue))?, ui: Ui::new() })
    }
    /// Where the next frame or separate window is drawn. `format` is the `DXGI_FORMAT` of the view, or 0 for the format of the resource.
    ///
    /// # Safety
    /// `list` must be an open `ID3D12GraphicsCommandList*` and `resource` an `ID3D12Resource*` in the render target state. Both must stay valid until the drawing is done.
    #[cfg(windows)]
    pub unsafe fn d3d12_target(&mut self, list: *mut c_void, resource: *mut c_void, format: i32) { sys::mg_d3d12_target(list, resource, format) }
    /// Draws with Vulkan 1.0 or newer. Call [`vulkan_target`](Self::vulkan_target) before every [`frame`](Self::frame) and [`outside_render`](Self::outside_render).
    /// `frames` is how many frames your program lets the GPU work on at once. `get_instance_proc_addr` is `vkGetInstanceProcAddr`, or null to find the loader.
    ///
    /// # Safety
    /// The handles must be a valid `VkInstance`, `VkPhysicalDevice`, `VkDevice` and `VkQueue` of it, used only from this thread. Before a frame is recorded, the one `frames` ago must have
    /// finished on the GPU, and all commands must have been submitted before this value is dropped.
    pub unsafe fn new_vulkan(instance: *mut c_void, physical_device: *mut c_void, device: *mut c_void, queue: *mut c_void, get_instance_proc_addr: *mut c_void, frames: i32) -> Result<Self, Error> {
        Ok(Self { _context: Context::open(sys::mg_embed_shutdown, || sys::mg_embed_init_vulkan(instance, physical_device, device, queue, get_instance_proc_addr, frames))?, ui: Ui::new() })
    }
    /// Where the next frame or separate window is drawn. `format` is the `VkFormat` of the view.
    ///
    /// # Safety
    /// `command_buffer` must be recording, outside a render pass. `image` and `view` are a `VkImage` and `VkImageView` with the usages COLOR_ATTACHMENT and TRANSFER_SRC, in the layout
    /// COLOR_ATTACHMENT_OPTIMAL. All must stay valid until the GPU has finished the drawing.
    #[allow(clippy::too_many_arguments)]
    pub unsafe fn vulkan_target(&mut self, command_buffer: *mut c_void, image: u64, view: u64, format: i32, width: i32, height: i32, samples: i32) { sys::mg_vulkan_target(command_buffer, image, view, format, width, height, samples) }
    /// What the last frame drew, for a renderer of your own. Start with [`headless`](Self::headless) and use the shaders from [`shader_source`].
    pub fn draw_data(&mut self) -> &sys::mg_draw_list { unsafe { &*sys::mg_draw_data() } }
    /// Builds and draws one frame. `seconds` is the time since the last one.
    pub fn frame<R>(&mut self, width: f32, height: f32, scale: f32, seconds: f32, build: impl FnOnce(&Ui) -> R) -> R {
        unsafe { sys::mg_frame_begin(width, height, scale, seconds) };
        let result = build(&self.ui);
        unsafe { sys::mg_frame_end() };
        result
    }
    /// Lets panels and floating windows leave the app. Call it before every [`frame`](Self::frame) with the place of the app
    /// window and the monitors, each as x, y, width and height. Without monitors everything stays inside.
    pub fn outside_frame(&mut self, x: f32, y: f32, monitors: &[[f32; 4]]) {
        unsafe { sys::mg_outside_frame(x, y, monitors.as_ptr().cast(), monitors.len() as c_int) }
    }
    /// What is outside after a frame. Give each entry a borderless desktop window with its `id`.
    pub fn outside(&self) -> Vec<Outside> {
        (0..unsafe { sys::mg_outside_count() }).filter_map(|i| {
            let mut o = std::mem::MaybeUninit::<sys::mg_outside>::zeroed();
            if unsafe { sys::mg_outside_get(i, o.as_mut_ptr()) } == 0 { return None; }
            let o = unsafe { o.assume_init() };
            Some(Outside {
                id: o.id,
                kind: match o.kind { sys::MG_OUTSIDE_POPUP => OutsideKind::Popup, sys::MG_OUTSIDE_LABEL => OutsideKind::Label, _ => OutsideKind::Window },
                x: o.x, y: o.y, width: o.width, height: o.height,
                pixels: (o.pixel_width, o.pixel_height),
                title: unsafe { CStr::from_ptr(o.title) }.to_string_lossy().into_owned(),
            })
        }).collect()
    }
    /// Draws the entry at this position of [`outside`](Self::outside) into the bound framebuffer or render target.
    pub fn outside_render(&mut self, index: usize) { unsafe { sys::mg_outside_render(index as c_int) } }
    /// The `id` of the separate window the mouse is in, or 0 for the app. [`mouse`](Self::mouse) is always measured from the app window.
    pub fn outside_mouse(&mut self, id: u32) { unsafe { sys::mg_outside_mouse(id) } }
    /// The close button of a separate window: closes the panel, or brings it back into the app.
    pub fn outside_close(&mut self, id: u32) { unsafe { sys::mg_outside_close(id) } }
    pub fn mouse(&mut self, x: f32, y: f32) { unsafe { sys::mg_input_mouse(x, y) } }
    /// 0 is left, 1 is right, 2 is middle.
    pub fn mouse_button(&mut self, button: i32, down: bool) { unsafe { sys::mg_input_button(button, down as c_int) } }
    pub fn scroll(&mut self, x: f32, y: f32) { unsafe { sys::mg_input_scroll(x, y) } }
    /// GLFW key codes. `mods`: 1 Shift, 2 Ctrl, 4 Alt, 8 Super.
    pub fn key(&mut self, key: i32, down: bool, mods: i32) { unsafe { sys::mg_input_key(key, down as c_int, mods) } }
    pub fn char(&mut self, ch: char) { unsafe { sys::mg_input_char(ch as u32) } }
    /// Call it every frame: the `sys::MG_PAD_*` buttons that are down, and the left stick. [`App`] does this for you.
    pub fn gamepad(&mut self, buttons: i32, x: f32, y: f32) { unsafe { sys::mg_input_gamepad(buttons as u32, x, y) } }
    /// Whether the mouse is over MeGUI, so your program should ignore it.
    pub fn wants_mouse(&self) -> bool { unsafe { sys::mg_wants_mouse() != 0 } }
    pub fn wants_keyboard(&self) -> bool { unsafe { sys::mg_wants_keyboard() != 0 } }
}

/// The shaders for a renderer of your own, one of the `sys::MG_SHADER_*` constants.
pub fn shader_source(shader: c_int) -> String { text(unsafe { sys::mg_shader_source(shader) }) }

/// Everything you can put on screen. You get one inside [`run`] and [`Embedded::frame`].
///
/// Methods that take a closure draw its contents inside that part. Methods that return `bool` report a change or a click.
pub struct Ui { _single_thread: PhantomData<*const ()> }

/// Structure.
impl Ui {
    fn new() -> Self { Self { _single_thread: PhantomData } }

    /// A window that fills the app.
    pub fn window(&self, title: &str, build: impl FnOnce()) {
        if unsafe { sys::mg_window_begin(c(title).as_ptr(), 0.0, 0.0, sys::MG_WINDOW_FILL as u32) } != 0 { build() }
        unsafe { sys::mg_window_end() }
    }
    /// A window you can move and resize inside the app.
    pub fn floating_window(&self, title: &str, width: f32, height: f32, options: WindowOptions, build: impl FnOnce()) {
        let mut flags = 0;
        if options.fixed_position { flags |= sys::MG_WINDOW_NO_MOVE }
        if options.fixed_size { flags |= sys::MG_WINDOW_NO_RESIZE }
        if options.no_shadow { flags |= sys::MG_WINDOW_NO_SHADOW }
        if options.glass { flags |= sys::MG_WINDOW_GLASS }
        if unsafe { sys::mg_window_begin(c(title).as_ptr(), width, height, flags as u32) } != 0 { build() }
        unsafe { sys::mg_window_end() }
    }
    /// Where the next floating window first appears.
    pub fn window_position(&self, x: f32, y: f32) { unsafe { sys::mg_window_position(x, y) } }
    /// Minimize and close buttons. True when close was clicked.
    pub fn window_controls(&self) -> bool { unsafe { sys::mg_window_controls() != 0 } }
    pub fn sidebar(&self, build: impl FnOnce()) { self.sidebar_styled(SidebarStyle::Full, 0.0, build) }
    /// Width 0 is automatic.
    pub fn sidebar_styled(&self, style: SidebarStyle, width: f32, build: impl FnOnce()) {
        unsafe { sys::mg_sidebar_begin(style as c_int, width) };
        build();
        unsafe { sys::mg_sidebar_end() }
    }
    /// Pins what follows to the bottom of the sidebar.
    pub fn sidebar_bottom(&self) { unsafe { sys::mg_sidebar_bottom() } }
    pub fn brand(&self, title: &str, subtitle: &str, icon: &str) { unsafe { sys::mg_brand(c(title).as_ptr(), c(subtitle).as_ptr(), c(icon).as_ptr()) } }
    pub fn nav_group(&self, label: &str) { unsafe { sys::mg_nav_group(c(label).as_ptr()) } }
    /// A navigation entry that sets `current` to `value`. Works with your own enum.
    pub fn nav<T: PartialEq>(&self, label: &str, icon: &str, current: &mut T, value: T) -> bool {
        choice(current, value, |p, v| unsafe { sys::mg_nav_item(c(label).as_ptr(), c(icon).as_ptr(), p, v) })
    }
    pub fn profile(&self, name: &str, detail: &str) -> bool { unsafe { sys::mg_profile(c(name).as_ptr(), c(detail).as_ptr()) != 0 } }
    pub fn header(&self, build: impl FnOnce()) {
        unsafe { sys::mg_header_begin() };
        build();
        unsafe { sys::mg_header_end() }
    }
    /// Aligns what follows in the header to the right.
    pub fn header_right(&self) { unsafe { sys::mg_header_right() } }
    pub fn title(&self, title: &str, subtitle: &str) { unsafe { sys::mg_title(c(title).as_ptr(), c(subtitle).as_ptr()) } }
    /// Floats over the bottom of the window, on glass. Each item is a name and an icon. Call it after the content.
    pub fn tab_bar(&self, id: &str, current: &mut usize, items: &[(&str, &str)]) -> bool {
        let names: Vec<&str> = items.iter().map(|p| p.0).collect();
        let icons: Vec<&str> = items.iter().map(|p| p.1).collect();
        let mut at = *current as c_int;
        let changed = list(&names, |p, n| list(&icons, |q, _| unsafe { sys::mg_tab_bar(c(id).as_ptr(), p, q, n, &mut at) != 0 }));
        *current = at.max(0) as usize;
        changed
    }
    pub fn tabs(&self, id: &str, current: &mut usize, items: &[&str]) -> bool {
        list(items, |p, n| index(current, |v| unsafe { sys::mg_tabs(c(id).as_ptr(), p, n, v) }))
    }
    pub fn icon_button(&self, id: &str, icon: &str, tooltip: &str) -> bool { unsafe { sys::mg_icon_button(c(id).as_ptr(), c(icon).as_ptr(), c(tooltip).as_ptr()) != 0 } }
    pub fn footer(&self, left: &str, right: &str) { unsafe { sys::mg_footer(c(left).as_ptr(), c(right).as_ptr()) } }
    /// The scrolling page area.
    pub fn content(&self, build: impl FnOnce()) {
        unsafe { sys::mg_content_begin() };
        build();
        unsafe { sys::mg_content_end() }
    }
    /// Call [`next_column`](Self::next_column) between columns.
    pub fn columns(&self, count: i32, build: impl FnOnce()) {
        unsafe { sys::mg_columns_begin(count) };
        build();
        unsafe { sys::mg_columns_end() }
    }
    pub fn next_column(&self) { unsafe { sys::mg_column_next() } }
    /// The next items share one line equally.
    pub fn row(&self, count: i32, build: impl FnOnce()) {
        unsafe { sys::mg_row_begin(count) };
        build();
        unsafe { sys::mg_row_end() }
    }
    pub fn card(&self, title: &str, icon: &str, build: impl FnOnce()) {
        unsafe { sys::mg_card_begin(c(title).as_ptr(), c(icon).as_ptr()) };
        build();
        unsafe { sys::mg_card_end() }
    }
    /// A card with a switch in its header. Its controls dim while it is off.
    pub fn card_toggle(&self, title: &str, icon: &str, enabled: &mut bool, build: impl FnOnce()) {
        flag(enabled, |v| unsafe { sys::mg_card_toggle_begin(c(title).as_ptr(), c(icon).as_ptr(), v) });
        build();
        unsafe { sys::mg_card_end() }
    }
    /// A card with a fixed height that scrolls. Height 0 fills the space left.
    pub fn panel(&self, title: &str, icon: &str, height: f32, build: impl FnOnce()) {
        unsafe { sys::mg_panel_begin(c(title).as_ptr(), c(icon).as_ptr(), height) };
        build();
        unsafe { sys::mg_panel_end() }
    }
    pub fn scroll(&self, id: &str, height: f32, build: impl FnOnce()) {
        unsafe { sys::mg_scroll_begin(c(id).as_ptr(), height) };
        build();
        unsafe { sys::mg_scroll_end() }
    }
    /// Two panes with a divider the user can drag. Height 0 fills the space left.
    pub fn split(&self, id: &str, direction: Direction, ratio: &mut f32, height: f32, first: impl FnOnce(), second: impl FnOnce()) {
        unsafe { sys::mg_split_begin(c(id).as_ptr(), (direction == Direction::Stacked) as c_int, ratio, height) };
        first();
        unsafe { sys::mg_split_next() };
        second();
        unsafe { sys::mg_split_end() }
    }
}

/// Controls.
impl Ui {
    pub fn button(&self, label: &str) -> bool { self.button_styled(label, ButtonStyle::Default, "") }
    pub fn button_styled(&self, label: &str, style: ButtonStyle, icon: &str) -> bool { unsafe { sys::mg_button_ex(c(label).as_ptr(), c(icon).as_ptr(), style as c_int) != 0 } }
    pub fn toggle(&self, label: &str, value: &mut bool) -> bool { flag(value, |v| unsafe { sys::mg_toggle(c(label).as_ptr(), v) }) }
    pub fn checkbox(&self, label: &str, value: &mut bool) -> bool { flag(value, |v| unsafe { sys::mg_checkbox(c(label).as_ptr(), v) }) }
    pub fn radio<T: PartialEq>(&self, label: &str, current: &mut T, value: T) -> bool { choice(current, value, |p, v| unsafe { sys::mg_radio(c(label).as_ptr(), p, v) }) }
    /// Works with `f32` and `i32`.
    pub fn slider<T: SliderValue>(&self, label: &str, value: &mut T, range: RangeInclusive<T>) -> bool { T::slide(label, value, range, None) }
    /// `format` is a C format with one number, such as `"%.0f%%"`.
    pub fn slider_format<T: SliderValue>(&self, label: &str, value: &mut T, range: RangeInclusive<T>, format: &str) -> bool { T::slide(label, value, range, Some(format)) }
    pub fn range(&self, label: &str, low: &mut f32, high: &mut f32, limits: RangeInclusive<f32>, format: &str) -> bool {
        unsafe { sys::mg_range(c(label).as_ptr(), low, high, *limits.start(), *limits.end(), c(format).as_ptr()) != 0 }
    }
    pub fn number(&self, label: &str, value: &mut f32, step: f32, limits: RangeInclusive<f32>, format: &str) -> bool {
        unsafe { sys::mg_number(c(label).as_ptr(), value, step, *limits.start(), *limits.end(), c(format).as_ptr()) != 0 }
    }
    pub fn combo(&self, label: &str, current: &mut usize, items: &[&str]) -> bool {
        list(items, |p, n| index(current, |v| unsafe { sys::mg_combo(c(label).as_ptr(), v, p, n) }))
    }
    /// Any of up to 32 items, one bit each.
    pub fn multi_combo(&self, label: &str, mask: &mut u32, items: &[&str]) -> bool { list(items, |p, n| unsafe { sys::mg_multi_combo(c(label).as_ptr(), mask, p, n) != 0 }) }
    /// Small switches that wrap, up to 32. One bit of the mask for each.
    pub fn chips(&self, label: &str, mask: &mut u32, items: &[&str]) -> bool { list(items, |p, n| unsafe { sys::mg_chips(c(label).as_ptr(), p, n, mask) != 0 }) }
    /// A large switch with an icon and a line of detail, for a row of them.
    pub fn tile(&self, label: &str, detail: &str, icon: &str, value: &mut bool) -> bool { flag(value, |v| unsafe { sys::mg_tile(c(label).as_ptr(), c(detail).as_ptr(), c(icon).as_ptr(), v) }) }
    /// Stars, up to `most`.
    pub fn rating(&self, label: &str, value: &mut i32, most: i32) -> bool { unsafe { sys::mg_rating(c(label).as_ptr(), value, most) != 0 } }
    /// A field that opens all icons, with a search.
    pub fn icon_picker(&self, label: &str, icon: &mut String) -> bool { edit(icon, 64, |p, n| unsafe { sys::mg_icon_picker(c(label).as_ptr(), p, n) }) }
    /// A key code, or `-(button + 1)` for a mouse button. 0 is none.
    pub fn keybind(&self, label: &str, key: &mut i32) -> bool { unsafe { sys::mg_keybind(c(label).as_ptr(), key) != 0 } }
    /// Red, green, blue and alpha from 0 to 1.
    pub fn color(&self, label: &str, rgba: &mut [f32; 4]) -> bool { unsafe { sys::mg_color(c(label).as_ptr(), rgba.as_mut_ptr()) != 0 } }
    pub fn selectable(&self, label: &str, icon: &str, selected: bool) -> bool { unsafe { sys::mg_selectable(c(label).as_ptr(), c(icon).as_ptr(), selected as c_int) != 0 } }
    pub fn search(&self, id: &str, value: &mut String, hint: &str) -> bool { edit(value, 512, |p, n| unsafe { sys::mg_search(c(id).as_ptr(), p, n, c(hint).as_ptr()) }) }
    pub fn input(&self, label: &str, value: &mut String, hint: &str) -> bool { self.input_with(label, value, hint, TextOptions::default()) }
    pub fn input_with(&self, label: &str, value: &mut String, hint: &str, options: TextOptions) -> bool {
        edit(value, 4096, |p, n| unsafe { sys::mg_input_text(c(label).as_ptr(), p, n, c(hint).as_ptr(), options.bits()) })
    }
    /// Several lines of text. Height 0 fills the space left.
    pub fn text_area(&self, id: &str, value: &mut String, height: f32, options: TextOptions) -> bool {
        edit(value, 65536, |p, n| unsafe { sys::mg_text_area(c(id).as_ptr(), p, n, height, options.bits()) })
    }
}

/// Text, feedback and data.
impl Ui {
    pub fn text(&self, text: &str) { unsafe { sys::mg_text(c(text).as_ptr()) } }
    pub fn muted(&self, text: &str) { unsafe { sys::mg_text_muted(c(text).as_ptr()) } }
    pub fn text_colored(&self, text: &str, rgba: u32) { unsafe { sys::mg_text_colored(c(text).as_ptr(), rgba) } }
    pub fn heading(&self, text: &str) { unsafe { sys::mg_heading(c(text).as_ptr()) } }
    pub fn badge(&self, label: &str, value: &str, level: Level) { unsafe { sys::mg_badge(c(label).as_ptr(), c(value).as_ptr(), level as c_int) } }
    pub fn separator(&self) { unsafe { sys::mg_separator() } }
    pub fn space(&self, height: f32) { unsafe { sys::mg_space(height) } }
    /// Small text under the next toggle, checkbox or slider.
    pub fn describe(&self, text: &str) { unsafe { sys::mg_describe(c(text).as_ptr()) } }
    /// Tooltip for the previous item.
    pub fn tooltip(&self, text: &str) { unsafe { sys::mg_tooltip(c(text).as_ptr()) } }
    pub fn progress(&self, label: &str, fraction: f32) { unsafe { sys::mg_progress(c(label).as_ptr(), fraction) } }
    pub fn spinner(&self, size: f32) { unsafe { sys::mg_spinner(size) } }
    pub fn notify(&self, level: Level, title: &str, text: &str) { unsafe { sys::mg_notify(level as c_int, c(title).as_ptr(), c(text).as_ptr(), 4.0) } }
    /// A loading screen over the whole window. `None` means the progress is unknown.
    pub fn loading(&self, title: &str, status: &str, fraction: Option<f32>) { unsafe { sys::mg_loading(c(title).as_ptr(), c(status).as_ptr(), fraction.unwrap_or(-1.0)) } }
    /// A tree branch. `build` runs while it is open.
    pub fn tree<T: PartialEq>(&self, label: &str, icon: &str, selected: &mut T, value: T, build: impl FnOnce(&mut T)) {
        if choice(selected, value, |p, v| unsafe { sys::mg_tree_begin(c(label).as_ptr(), c(icon).as_ptr(), p, v) }) {
            build(selected);
            unsafe { sys::mg_tree_end() }
        }
    }
    pub fn leaf<T: PartialEq>(&self, label: &str, icon: &str, selected: &mut T, value: T) -> bool {
        choice(selected, value, |p, v| unsafe { sys::mg_tree_leaf(c(label).as_ptr(), c(icon).as_ptr(), p, v) })
    }
    /// `build` gets the column the user sorted by and whether it is descending. Sort your data, then add rows.
    pub fn table(&self, id: &str, headers: &[&str], height: f32, build: impl FnOnce(Option<(usize, bool)>)) {
        list(headers, |p, n| unsafe { sys::mg_table_begin(c(id).as_ptr(), p, n, height) });
        let (mut column, mut descending) = (-1, 0);
        unsafe { sys::mg_table_sort(&mut column, &mut descending) };
        build(usize::try_from(column).ok().map(|i| (i, descending != 0)));
        unsafe { sys::mg_table_end() }
    }
    /// Starts a row. True when it was clicked.
    pub fn table_row(&self, selected: bool) -> bool { unsafe { sys::mg_table_row(selected as c_int) != 0 } }
    pub fn cell(&self, text: &str) { unsafe { sys::mg_table_cell(c(text).as_ptr()) } }
    pub fn cell_badge(&self, text: &str, level: Level) { unsafe { sys::mg_table_cell_badge(c(text).as_ptr(), level as c_int) } }
    /// Add lines with [`log_line`](Self::log_line).
    pub fn log(&self, id: &str, height: f32, build: impl FnOnce()) {
        unsafe { sys::mg_log_begin(c(id).as_ptr(), height) };
        build();
        unsafe { sys::mg_log_end() }
    }
    pub fn log_line(&self, level: Level, time: &str, text: &str) { unsafe { sys::mg_log_line(level as c_int, c(time).as_ptr(), c(text).as_ptr()) } }
    pub fn stat(&self, label: &str, value: &str, change: &str, level: Level, history: &[f32]) {
        unsafe { sys::mg_stat(c(label).as_ptr(), c(value).as_ptr(), c(change).as_ptr(), level as c_int, history.as_ptr(), history.len() as c_int) }
    }
    /// `None` fits the data.
    pub fn plot_line(&self, id: &str, values: &[f32], limits: Option<(f32, f32)>, height: f32) {
        let (low, high) = limits.unwrap_or_default();
        unsafe { sys::mg_plot_line(c(id).as_ptr(), values.as_ptr(), values.len() as c_int, low, high, height) }
    }
    pub fn plot_bars(&self, id: &str, values: &[f32], limits: Option<(f32, f32)>, height: f32) {
        let (low, high) = limits.unwrap_or_default();
        unsafe { sys::mg_plot_bars(c(id).as_ptr(), values.as_ptr(), values.len() as c_int, low, high, height) }
    }
    pub fn gauge(&self, label: &str, value: &str, fraction: f32) { unsafe { sys::mg_gauge(c(label).as_ptr(), c(value).as_ptr(), fraction) } }
}

/// Popups.
impl Ui {
    /// A gear on the previous toggle, checkbox or card that opens more options.
    pub fn settings(&self, build: impl FnOnce()) {
        if unsafe { sys::mg_settings_begin() } != 0 { build(); unsafe { sys::mg_settings_end() } }
    }
    pub fn open_popup(&self, id: &str) { unsafe { sys::mg_popup_open(c(id).as_ptr()) } }
    pub fn popup(&self, id: &str, width: f32, build: impl FnOnce()) {
        if unsafe { sys::mg_popup_begin(c(id).as_ptr(), width) } != 0 { build(); unsafe { sys::mg_popup_end() } }
    }
    pub fn open_modal(&self, id: &str) { unsafe { sys::mg_modal_open(c(id).as_ptr()) } }
    pub fn modal(&self, id: &str, title: &str, width: f32, build: impl FnOnce()) {
        if unsafe { sys::mg_modal_begin(c(id).as_ptr(), c(title).as_ptr(), width) } != 0 { build(); unsafe { sys::mg_modal_end() } }
    }
    /// Closes the popup or modal this is called in.
    pub fn close_popup(&self) { unsafe { sys::mg_popup_close() } }
    /// A right-click menu for the previous item.
    pub fn context_menu(&self, id: &str, build: impl FnOnce()) {
        if unsafe { sys::mg_item_right_clicked() } != 0 { self.open_popup(id) }
        self.popup(id, 190.0, build)
    }
}

/// Docking, menus, drag and drop and long lists.
impl Ui {
    /// An area with [`dock_panel`](Self::dock_panel)s that people drag to rearrange. Height 0 fills the space left.
    pub fn dock(&self, id: &str, height: f32, build: impl FnOnce()) {
        unsafe { sys::mg_dock_begin(c(id).as_ptr(), height) };
        build();
        unsafe { sys::mg_dock_end() }
    }
    /// `side` and `size` only matter the first time. Size 0 is automatic.
    pub fn dock_panel(&self, title: &str, icon: &str, side: Dock, size: f32, build: impl FnOnce()) {
        if unsafe { sys::mg_dock_panel_begin(c(title).as_ptr(), c(icon).as_ptr(), std::ptr::null_mut(), side as c_int, size) } != 0 { build(); unsafe { sys::mg_dock_panel_end() } }
    }
    /// A panel with a close button.
    pub fn dock_panel_closable(&self, title: &str, icon: &str, open: &mut bool, side: Dock, size: f32, build: impl FnOnce()) {
        if flag(open, |v| unsafe { sys::mg_dock_panel_begin(c(title).as_ptr(), c(icon).as_ptr(), v, side as c_int, size) }) { build(); unsafe { sys::mg_dock_panel_end() } }
    }
    /// Brings a panel's tab to the front.
    pub fn dock_show(&self, dock: &str, panel: &str) { unsafe { sys::mg_dock_show(c(dock).as_ptr(), c(panel).as_ptr()) } }
    /// Goes back to the starting layout.
    pub fn dock_reset(&self, dock: &str) { unsafe { sys::mg_dock_reset(c(dock).as_ptr()) } }
    /// A button that opens a menu of [`menu_item`](Self::menu_item)s. Fits in a header.
    pub fn menu(&self, label: &str, build: impl FnOnce()) {
        if unsafe { sys::mg_menu_begin(c(label).as_ptr()) } != 0 { build(); unsafe { sys::mg_menu_end() } }
    }
    /// `shortcut` is only shown. Use [`shortcut`](Self::shortcut) to react to it.
    pub fn menu_item(&self, label: &str, icon: &str, shortcut: &str) -> bool { unsafe { sys::mg_menu_item(c(label).as_ptr(), c(icon).as_ptr(), c(shortcut).as_ptr()) != 0 } }
    /// Lets people drag the previous item. True while they do.
    pub fn drag_source(&self, kind: &str, payload: i32, label: &str) -> bool { unsafe { sys::mg_drag_source(c(kind).as_ptr(), payload, c(label).as_ptr()) != 0 } }
    /// Lets the previous item accept a drag of this kind. Returns the payload when something was dropped.
    pub fn drop_target(&self, kind: &str) -> Option<i32> {
        let mut payload = 0;
        (unsafe { sys::mg_drop_target(c(kind).as_ptr(), &mut payload) } != 0).then_some(payload)
    }
    /// Calls `row` only for the rows on screen, so a million cost the same as twenty.
    pub fn list(&self, id: &str, height: f32, count: usize, row_height: f32, mut row: impl FnMut(usize)) {
        let (mut first, mut last) = (0, 0);
        unsafe { sys::mg_list_begin(c(id).as_ptr(), height, count.min(c_int::MAX as usize) as c_int, row_height, &mut first, &mut last) };
        for i in first..last { row(i as usize) }
        unsafe { sys::mg_list_end() }
    }
}

/// Number fields, dates and suggestions.
impl Ui {
    /// 1 to 4 numbers, such as a position. Drag sideways, or click to type.
    pub fn vector(&self, label: &str, values: &mut [f32], step: f32, format: &str) -> bool {
        unsafe { sys::mg_vector(c(label).as_ptr(), values.as_mut_ptr(), values.len().min(4) as c_int, step, c(format).as_ptr()) != 0 }
    }
    pub fn knob(&self, label: &str, value: &mut f32, range: RangeInclusive<f32>, format: &str) -> bool {
        unsafe { sys::mg_knob(c(label).as_ptr(), value, *range.start(), *range.end(), c(format).as_ptr()) != 0 }
    }
    pub fn slider_vertical(&self, label: &str, value: &mut f32, range: RangeInclusive<f32>, height: f32, format: &str) -> bool {
        unsafe { sys::mg_slider_vertical(c(label).as_ptr(), value, *range.start(), *range.end(), height, c(format).as_ptr()) != 0 }
    }
    pub fn date(&self, label: &str, date: &mut Date) -> bool { unsafe { sys::mg_date(c(label).as_ptr(), &mut date.year, &mut date.month, &mut date.day) != 0 } }
    /// A text field that offers matching items while people type.
    pub fn input_suggest(&self, label: &str, value: &mut String, hint: &str, items: &[&str]) -> bool {
        list(items, |p, n| edit(value, 4096, |b, size| unsafe { sys::mg_input_suggest(c(label).as_ptr(), b, size, c(hint).as_ptr(), p, n) }))
    }
}

/// Parts of pages.
impl Ui {
    /// A message on the page.
    pub fn alert(&self, title: &str, text: &str, level: Level) { unsafe { sys::mg_alert(c(title).as_ptr(), c(text).as_ptr(), level as c_int, std::ptr::null_mut()); } }
    /// A message with a button that closes it. True when it was closed now.
    pub fn alert_closable(&self, title: &str, text: &str, level: Level, open: &mut bool) -> bool { flag(open, |p| unsafe { sys::mg_alert(c(title).as_ptr(), c(text).as_ptr(), level as c_int, p) }) }
    /// A round picture with the first letters. Size 0 is the usual one. True when clicked.
    pub fn avatar(&self, name: &str, size: f32, presence: Presence) -> bool { unsafe { sys::mg_avatar(c(name).as_ptr(), size, presence as c_int) != 0 } }
    /// Several that overlap, the rest as +3. `most` 0 shows all. The one that was clicked.
    pub fn avatars(&self, id: &str, names: &[&str], size: f32, most: i32) -> Option<usize> { usize::try_from(list(names, |p, n| unsafe { sys::mg_avatars(c(id).as_ptr(), p, n, size, most) })).ok() }
    /// A picture with two lines.
    pub fn person(&self, name: &str, detail: &str, presence: Presence) { unsafe { sys::mg_person(c(name).as_ptr(), c(detail).as_ptr(), presence as c_int) } }
    /// Where somebody is in a process. `current` = the number of items: all done.
    pub fn steps(&self, id: &str, current: &mut usize, items: &[&str]) -> bool { list(items, |p, n| index(current, |v| unsafe { sys::mg_steps(c(id).as_ptr(), p, n, v) })) }
    /// The way to this page. The one that was clicked.
    pub fn breadcrumbs(&self, id: &str, items: &[&str]) -> Option<usize> { usize::try_from(list(items, |p, n| unsafe { sys::mg_breadcrumbs(c(id).as_ptr(), p, n) })).ok() }
    /// Page numbers from 1 to `count`.
    pub fn pages(&self, id: &str, page: &mut i32, count: i32) -> bool { unsafe { sys::mg_pages(c(id).as_ptr(), page, count) != 0 } }
    /// `Ctrl+K` drawn as keys, with a label.
    pub fn key_caps(&self, keys: &str, label: &str) { unsafe { sys::mg_key_caps(c(keys).as_ptr(), c(label).as_ptr()) } }
    /// Holds the place of something that is still loading. Width 0 fills, height 0 is the usual one.
    pub fn skeleton(&self, kind: Skeleton, width: f32, height: f32) { unsafe { sys::mg_skeleton(kind as c_int, width, height) } }
    /// For a page or list with nothing in it. Height 0 is automatic.
    pub fn empty(&self, icon: &str, title: &str, text: &str, height: f32) { unsafe { sys::mg_empty(c(icon).as_ptr(), c(title).as_ptr(), c(text).as_ptr(), height) } }
    /// A line that opens and closes what `build` adds.
    pub fn fold(&self, label: &str, icon: &str, open: &mut bool, build: impl FnOnce()) {
        let mut v = *open as c_int;
        if unsafe { sys::mg_fold_begin(c(label).as_ptr(), c(icon).as_ptr(), &mut v) } != 0 {
            build();
            unsafe { sys::mg_fold_end() }
        }
        *open = v != 0;
    }
    /// A slider from 0 to 1 that shows how much one can see through.
    pub fn opacity(&self, label: &str, value: &mut f32) -> bool { unsafe { sys::mg_opacity(c(label).as_ptr(), value) != 0 } }
}

/// Charts, and tables with controls.
impl Ui {
    /// Axes, a legend and a tooltip around the [`series`](Self::series) that `build` adds. Drag to pan, wheel to zoom
    /// (with Ctrl on pages that scroll), double-click to fit.
    pub fn chart(&self, id: &str, height: f32, build: impl FnOnce()) { self.chart_with(id, height, ChartOptions::default(), build) }
    pub fn chart_with(&self, id: &str, height: f32, options: ChartOptions, build: impl FnOnce()) {
        let flags = if options.fixed { sys::MG_CHART_FIXED } else { 0 } | if options.no_legend { sys::MG_CHART_NO_LEGEND } else { 0 };
        unsafe { sys::mg_chart_begin(c(id).as_ptr(), height, flags as u32) };
        build();
        unsafe { sys::mg_chart_end() }
    }
    /// `None` fits the data. An empty format is automatic.
    pub fn axis_x(&self, label: &str, limits: Option<(f32, f32)>, format: &str) { self.axis(0, label, limits, format) }
    pub fn axis_y(&self, label: &str, limits: Option<(f32, f32)>, format: &str) { self.axis(1, label, limits, format) }
    fn axis(&self, axis: c_int, label: &str, limits: Option<(f32, f32)>, format: &str) {
        let (low, high) = limits.unwrap_or_default();
        unsafe { sys::mg_chart_axis(axis, c(label).as_ptr(), low, high, c(format).as_ptr()) }
    }
    /// The values are at x = 0, 1, 2 and so on.
    pub fn series(&self, kind: Series, name: &str, y: &[f32]) { unsafe { sys::mg_chart_series(kind as c_int, c(name).as_ptr(), std::ptr::null(), y.as_ptr(), y.len() as c_int) } }
    pub fn series_xy(&self, kind: Series, name: &str, x: &[f32], y: &[f32]) { unsafe { sys::mg_chart_series(kind as c_int, c(name).as_ptr(), x.as_ptr(), y.as_ptr(), x.len().min(y.len()) as c_int) } }
    /// For the next series.
    pub fn series_color(&self, rgba: u32) { unsafe { sys::mg_chart_color(rgba) } }
    /// Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again.
    pub fn rings(&self, id: &str, parts: &[(&str, f32)], height: f32) {
        let (names, values): (Vec<&str>, Vec<f32>) = parts.iter().copied().unzip();
        list(&names, |p, n| unsafe { sys::mg_rings(c(id).as_ptr(), p, values.as_ptr(), n, height) })
    }
    pub fn donut(&self, id: &str, parts: &[(&str, f32)], height: f32) {
        let (names, values): (Vec<&str>, Vec<f32>) = parts.iter().copied().unzip();
        list(&names, |p, n| unsafe { sys::mg_donut(c(id).as_ptr(), p, values.as_ptr(), n, height) })
    }
    /// `values` are row by row. `None` fits the data.
    pub fn heatmap(&self, id: &str, values: &[f32], columns: usize, limits: Option<(f32, f32)>, height: f32) {
        let (low, high) = limits.unwrap_or_default();
        let rows = values.len().checked_div(columns).unwrap_or(0);
        unsafe { sys::mg_heatmap(c(id).as_ptr(), values.as_ptr(), rows as c_int, columns as c_int, low, high, height) }
    }
    /// A table cell with a control in it.
    pub fn cell_control(&self, build: impl FnOnce()) {
        if unsafe { sys::mg_table_cell_begin() } != 0 { build(); unsafe { sys::mg_table_cell_end() } }
    }
    /// For the rows that follow.
    pub fn table_row_height(&self, height: f32) { unsafe { sys::mg_table_row_height(height) } }
    /// Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item, `clicked` is what the row returned.
    pub fn multi_select(&self, id: &str, clicked: bool, index: usize, selected: &mut [bool]) -> bool {
        // The core writes only 0 and 1, which are valid for bool.
        unsafe { sys::mg_multi_select(c(id).as_ptr(), clicked as c_int, index as c_int, selected.as_mut_ptr().cast(), selected.len() as c_int) != 0 }
    }
}

/// Canvas, nodes, curves and the timeline.
impl Ui {
    /// An endless area people pan and zoom. Any control works inside, see [`canvas_item`](Self::canvas_item). Height 0 fills the space left.
    pub fn canvas(&self, id: &str, height: f32, view: &mut View, build: impl FnOnce()) {
        unsafe { sys::mg_canvas_begin(c(id).as_ptr(), height, &mut view.x, &mut view.y, &mut view.zoom) };
        build();
        unsafe { sys::mg_canvas_end() }
    }
    /// Places what follows on the canvas.
    pub fn canvas_item(&self, x: f32, y: f32, width: f32) { unsafe { sys::mg_canvas_item(x, y, width) } }
    /// Turns a canvas position into one for the `draw_` functions.
    pub fn canvas_point(&self, x: f32, y: f32) -> (f32, f32) { let mut p = (0.0, 0.0); unsafe { sys::mg_canvas_point(x, y, &mut p.0, &mut p.1) }; p }
    pub fn canvas_mouse(&self) -> (f32, f32) { let mut p = (0.0, 0.0); unsafe { sys::mg_canvas_mouse(&mut p.0, &mut p.1) }; p }
    /// A node editor: add each [`node`](Self::node), then each [`node_link`](Self::node_link). Returns the pins the user connected, as from and to.
    pub fn nodes(&self, id: &str, height: f32, build: impl FnOnce()) -> Option<(i32, i32)> {
        unsafe { sys::mg_nodes_begin(c(id).as_ptr(), height) };
        build();
        let mut p = (0, 0);
        (unsafe { sys::mg_nodes_end(&mut p.0, &mut p.1) } != 0).then_some(p)
    }
    /// Pins and any controls. True when the user deleted it: remove it from your list.
    #[allow(clippy::too_many_arguments)]
    pub fn node(&self, node: i32, title: &str, icon: &str, x: &mut f32, y: &mut f32, width: f32, build: impl FnOnce()) -> bool {
        unsafe { sys::mg_node_begin(node, c(title).as_ptr(), c(icon).as_ptr(), x, y, width) };
        build();
        unsafe { sys::mg_node_end() != 0 }
    }
    /// Color 0 is the accent.
    pub fn node_input(&self, pin: i32, label: &str, rgba: u32) { unsafe { sys::mg_node_input(pin, c(label).as_ptr(), rgba) } }
    pub fn node_output(&self, pin: i32, label: &str, rgba: u32) { unsafe { sys::mg_node_output(pin, c(label).as_ptr(), rgba) } }
    /// True when the user removed it: remove it from your list.
    pub fn node_link(&self, link: i32, from: i32, to: i32) -> bool { unsafe { sys::mg_node_link(link, from, to) != 0 } }
    pub fn node_selected(&self, node: i32) -> bool { unsafe { sys::mg_node_selected(node) != 0 } }
    /// Right after [`nodes`](Self::nodes): shows every node.
    pub fn nodes_fit(&self) { unsafe { sys::mg_nodes_fit() } }
    /// Points are x and y from 0 to 1, sorted by x. Double-click adds one, right-click removes one.
    pub fn curve(&self, label: &str, points: &mut Vec<[f32; 2]>, height: f32) -> bool {
        let mut count = points.len() as c_int;
        let room = (points.len() + 1).max(32);
        points.resize(room, [0.0; 2]);
        let changed = unsafe { sys::mg_curve(c(label).as_ptr(), points.as_mut_ptr().cast(), &mut count, room as c_int, height) != 0 };
        points.truncate(count.max(0) as usize);
        changed
    }
    pub fn curve_at(&self, points: &[[f32; 2]], x: f32) -> f32 { unsafe { sys::mg_curve_at(points.as_ptr().cast(), points.len() as c_int, x) } }
    /// `length` is in seconds. `build` adds [`track`](Self::track)s with [`clip`](Self::clip)s and [`track_key`](Self::track_key)s. True when the user moved the time.
    pub fn timeline(&self, id: &str, time: &mut f32, length: f32, height: f32, build: impl FnOnce()) -> bool {
        let changed = unsafe { sys::mg_timeline_begin(c(id).as_ptr(), time, length, height) != 0 };
        build();
        unsafe { sys::mg_timeline_end() };
        changed
    }
    pub fn track(&self, label: &str, icon: &str) { unsafe { sys::mg_timeline_track(c(label).as_ptr(), c(icon).as_ptr()) } }
    pub fn clip(&self, label: &str, start: &mut f32, end: &mut f32, rgba: u32) -> bool { unsafe { sys::mg_timeline_clip(c(label).as_ptr(), start, end, rgba) != 0 } }
    pub fn track_key(&self, id: &str, time: &mut f32) -> bool { unsafe { sys::mg_timeline_key(c(id).as_ptr(), time) != 0 } }
}

/// Commands, undo, Markdown and tools for developers.
impl Ui {
    /// A menu inside a menu or popup.
    pub fn submenu(&self, label: &str, icon: &str, build: impl FnOnce()) {
        if unsafe { sys::mg_submenu_begin(c(label).as_ptr(), c(icon).as_ptr()) } != 0 { build(); unsafe { sys::mg_submenu_end() } }
    }
    pub fn menu_check(&self, label: &str, value: &mut bool, shortcut: &str) -> bool { flag(value, |v| unsafe { sys::mg_menu_check(c(label).as_ptr(), v, c(shortcut).as_ptr()) }) }
    /// A searchable list of everything your app can do. Ctrl+K opens it. Call it every frame, outside windows, and add [`command`](Self::command)s.
    pub fn palette(&self, hint: &str, build: impl FnOnce()) {
        if unsafe { sys::mg_palette_begin(c(hint).as_ptr()) } != 0 { build(); unsafe { sys::mg_palette_end() } }
    }
    /// True when it was chosen: run it.
    pub fn command(&self, label: &str, icon: &str, shortcut: &str) -> bool { unsafe { sys::mg_palette_item(c(label).as_ptr(), c(icon).as_ptr(), c(shortcut).as_ptr()) != 0 } }
    pub fn open_palette(&self) { unsafe { sys::mg_palette_open() } }
    /// Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo.
    pub fn undo(&self) -> bool { unsafe { sys::mg_undo() != 0 } }
    pub fn redo(&self) -> bool { unsafe { sys::mg_redo() != 0 } }
    pub fn can_undo(&self) -> bool { unsafe { sys::mg_can_undo() != 0 } }
    pub fn can_redo(&self) -> bool { unsafe { sys::mg_can_redo() != 0 } }
    /// Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame.
    pub fn undo_keys(&self) { unsafe { sys::mg_undo_keys() } }
    /// Returns the address of a link that was clicked.
    pub fn markdown(&self, text: &str) -> Option<String> {
        let link = unsafe { sys::mg_markdown(c(text).as_ptr()) };
        (!link.is_null()).then(|| self::text(link))
    }
    /// A window with speed, shapes and a picker for controls. Call it outside other windows.
    pub fn inspector(&self, open: &mut bool) { let mut v = *open as c_int; unsafe { sys::mg_inspector(&mut v) }; *open = v != 0; }
    /// Controls for every color and size of the theme, and a button that copies them as code.
    pub fn theme_editor(&self) -> bool { unsafe { sys::mg_theme_editor() != 0 } }
}

/// Animation and effects.
impl Ui {
    /// Follows `target` smoothly. Call it every frame with the same id.
    pub fn animate(&self, id: &str, target: f32, seconds: f32, ease: Ease) -> f32 { unsafe { sys::mg_animate(c(id).as_ptr(), target, seconds, ease as c_int) } }
    pub fn animate_color(&self, id: &str, target: u32, seconds: f32, ease: Ease) -> u32 { unsafe { sys::mg_animate_color(c(id).as_ptr(), target, seconds, ease as c_int) } }
    /// Follows `target` like a spring. Try a stiffness of 200 and a damping of 18.
    pub fn spring(&self, id: &str, target: f32, stiffness: f32, damping: f32) -> f32 { unsafe { sys::mg_spring(c(id).as_ptr(), target, stiffness, damping) } }
    pub fn ease(&self, ease: Ease, t: f32) -> f32 { unsafe { sys::mg_ease(ease as c_int, t) } }
    /// 0 to 1, again and again.
    pub fn repeat(&self, seconds: f32) -> f32 { unsafe { sys::mg_loop(seconds) } }
    /// 0 to 1 and back.
    pub fn pulse(&self, seconds: f32) -> f32 { unsafe { sys::mg_pulse(seconds) } }
    /// `keys` are pairs of time and value, sorted by time.
    pub fn keyframes(&self, keys: &[[f32; 2]], time: f32, ease: Ease) -> f32 { unsafe { sys::mg_keyframes(keys.as_ptr().cast(), keys.len() as c_int, time, ease as c_int) } }
    /// What `build` draws enters like this when it first appears, or appears again.
    pub fn motion(&self, id: &str, motion: Motion, seconds: f32, delay: f32, build: impl FnOnce()) {
        unsafe { sys::mg_motion_begin(c(id).as_ptr(), motion as c_int, seconds, delay) };
        build();
        unsafe { sys::mg_motion_end() }
    }
    pub fn replay(&self, id: &str) { unsafe { sys::mg_motion_replay(c(id).as_ptr()) } }
    /// Cards enter one after another on every page change. Seconds 0 turns it off.
    pub fn page_motion(&self, motion: Motion, seconds: f32, stagger: f32) { unsafe { sys::mg_page_motion(motion as c_int, seconds, stagger) } }
    /// Moves, scales and fades what `build` draws. Clicks still use the unmoved place.
    pub fn group(&self, x: f32, y: f32, scale: f32, opacity: f32, build: impl FnOnce()) {
        unsafe { sys::mg_group_begin(x, y, scale, opacity) };
        build();
        unsafe { sys::mg_group_end() }
    }
    /// Makes accent colors and effects glow. Strength 0 is off and 1 is strong. Radius is 0 to 1.
    pub fn bloom(&self, strength: f32, radius: f32) { unsafe { sys::mg_bloom(strength, radius) } }
    /// How much the next `draw_` calls glow, from 0 to 1. `None` is automatic.
    pub fn emission(&self, amount: Option<f32>) { unsafe { sys::mg_emission(amount.unwrap_or(-1.0)) } }
    /// On the previous item or card: glow, edge, shine, pulse, ripple, breathe, neon, rainbow, chase, rings, sparkle, orbit, dash, corners, scan, embers, bubbles, electric, spotlight (follows the mouse) or burst (when clicked).
    pub fn effect(&self, effect: &str, strength: f32) { unsafe { sys::mg_item_effect(c(effect).as_ptr(), strength) } }
    /// Plays confetti, sparks or ring once.
    pub fn burst(&self, kind: &str, x: f32, y: f32) { unsafe { sys::mg_burst(c(kind).as_ptr(), x, y) } }
    /// shimmer, wave, rainbow, type or gradient. Size 0 is normal.
    pub fn text_effect(&self, text: &str, effect: &str, size: f32) { unsafe { sys::mg_text_effect(c(text).as_ptr(), c(effect).as_ptr(), size) } }
    /// Adds a background of your own: `vec3 effect(vec2 uv, float aspect, float time)`. See `mg_effect_register` in megui.h.
    pub fn register_effect(&self, name: &str, shader: &str) -> Result<(), Error> {
        if unsafe { sys::mg_effect_register(c(name).as_ptr(), c(shader).as_ptr()) } != 0 { Ok(()) } else { Err(Error(text(unsafe { sys::mg_error() }))) }
    }
}

/// Look and utilities.
impl Ui {
    /// False if there is no theme with this name.
    pub fn theme(&self, name: &str) -> bool { unsafe { sys::mg_theme(c(name).as_ptr()) != 0 } }
    pub fn themes(&self) -> Vec<String> { unsafe { (0..sys::mg_theme_count()).map(|i| text(sys::mg_theme_name(i))).collect() } }
    pub fn icons(&self) -> Vec<String> { unsafe { (0..sys::mg_icon_count()).map(|i| text(sys::mg_icon_name(i))).collect() } }
    pub fn accent(&self, rgba: u32) { unsafe { sys::mg_accent(rgba, rgba) } }
    pub fn accent_gradient(&self, from: u32, to: u32) { unsafe { sys::mg_accent(from, to) } }
    /// Changes the theme until the next change.
    pub fn customize(&self, changes: &[Style]) {
        for s in changes { match *s { Style::Color(c, v) => unsafe { sys::mg_theme_color(c as c_int, v) }, Style::Metric(m, v) => unsafe { sys::mg_theme_metric(m as c_int, v) } } }
    }
    /// Changes the look of only what `build` draws.
    pub fn styled(&self, changes: &[Style], build: impl FnOnce()) {
        for s in changes { match *s { Style::Color(c, v) => unsafe { sys::mg_style_color(c as c_int, v) }, Style::Metric(m, v) => unsafe { sys::mg_style_metric(m as c_int, v) } } }
        build();
        unsafe { sys::mg_style_pop(changes.len() as c_int) }
    }
    pub fn metric(&self, metric: Metric) -> f32 { unsafe { sys::mg_theme_metric_get(metric as c_int) } }
    pub fn color_of(&self, color: ThemeColor) -> u32 { unsafe { sys::mg_theme_color_get(color as c_int) } }
    /// Keeps the current look as a theme with this name.
    pub fn add_theme(&self, name: &str) -> bool { unsafe { sys::mg_theme_add(c(name).as_ptr()) != 0 } }
    /// Writes the look to a small text file.
    pub fn save_theme(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_theme_save(path(file.as_ref()).as_ptr()) != 0 } }
    pub fn load_theme(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_theme_load(path(file.as_ref()).as_ptr()) != 0 } }
    /// Controls with which the people who use your program change its look: a theme, colors, size, corners and more.
    /// What they choose stays on top of your own theme. An empty list shows everything. True when something changed.
    pub fn look(&self, parts: &[Look]) -> bool { unsafe { sys::mg_look(look_bits(parts)) != 0 } }
    /// A small palette button that shows these controls in a popup.
    pub fn look_button(&self, parts: &[Look]) -> bool { unsafe { sys::mg_look_button(look_bits(parts)) != 0 } }
    /// What they chose as text. Empty when they changed nothing.
    pub fn look_text(&self) -> String { text(unsafe { sys::mg_look_text() }) }
    pub fn look_apply(&self, look: &str) -> bool { unsafe { sys::mg_look_apply(c(look).as_ptr()) != 0 } }
    /// Back to the look of the program.
    pub fn look_reset(&self) { unsafe { sys::mg_look_reset() } }
    /// The radii of the next window, card, button or shape.
    pub fn corners(&self, top_left: f32, top_right: f32, bottom_right: f32, bottom_left: f32) { unsafe { sys::mg_corners(top_left, top_right, bottom_right, bottom_left) } }

    /// A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar. Height 0 puts them below each other.
    pub fn glass(&self, id: &str, height: f32, build: impl FnOnce()) {
        unsafe { sys::mg_glass_begin(c(id).as_ptr(), height) };
        build();
        unsafe { sys::mg_glass_end() }
    }
    pub fn draw_glass(&self, x: f32, y: f32, width: f32, height: f32, radius: f32, tint: u32) { unsafe { sys::mg_draw_glass(x, y, width, height, radius, tint) } }
    /// Two shapes, each x, y, width and height, that flow together like drops when they are closer than `blend`.
    pub fn draw_glass_pair(&self, a: [f32; 4], b: [f32; 4], radius: f32, blend: f32, tint: u32) { unsafe { sys::mg_draw_glass_pair(a.as_ptr(), b.as_ptr(), radius, blend, tint) } }
    /// Only the light on the edge of glass.
    pub fn draw_rim(&self, x: f32, y: f32, width: f32, height: f32, radius: f32, strength: f32) { unsafe { sys::mg_draw_rim(x, y, width, height, radius, strength) } }

    /// The controls play sounds. 0 is off, which is how it starts.
    pub fn ui_sounds(&self, volume: f32) { unsafe { sys::mg_ui_sounds(volume) } }
    /// Another sound for something people do. An empty name is silence.
    pub fn ui_sound(&self, event: SoundEvent, sound: &str) { unsafe { sys::mg_ui_sound(event as c_int, c(sound).as_ptr()) } }
    /// What happened in the last frame, for your own audio engine.
    pub fn ui_event(&self) -> Option<SoundEvent> {
        use SoundEvent::*;
        [Hover, Type, Slide, Click, Tab, On, Off, Open, Close, Info, Success, Warning, Error].get(unsafe { sys::mg_ui_event() } as usize).copied()
    }
    /// Plays a built-in sound or one of your own. `None` if there is no sound with this name.
    pub fn play(&self, sound: &str) -> Option<Voice> { self.play_with(sound, Play::default()) }
    pub fn play_with(&self, sound: &str, how: Play) -> Option<Voice> {
        let (name, start) = (c(sound), if how.repeat { sys::mg_sound_loop } else { sys::mg_sound_play });
        match unsafe { start(name.as_ptr(), how.volume, how.pitch, how.pan) } { 0 => None, n => Some(Voice(n)) }
    }
    /// Changes a sound while it plays.
    pub fn set_sound(&self, voice: Voice, volume: f32, pitch: f32, pan: f32) { unsafe { sys::mg_sound_set(voice.0, volume, pitch, pan) } }
    pub fn stop_sound(&self, voice: Voice, fade_seconds: f32) { unsafe { sys::mg_sound_stop(voice.0, fade_seconds) } }
    pub fn stop_all_sounds(&self, fade_seconds: f32) { unsafe { sys::mg_sound_stop(0, fade_seconds) } }
    pub fn is_playing(&self, voice: Voice) -> bool { unsafe { sys::mg_sound_playing(voice.0) != 0 } }
    pub fn sound_volume(&self, volume: f32) { unsafe { sys::mg_sound_volume(volume) } }
    /// A WAV file.
    pub fn load_sound(&self, name: &str, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_sound_load(c(name).as_ptr(), path(file.as_ref()).as_ptr()) != 0 } }
    /// The bytes of a WAV file, for example from `include_bytes!`.
    pub fn load_sound_bytes(&self, name: &str, wav: &[u8]) -> bool { unsafe { sys::mg_sound_load_memory(c(name).as_ptr(), wav.as_ptr().cast(), wav.len() as c_int) != 0 } }
    /// Samples from -1 to 1. With 2 channels: left, right, left, right.
    pub fn create_sound(&self, name: &str, samples: &[f32], channels: u16, rate: u32) -> bool {
        channels > 0 && unsafe { sys::mg_sound_create(c(name).as_ptr(), samples.as_ptr(), (samples.len() / channels as usize) as c_int, channels as c_int, rate as c_int) != 0 }
    }
    /// A tone that slides from one pitch to another and fades away.
    pub fn create_tone(&self, name: &str, wave: Wave, from_hz: f32, to_hz: f32, seconds: f32, volume: f32) -> bool { unsafe { sys::mg_sound_tone(c(name).as_ptr(), wave as c_int, from_hz, to_hz, seconds, volume) != 0 } }
    /// How loud the left and right side are now.
    pub fn sound_level(&self) -> (f32, f32) {
        let (mut l, mut r) = (0.0, 0.0);
        unsafe { sys::mg_sound_level(&mut l, &mut r) };
        (l, r)
    }
    /// From low to high, each 0 to 1.
    pub fn sound_spectrum(&self, bands: usize) -> Vec<f32> {
        let mut v = vec![0.0; bands];
        unsafe { sys::mg_sound_spectrum(v.as_mut_ptr(), bands as c_int) };
        v
    }
    /// Bars that move with the sound.
    pub fn visualizer(&self, id: &str, bands: i32, height: f32) { unsafe { sys::mg_visualizer(c(id).as_ptr(), bands, height) } }
    /// Hands the sound to your own engine instead of the system's output. Then call [`sound_mix`] from its audio thread.
    pub fn external_sound(&self, enabled: bool) { unsafe { sys::mg_sound_external(enabled as c_int) } }

    pub fn zoom(&self, factor: f32) { unsafe { sys::mg_zoom(factor) } }
    /// none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name.
    pub fn background(&self, effect: &str) { unsafe { sys::mg_background(c(effect).as_ptr()) } }
    pub fn window_effect(&self, effect: &str, opacity: f32) { unsafe { sys::mg_window_effect(c(effect).as_ptr(), opacity) } }
    /// How much one sees of the next window and everything in it, from 0 to 1.
    pub fn window_opacity(&self, opacity: f32) { unsafe { sys::mg_window_opacity(opacity) } }
    /// The names of all backgrounds that are built in.
    pub fn backgrounds(&self) -> Vec<String> { unsafe { (0..sys::mg_background_count()).map(|i| text(sys::mg_background_name(i))).collect() } }
    /// Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in.
    pub fn background_group(&self, name: &str) -> String { text(unsafe { sys::mg_background_group(c(name).as_ptr()) }) }
    /// A field that opens a gallery with moving pictures of all of them.
    pub fn background_picker(&self, label: &str, name: &mut String) -> bool { edit(name, 128, |p, n| unsafe { sys::mg_background_picker(c(label).as_ptr(), p, n) }) }
    pub fn animations(&self, enabled: bool) { unsafe { sys::mg_animations(enabled as c_int) } }
    pub fn disabled(&self, disabled: bool, build: impl FnOnce()) {
        unsafe { sys::mg_disabled_begin(disabled as c_int) };
        build();
        unsafe { sys::mg_disabled_end() }
    }
    /// Keeps the state of equal labels apart, for example in a list.
    pub fn id(&self, id: &str, build: impl FnOnce()) {
        unsafe { sys::mg_push_id(c(id).as_ptr()) };
        build();
        unsafe { sys::mg_pop_id() }
    }
    /// Hides controls whose label does not contain the text. Empty turns it off.
    pub fn filter(&self, text: &str) { unsafe { sys::mg_filter(c(text).as_ptr()) } }
    pub fn item_hovered(&self) -> bool { unsafe { sys::mg_item_hovered() != 0 } }
    /// `mods`: 1 Shift, 2 Ctrl, 4 Alt, 8 Super.
    pub fn shortcut(&self, key: i32, mods: i32) -> bool { unsafe { sys::mg_shortcut(key, mods) != 0 } }
    pub fn key_name(&self, key: i32) -> String { text(unsafe { sys::mg_key_name(key) }) }
    pub fn time(&self) -> f32 { unsafe { sys::mg_time() } }
    pub fn fps(&self) -> f32 { unsafe { sys::mg_fps() } }
    pub fn draw_calls(&self) -> i32 { unsafe { sys::mg_stat_draw_calls() } }
    pub fn primitives(&self) -> i32 { unsafe { sys::mg_stat_primitives() } }
    /// Saves the value of every control except passwords.
    pub fn save_state(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_state_save(path(file.as_ref()).as_ptr()) != 0 } }
    /// Each control takes its value the next time it is shown.
    pub fn load_state(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_state_load(path(file.as_ref()).as_ptr()) != 0 } }
    /// Writes this frame to a PNG file.
    pub fn screenshot(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_screenshot(path(file.as_ref()).as_ptr()) != 0 } }
    /// Closes the app after this frame.
    #[cfg(feature = "app")]
    pub fn quit(&self) { unsafe { sys::mg_app_quit() } }
    /// 24x24 SVG path data, drawn as a stroke.
    pub fn register_icon(&self, name: &str, svg_path: &str) { unsafe { sys::mg_icon_register(c(name).as_ptr(), c(svg_path).as_ptr()) } }
    pub fn font(&self, regular: impl AsRef<Path>, bold: impl AsRef<Path>) -> bool { unsafe { sys::mg_font(path(regular.as_ref()).as_ptr(), path(bold.as_ref()).as_ptr()) != 0 } }
    /// Used for characters the main font lacks.
    pub fn font_fallback(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_font_fallback(path(file.as_ref()).as_ptr()) != 0 } }

    /// Needs 4 bytes for each pixel.
    ///
    /// # Panics
    /// If `rgba` is shorter than `width * height * 4`.
    pub fn create_texture(&self, rgba: &[u8], width: u16, height: u16) -> Texture {
        assert!(rgba.len() >= width as usize * height as usize * 4, "needs width * height * 4 bytes");
        Texture(unsafe { sys::mg_texture_create(rgba.as_ptr(), width as c_int, height as c_int) })
    }
    pub fn destroy_texture(&self, texture: Texture) { unsafe { sys::mg_texture_destroy(texture.0) } }
    /// Width 0 fills the space.
    pub fn image(&self, texture: Texture, width: f32, height: f32) { unsafe { sys::mg_image(texture.0, width, height) } }

    /// Reserves space for a widget you draw yourself. Width 0 fills the space.
    pub fn item(&self, id: &str, width: f32, height: f32) -> Item {
        let mut r = [0.0f32; 4];
        let state = unsafe { sys::mg_item(c(id).as_ptr(), width, height, r.as_mut_ptr()) };
        let has = |bit| state & bit != 0;
        Item { x: r[0], y: r[1], width: r[2], height: r[3], hovered: has(1), held: has(2), clicked: has(4), right_clicked: has(8) }
    }
    pub fn mouse(&self) -> (f32, f32) {
        let (mut x, mut y) = (0.0, 0.0);
        unsafe { sys::mg_mouse(&mut x, &mut y) };
        (x, y)
    }
    pub fn draw_rect(&self, x: f32, y: f32, width: f32, height: f32, radius: f32, rgba: u32) { unsafe { sys::mg_draw_rect(x, y, width, height, radius, rgba) } }
    pub fn draw_line(&self, from: (f32, f32), to: (f32, f32), thickness: f32, rgba: u32) { unsafe { sys::mg_draw_line(from.0, from.1, to.0, to.1, thickness, rgba) } }
    pub fn draw_circle(&self, x: f32, y: f32, radius: f32, rgba: u32) { unsafe { sys::mg_draw_circle(x, y, radius, rgba) } }
    pub fn draw_text(&self, x: f32, y: f32, size: f32, bold: bool, rgba: u32, text: &str) { unsafe { sys::mg_draw_text(x, y, size, bold as c_int, rgba, c(text).as_ptr()) } }
    pub fn text_width(&self, text: &str, size: f32, bold: bool) -> f32 { unsafe { sys::mg_text_width(c(text).as_ptr(), size, bold as c_int) } }
    pub fn draw_icon(&self, x: f32, y: f32, size: f32, rgba: u32, icon: &str) { unsafe { sys::mg_draw_icon(x, y, size, rgba, c(icon).as_ptr()) } }
}

/// Controls of version 1.14.
impl Ui {
    /// A number between a minus and a plus.
    pub fn stepper(&self, label: &str, value: &mut f32, range: std::ops::RangeInclusive<f32>, step: f32) -> bool { unsafe { sys::mg_stepper(c(label).as_ptr(), value, *range.start(), *range.end(), step, std::ptr::null()) != 0 } }
    /// A heart that pops. `count`: how many like it, without you.
    pub fn like(&self, label: &str, icon: &str, on: &mut bool, count: Option<u32>) -> bool {
        let count = count.map_or(-1, |n| n.min(c_int::MAX as u32) as c_int);
        flag(on, |v| unsafe { sys::mg_like(c(label).as_ptr(), c(if icon.is_empty() { "heart" } else { icon }).as_ptr(), v, count) })
    }
    /// Colors as 0xRRGGBBAA. One of them is chosen.
    pub fn swatches(&self, label: &str, colors: &[u32], current: &mut usize) -> bool { index(current, |v| unsafe { sys::mg_swatches(c(label).as_ptr(), colors.as_ptr(), colors.len() as c_int, v) }) }
    /// A direction in degrees: 0 is north, 90 is east. Size 0 is the usual one.
    pub fn compass(&self, label: &str, degrees: &mut f32, size: f32) -> bool { unsafe { sys::mg_compass(c(label).as_ptr(), degrees, size) != 0 } }
    pub fn battery(&self, label: &str, percent: f32, charging: bool) { unsafe { sys::mg_battery(c(label).as_ptr(), percent, charging as c_int) } }
    /// A music player. Times are in seconds. It plays nothing by itself: do what it returns.
    pub fn player(&self, id: &str, title: &str, artist: &str, position: &mut f32, length: f32, playing: &mut bool) -> Option<PlayerAction> {
        let mut on = *playing as c_int;
        let did = unsafe { sys::mg_player(c(id).as_ptr(), c(title).as_ptr(), c(artist).as_ptr(), position, length, &mut on) };
        *playing = on != 0;
        match did { sys::MG_PLAYER_PLAY => Some(PlayerAction::Play), sys::MG_PLAYER_BACK => Some(PlayerAction::Back), sys::MG_PLAYER_NEXT => Some(PlayerAction::Next), sys::MG_PLAYER_SEEK => Some(PlayerAction::Seek), _ => None }
    }
    pub fn quote(&self, words: &str, who: &str) { unsafe { sys::mg_quote(c(words).as_ptr(), c(who).as_ptr()) } }
    /// Colored code with a button that copies it. True when it was copied.
    pub fn code_box(&self, label: &str, code: &str) -> bool { unsafe { sys::mg_code_box(c(label).as_ptr(), c(code).as_ptr()) != 0 } }
    /// Cards to swipe through: `"icon | title | text"`.
    pub fn carousel(&self, label: &str, items: &[&str], current: &mut usize, height: f32) -> bool { list(items, |p, n| index(current, |v| unsafe { sys::mg_carousel(c(label).as_ptr(), p, n, v, height) })) }
    /// A drum to turn, as on phones.
    pub fn wheel(&self, label: &str, items: &[&str], current: &mut usize, height: f32) -> bool { list(items, |p, n| index(current, |v| unsafe { sys::mg_wheel(c(label).as_ptr(), p, n, v, height) })) }
    /// A number with its history. A change that begins with a minus is red.
    pub fn trend(&self, label: &str, value: &str, change: &str, history: &[f32]) { unsafe { sys::mg_trend(c(label).as_ptr(), c(value).as_ptr(), c(change).as_ptr(), history.as_ptr(), history.len() as c_int) } }
    /// A solid body to turn with the mouse. `turn` is in degrees.
    pub fn model(&self, label: &str, shape: Model, style: ModelStyle, turn: &mut f32, height: f32) -> bool { unsafe { sys::mg_model(c(label).as_ptr(), shape as c_int, style as c_int, turn, height) != 0 } }
    /// Cuts everything in `build` to a shape, fades its sides, or both. `round` is from 0 to 100, `percent` is how far the sides fade.
    pub fn mask(&self, shape: Mask, round: f32, sides: &[Side], percent: f32, build: impl FnOnce()) {
        unsafe { sys::mg_mask_begin(shape as c_int, round, sides.iter().fold(0, |a, &s| a | s as c_int), percent) };
        build();
        unsafe { sys::mg_mask_end() }
    }
    /// Switches the microphone of this computer. Nothing is stored or sent. True when it listens, or will in a moment.
    pub fn microphone(&self, on: bool) -> bool { unsafe { sys::mg_microphone(on as c_int) != 0 } }
    pub fn microphone_state(&self) -> Microphone { match unsafe { sys::mg_microphone_state() } { sys::MG_MIC_STARTS => Microphone::Starts, sys::MG_MIC_ON => Microphone::On, sys::MG_MIC_REFUSED => Microphone::Refused, sys::MG_MIC_MISSING => Microphone::Missing, _ => Microphone::Off } }
    /// From 0 to 1, as loud as people hear it.
    pub fn microphone_level(&self) -> f32 { unsafe { sys::mg_microphone_level() } }
    /// True while somebody speaks, also in the short pauses between words.
    pub fn speaking(&self) -> bool { unsafe { sys::mg_microphone_speaking() != 0 } }
    /// `gate`: from which level on it counts as speaking, 0.16 at first. `gain`: 1 is as it comes.
    pub fn tune_microphone(&self, gate: f32, gain: f32) { unsafe { sys::mg_microphone_tune(gate, gain) } }
    /// What came since the last call: one channel, 48000 samples in a second. Returns how many it wrote.
    pub fn read_microphone(&self, samples: &mut [f32]) -> usize { unsafe { sys::mg_microphone_read(samples.as_mut_ptr(), samples.len().min(c_int::MAX as usize) as c_int) }.max(0) as usize }
    /// Sound from somewhere else, as if it came from the microphone. Samples of several channels take turns.
    pub fn feed_microphone(&self, samples: &[f32], channels: usize) { if (1..=8).contains(&channels) { unsafe { sys::mg_microphone_feed(samples.as_ptr(), (samples.len() / channels).min(c_int::MAX as usize) as c_int, channels as c_int) } } }
    pub fn microphone_spectrum(&self, bands: &mut [f32]) { unsafe { sys::mg_microphone_spectrum(bands.as_mut_ptr(), bands.len() as c_int) } }
    /// A button that switches the microphone and says why when it cannot listen. `round`: only the button, without a row.
    pub fn microphone_button(&self, label: &str, on: &mut bool, round: bool) -> bool { flag(on, |v| unsafe { sys::mg_microphone_button(c(label).as_ptr(), v, round as c_int) }) }
    /// Shows who speaks. `level` from 0 to 1, `None` is the microphone of this computer. True while they speak.
    pub fn voice(&self, label: &str, detail: &str, level: Option<f32>, style: VoiceLook, height: f32) -> bool { unsafe { sys::mg_voice(c(label).as_ptr(), c(detail).as_ptr(), level.map_or(-1.0, |v| v.max(0.0)), style as c_int, height) != 0 } }
    /// "Nature", "Work" and so on. Empty when there is no such theme.
    pub fn theme_group(&self, name: &str) -> String { text(unsafe { sys::mg_theme_group(c(name).as_ptr()) }) }
    /// What backgrounds that react to music hear, from 0 to 1. `None`: what MeGUI plays, and the microphone while it is on.
    pub fn background_music(&self, level: Option<f32>) { unsafe { sys::mg_background_music(level.map_or(-1.0, |v| v.max(0.0))) } }
    /// "hint", "soft", "neon" and more, see [`bloom_presets`](Self::bloom_presets). False when there is no such one.
    pub fn bloom_preset(&self, name: &str) -> bool { unsafe { sys::mg_bloom_preset(c(name).as_ptr()) != 0 } }
    pub fn bloom_presets(&self) -> Vec<String> { unsafe { (0..sys::mg_bloom_preset_count()).map(|i| text(sys::mg_bloom_preset_name(i))).collect() } }
    /// "clear", "frosted", "water" and more, see [`glass_presets`](Self::glass_presets). False when there is no such one.
    pub fn glass_preset(&self, name: &str) -> bool { unsafe { sys::mg_glass_preset(c(name).as_ptr()) != 0 } }
    pub fn glass_presets(&self) -> Vec<String> { unsafe { (0..sys::mg_glass_preset_count()).map(|i| text(sys::mg_glass_preset_name(i))).collect() } }
}
/// Controls of version 1.13.
impl Ui {
    /// One of a few choices, side by side, up to 12.
    pub fn segmented(&self, label: &str, current: &mut usize, items: &[&str]) -> bool { list(items, |p, n| index(current, |v| unsafe { sys::mg_segmented(c(label).as_ptr(), p, n, v) })) }
    /// A code of digits, one box for each. It is never saved.
    pub fn pin(&self, label: &str, code: &mut String, digits: i32) -> bool { self.pin_with(label, code, digits, TextOptions::default()) }
    pub fn pin_with(&self, label: &str, code: &mut String, digits: i32, options: TextOptions) -> bool { edit(code, 64, |p, n| unsafe { sys::mg_pin(c(label).as_ptr(), p, n, digits, options.bits()) }) }
    /// A password with a button that shows it, and how good it is. It is never saved.
    pub fn password(&self, label: &str, value: &mut String, hint: &str) -> bool { edit(value, 512, |p, n| unsafe { sys::mg_password(c(label).as_ptr(), p, n, c(hint).as_ptr()) }) }
    /// A time, with hours from 0 to 23.
    pub fn clock(&self, label: &str, hour: &mut i32, minute: &mut i32) -> bool { unsafe { sys::mg_clock(c(label).as_ptr(), hour, minute) != 0 } }
    /// Like [`date`](Self::date), but the month is always open.
    pub fn calendar(&self, label: &str, date: &mut Date) -> bool { unsafe { sys::mg_calendar(c(label).as_ptr(), &mut date.year, &mut date.month, &mut date.day) != 0 } }
    /// `[x, y]` from -1 to 1, up is 1. It goes back to 0 when it is let go. Size 0 is the usual one.
    pub fn joystick(&self, label: &str, at: &mut [f32; 2], size: f32) -> bool {
        let [x, y] = at;
        unsafe { sys::mg_joystick(c(label).as_ptr(), x, y, size) != 0 }
    }
    /// A button that has to be held, for what cannot be undone. True when it was held long enough.
    pub fn hold(&self, label: &str, icon: &str, seconds: f32) -> bool { unsafe { sys::mg_hold(c(label).as_ptr(), c(icon).as_ptr(), seconds, 0) != 0 } }
    /// The same in the accent color.
    pub fn hold_accent(&self, label: &str, icon: &str, seconds: f32) -> bool { unsafe { sys::mg_hold(c(label).as_ptr(), c(icon).as_ptr(), seconds, 1) != 0 } }
    /// A message in a chat.
    pub fn bubble(&self, text: &str, name: &str, time: &str, mine: bool) { unsafe { sys::mg_bubble(c(text).as_ptr(), c(name).as_ptr(), c(time).as_ptr(), mine as c_int) } }
    /// Days, hours, minutes and seconds that are left.
    pub fn countdown(&self, label: &str, seconds: f32) { unsafe { sys::mg_countdown(c(label).as_ptr(), seconds) } }
    /// A line that runs through, in pixels a second. It waits while the mouse is on it.
    pub fn ticker(&self, id: &str, text: &str, speed: f32) { unsafe { sys::mg_ticker(c(id).as_ptr(), c(text).as_ptr(), speed) } }
    /// What happened, one below the other: `"Title | detail | time"`. `current` is the one that is going on.
    pub fn activity(&self, id: &str, items: &[&str], current: Option<usize>) { list(items, |p, n| unsafe { sys::mg_activity(c(id).as_ptr(), p, n, current.map_or(-1, |i| i as c_int)) }) }
    /// A plan to choose. True when its button was clicked.
    pub fn price(&self, label: &str, plan: Plan) -> bool {
        list(plan.items, |p, n| unsafe { sys::mg_price(c(label).as_ptr(), c(plan.price).as_ptr(), c(plan.per).as_ptr(), c(plan.badge).as_ptr(), p, n, c(plan.button).as_ptr()) != 0 })
    }
    /// A QR code for up to 666 bytes. Size 0 is the usual one.
    pub fn qr(&self, label: &str, text: &str, size: f32) { unsafe { sys::mg_qr(c(label).as_ptr(), c(text).as_ptr(), size) } }
    /// Questions that open, with their answers.
    pub fn faq(&self, label: &str, questions: &[(&str, &str)], open: &mut Option<usize>) -> bool {
        let (asked, answers): (Vec<&str>, Vec<&str>) = questions.iter().copied().unzip();
        list(&asked, |q, n| list(&answers, |a, _| maybe(open, |v| unsafe { sys::mg_faq(c(label).as_ptr(), q, a, n, v) })))
    }
    /// A bar that shows what was lost, and beats when little is left.
    pub fn health(&self, label: &str, icon: &str, value: f32, most: f32, style: Health) { unsafe { sys::mg_health(c(label).as_ptr(), c(icon).as_ptr(), value, most, style as c_int) } }
    /// An inventory: icons and how many there are. An empty icon is an empty place. Columns 0 is the usual number.
    pub fn slots(&self, label: &str, items: &[(&str, i32)], columns: i32, selected: &mut Option<usize>) -> bool {
        let (icons, counts): (Vec<&str>, Vec<c_int>) = items.iter().copied().unzip();
        list(&icons, |p, n| maybe(selected, |v| unsafe { sys::mg_slots(c(label).as_ptr(), p, counts.as_ptr(), n, columns, v) }))
    }
    /// Several qualities of one thing. `most` 0 is the largest one.
    pub fn radar(&self, label: &str, parts: &[(&str, f32)], most: f32, height: f32) {
        let (names, values): (Vec<&str>, Vec<f32>) = parts.iter().copied().unzip();
        list(&names, |p, n| unsafe { sys::mg_radar(c(label).as_ptr(), p, values.as_ptr(), n, most, height) })
    }
    /// Vertical sliders side by side. A double click goes to the middle.
    pub fn equalizer(&self, label: &str, names: &[&str], values: &mut [f32], range: RangeInclusive<f32>, height: f32) -> bool {
        let count = names.len().min(values.len());
        list(&names[..count], |p, n| unsafe { sys::mg_equalizer(c(label).as_ptr(), values.as_mut_ptr(), p, n, *range.start(), *range.end(), height) != 0 })
    }
    /// Moving bars for levels from 0 to 1. `None` shows what MeGUI plays right now.
    pub fn levels(&self, label: &str, levels: Option<&[f32]>, height: f32, style: Levels) {
        let (p, n) = levels.map_or((std::ptr::null(), 0), |v| (v.as_ptr(), v.len() as c_int));
        unsafe { sys::mg_levels(c(label).as_ptr(), p, n, height, style as c_int) }
    }

    /// The text in the clipboard.
    pub fn clipboard(&self) -> String { text(unsafe { sys::mg_clipboard_get() }) }
    pub fn set_clipboard(&self, value: &str) { unsafe { sys::mg_clipboard_set(c(value).as_ptr()) } }
    /// In the browser. Only `https://` and `http://`.
    pub fn open_link(&self, address: &str) -> bool { unsafe { sys::mg_open_link(c(address).as_ptr()) != 0 } }
    /// Other sounds for all controls at once, see [`sound_packs`](Self::sound_packs).
    pub fn sound_pack(&self, name: &str) -> bool { unsafe { sys::mg_ui_sound_pack(c(name).as_ptr()) != 0 } }
    pub fn sound_packs(&self) -> Vec<String> { (0..).map(|i| text(unsafe { sys::mg_ui_sound_pack_name(i) })).take_while(|s| !s.is_empty()).collect() }
    /// The sounds that are there without a file, each with its group.
    pub fn sounds(&self) -> Vec<(String, String)> { unsafe { (0..sys::mg_sound_preset_count()).map(|i| (text(sys::mg_sound_preset(i)), text(sys::mg_sound_preset_group(i)))).collect() } }
    /// Music or the sound of a place, over and over. An empty name is silence. The same name again only changes the volume.
    pub fn soundtrack(&self, name: &str, volume: f32) -> bool { unsafe { sys::mg_soundtrack(c(name).as_ptr(), volume) != 0 } }
    pub fn soundtracks(&self) -> Vec<Soundtrack> {
        unsafe { (0..sys::mg_soundtrack_count()).map(|i| Soundtrack { name: text(sys::mg_soundtrack_name(i)), group: text(sys::mg_soundtrack_group(i)), about: text(sys::mg_soundtrack_about(i)) }).collect() }
    }
    /// The theme that is used now, as the text of a theme file.
    pub fn theme_text(&self) -> String { text(unsafe { sys::mg_theme_text() }) }
    /// Adds the text of a theme file to the themes.
    pub fn parse_theme(&self, name: &str, source: &str) -> bool { unsafe { sys::mg_theme_parse(c(name).as_ptr(), c(source).as_ptr()) != 0 } }
}

/// How good a password is: 0 is empty, 1 is easy to guess, 4 is very good.
pub fn password_strength(password: &str) -> i32 { unsafe { sys::mg_password_strength(c(password).as_ptr()) } }

/// The forms and blocks that are built in.
pub fn presets() -> Vec<Preset> {
    unsafe {
        (0..sys::mg_preset_count()).map(|i| {
            let name = sys::mg_preset_name(i);
            Preset { name: text(name), group: text(sys::mg_preset_group(name)), about: text(sys::mg_preset_about(name)), whole: sys::mg_preset_whole(name) != 0 }
        }).collect()
    }
}
/// A form or block that is built in, see [`presets`].
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Preset { pub name: String, pub group: String, pub about: String, /// A whole form, or a block to put into one.
    pub whole: bool }
impl Preset {
    /// Its form, for [`Form::parse`] or [`Form::insert`].
    pub fn source(&self) -> String { text(unsafe { sys::mg_preset_text(c(&self.name).as_ptr()) }) }
}

/// A user interface from a file. Draw it in the designer, then ask for its controls by name.
///
/// ```no_run
/// let form = megui::Form::load("login.megui")?;
/// form.run(|_ui| {
///     if form.event("ok") { println!("Hello {}", form.text("user")); }
/// })?;
/// # Ok::<(), megui::Error>(())
/// ```
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Form { name: String, _one_thread: PhantomData<*const ()> }
/// What [`Form::set`] accepts: `bool`, `i32`, `f32` and text.
pub trait FormValue {
    #[doc(hidden)]
    fn put(self, form: &CStr, control: &CStr) -> bool;
}
impl FormValue for f32 { fn put(self, form: &CStr, control: &CStr) -> bool { unsafe { sys::mg_form_set_number(form.as_ptr(), control.as_ptr(), 0, self) != 0 } } }
impl FormValue for i32 { fn put(self, form: &CStr, control: &CStr) -> bool { (self as f32).put(form, control) } }
impl FormValue for bool { fn put(self, form: &CStr, control: &CStr) -> bool { (self as i32).put(form, control) } }
impl FormValue for &str { fn put(self, form: &CStr, control: &CStr) -> bool { unsafe { sys::mg_form_set_text(form.as_ptr(), control.as_ptr(), c(self).as_ptr()) != 0 } } }
impl FormValue for &String { fn put(self, form: &CStr, control: &CStr) -> bool { self.as_str().put(form, control) } }
impl Form {
    fn new(name: &str, ok: c_int) -> Result<Self, Error> {
        if ok == 0 { Err(Error(text(unsafe { sys::mg_error() }))) } else { Ok(Self { name: name.into(), _one_thread: PhantomData }) }
    }
    /// Reads a file made with the designer. The path is also the name of the form.
    pub fn load(file: impl AsRef<Path>) -> Result<Self, Error> {
        let name = file.as_ref().to_string_lossy();
        let p = c(&name);
        Self::new(&name, unsafe { sys::mg_form_load(p.as_ptr(), p.as_ptr()) })
    }
    /// Reads the text of such a file, for example from `include_str!`.
    pub fn parse(name: &str, source: &str) -> Result<Self, Error> { Self::new(name, unsafe { sys::mg_form_parse(c(name).as_ptr(), c(source).as_ptr()) }) }
    fn id(&self) -> CString { c(&self.name) }
    /// Opens the app window for the form and calls `frame` until it is closed.
    /// Saving the file in the designer changes the running program at once.
    #[cfg(feature = "app")]
    pub fn run(&self, mut frame: impl FnMut(&Ui)) -> Result<(), Error> {
        let (width, height) = self.size();
        run(&self.title(), width as i32, height as i32, |ui| { self.live(); self.window(ui); frame(ui); })
    }
    /// The form as a window that fills the app. Returns how many controls reported something.
    pub fn window(&self, _ui: &Ui) -> i32 { unsafe { sys::mg_form_window(self.id().as_ptr(), sys::MG_WINDOW_FILL as u32) } }
    /// The form in a window that floats inside the app.
    pub fn floating_window(&self, _ui: &Ui) -> i32 { unsafe { sys::mg_form_window(self.id().as_ptr(), 0) } }
    /// The form inside the current window.
    pub fn show(&self, _ui: &Ui) -> i32 { unsafe { sys::mg_form_show(self.id().as_ptr()) } }
    /// Takes over changes of the file. Call it every frame; [`run`](Self::run) does.
    pub fn live(&self) -> bool { unsafe { sys::mg_form_live(self.id().as_ptr()) != 0 } }
    /// The size of its window.
    pub fn size(&self) -> (f32, f32) {
        let (mut w, mut h) = (0.0, 0.0);
        unsafe { sys::mg_form_size(self.id().as_ptr(), &mut w, &mut h) };
        (w, h)
    }
    pub fn title(&self) -> String { text(unsafe { sys::mg_form_title(self.id().as_ptr()) }) }
    /// The names of all its controls.
    pub fn controls(&self) -> Vec<String> { (0..).map(|i| text(unsafe { sys::mg_form_control(self.id().as_ptr(), i) })).take_while(|s| !s.is_empty()).collect() }
    /// What an event of the control is about: click, switch, number, range, choice, choices, text, date, color, or "" when it has none.
    pub fn gives(&self, control: &str) -> String { text(unsafe { sys::mg_form_gives(self.id().as_ptr(), c(control).as_ptr()) }) }
    /// Whether the control was clicked, or changed by the user, in this frame.
    pub fn event(&self, control: &str) -> bool { unsafe { sys::mg_form_event(self.id().as_ptr(), c(control).as_ptr()) != 0 } }
    /// The names of all controls with an event in this frame.
    pub fn events(&self) -> Vec<String> { (0..).map(|i| text(unsafe { sys::mg_form_event_name(self.id().as_ptr(), i) })).take_while(|s| !s.is_empty()).collect() }
    pub fn on(&self, control: &str) -> bool { self.number(control) != 0.0 }
    /// Choices count from 0.
    pub fn number(&self, control: &str) -> f32 { self.number_at(control, 0) }
    /// One number of a range (0 and 1), a date (0 to 2) or a color (0 to 3).
    pub fn number_at(&self, control: &str, part: i32) -> f32 { unsafe { sys::mg_form_number(self.id().as_ptr(), c(control).as_ptr(), part) } }
    /// What is typed or chosen, or the label of the control.
    pub fn text(&self, control: &str) -> String { text(unsafe { sys::mg_form_text(self.id().as_ptr(), c(control).as_ptr()) }) }
    /// False when there is no such control, or no such choice.
    pub fn set(&self, control: &str, value: impl FormValue) -> bool { value.put(&self.id(), &c(control)) }
    pub fn set_number_at(&self, control: &str, part: i32, value: f32) -> bool { unsafe { sys::mg_form_set_number(self.id().as_ptr(), c(control).as_ptr(), part, value) != 0 } }
    /// A property as it is in the file: `text`, `items`, `enabled`, `max` ...
    pub fn property(&self, control: &str, property: &str) -> String { text(unsafe { sys::mg_form_get(self.id().as_ptr(), c(control).as_ptr(), c(property).as_ptr()) }) }
    pub fn set_property(&self, control: &str, property: &str, value: &str) -> bool { unsafe { sys::mg_form_set(self.id().as_ptr(), c(control).as_ptr(), c(property).as_ptr(), c(value).as_ptr()) != 0 } }
    pub fn enable(&self, control: &str, on: bool) -> bool { self.set_property(control, "enabled", if on { "true" } else { "false" }) }
    pub fn show_control(&self, control: &str, on: bool) -> bool { self.set_property(control, "visible", if on { "true" } else { "false" }) }
    /// Where the control was drawn: x, y, width and height. `None` when it is not visible.
    pub fn rect(&self, control: &str) -> Option<[f32; 4]> {
        let mut r = [0.0; 4];
        (unsafe { sys::mg_form_rect(self.id().as_ptr(), c(control).as_ptr(), r.as_mut_ptr()) } != 0).then_some(r)
    }
    /// The lines of a list, drop-down, table or chart. In a table the cells are separated by `|`, and the first line is the header.
    pub fn items(&self, control: &str, lines: &[&str]) -> bool { self.set_property(control, "items", &lines.join("\n")) }
    /// Text from outside as one line or cell: without line breaks, `|` and `##`, which mean something there.
    pub fn line(text: &str) -> String { text.replace("\r\n", " ").replace(['\n', '\r'], " ").replace('|', "/").replace("##", "# #") }
    /// Puts the controls of another form or of a preset into this one, inside of the card or tabs `into`, `""` for the form itself. Returns how many.
    pub fn insert(&self, source: &str, into: &str, x: f32, y: f32) -> i32 { unsafe { sys::mg_form_insert(self.id().as_ptr(), c(source).as_ptr(), c(into).as_ptr(), x, y) } }
    /// The names of the animations made in MeGUI Hub.
    pub fn animations(&self) -> Vec<String> { (0..).map(|i| text(unsafe { sys::mg_form_animation(self.id().as_ptr(), i) })).take_while(|s| !s.is_empty()).collect() }
    /// Plays an animation from its start. False when there is none with this name.
    pub fn play(&self, animation: &str) -> bool { unsafe { sys::mg_form_play(self.id().as_ptr(), c(animation).as_ptr()) != 0 } }
    /// Plays it backwards, from where it is.
    pub fn play_back(&self, animation: &str) -> bool { unsafe { sys::mg_form_play_back(self.id().as_ptr(), c(animation).as_ptr()) != 0 } }
    /// Everything goes back to how it was. `""` stops all.
    pub fn stop(&self, animation: &str) -> bool { unsafe { sys::mg_form_stop(self.id().as_ptr(), c(animation).as_ptr()) != 0 } }
    /// The animation stands still at that time.
    pub fn seek(&self, animation: &str, seconds: f32) -> bool { unsafe { sys::mg_form_seek(self.id().as_ptr(), c(animation).as_ptr(), seconds) != 0 } }
    /// `""` asks for any.
    pub fn is_playing(&self, animation: &str) -> bool { unsafe { sys::mg_form_playing(self.id().as_ptr(), c(animation).as_ptr()) != 0 } }
    /// The page that is shown, when the file is a project with pages. A control of a page is called `page/control`.
    pub fn page(&self) -> String { text(unsafe { sys::mg_project_now(self.id().as_ptr()) }) }
    pub fn pages(&self) -> Vec<String> { unsafe { (0..sys::mg_project_page_count(self.id().as_ptr())).map(|i| text(sys::mg_project_page(self.id().as_ptr(), i))).collect() } }
    /// Shows a page. Controls with the property `goes` do this by themselves.
    pub fn go(&self, page: &str) -> bool { unsafe { sys::mg_project_go(self.id().as_ptr(), c(page).as_ptr()) != 0 } }
    pub fn back(&self) -> bool { unsafe { sys::mg_project_back(self.id().as_ptr()) != 0 } }
    pub fn save(&self, file: impl AsRef<Path>) -> bool { unsafe { sys::mg_form_save(self.id().as_ptr(), path(file.as_ref()).as_ptr()) != 0 } }
    /// The text of the file.
    pub fn source(&self) -> String { text(unsafe { sys::mg_form_source(self.id().as_ptr()) }) }
    /// How much one sees of the whole form, from 0 to 1. Controls have the property `opacity`, from 0 to 100.
    pub fn set_opacity(&self, opacity: f32) -> bool { self.set_property("", "opacity", &format!("{:.0}", opacity * 100.0)) }
    /// Lets up to 3 others (4 with MeGUI Pro) work on this form. Returns the invitation for them. Everything is encrypted with the code in the invitation.
    /// Port 0 is automatic. `this_computer`: only programs on this computer can join.
    pub fn host(&self, your_name: &str, port: u16, this_computer: bool) -> Result<String, Error> {
        let flags = if this_computer { sys::MG_COLLAB_THIS_COMPUTER as u32 } else { 0 };
        if unsafe { sys::mg_collab_host(self.id().as_ptr(), c(your_name).as_ptr(), port as c_int, flags) } == 0 { return Err(Error(text(unsafe { sys::mg_error() }))); }
        Ok(text(unsafe { sys::mg_collab_invitation(self.id().as_ptr()) }))
    }
    /// Replaces this form by the one of the host as soon as it is connected, see [`sharing`](Self::sharing).
    pub fn join(&self, invitation: &str, your_name: &str) -> Result<(), Error> {
        if unsafe { sys::mg_collab_join(self.id().as_ptr(), c(invitation).as_ptr(), c(your_name).as_ptr()) } == 0 { Err(Error(text(unsafe { sys::mg_error() }))) } else { Ok(()) }
    }
    /// When the host leaves it ends for everybody. All keep the form.
    pub fn leave(&self) { unsafe { sys::mg_collab_leave(self.id().as_ptr()) } }
    pub fn sharing(&self) -> Sharing { match unsafe { sys::mg_collab_state(self.id().as_ptr()) } { sys::MG_COLLAB_CONNECTING => Sharing::Connecting, sys::MG_COLLAB_HOSTING => Sharing::Hosting, sys::MG_COLLAB_JOINED => Sharing::Joined, _ => Sharing::Off } }
    /// Why sharing ended or did not work.
    pub fn sharing_message(&self) -> String { text(unsafe { sys::mg_collab_message(self.id().as_ptr()) }) }
    /// The name of everybody in the form, you too, and what they are editing.
    pub fn members(&self) -> Vec<(String, String)> {
        unsafe { (0..sys::mg_collab_count(self.id().as_ptr())).map(|i| (text(sys::mg_collab_member(self.id().as_ptr(), i)), text(sys::mg_collab_doing(self.id().as_ptr(), i)))).collect() }
    }
    /// The designer for this form, as a window that fills the app. True when the user saved.
    pub fn designer(&self, _ui: &Ui) -> bool { unsafe { sys::mg_designer(self.id().as_ptr(), sys::MG_WINDOW_FILL as u32) != 0 } }
}
