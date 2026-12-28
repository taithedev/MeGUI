using MeGUI;
using UnityEngine;
using UnityEngine.Rendering;
#if ENABLE_INPUT_SYSTEM && !ENABLE_LEGACY_INPUT_MANAGER
using UnityEngine.InputSystem;
#endif

/// <summary>
/// Interfaces in the world: a bent desk made in code, a door with a code (it is 1234), a shop that floats in the air, names over heads, and a cube with a clock on every side.
/// Walk with WASD, look with the right mouse button, click with the left one. Tab holds the mouse in the middle, as shooters do.
/// </summary>
public class World : MonoBehaviour
{
    public MeGUIView door, shop;
    public MeGUITag nameTag;
    [HideInInspector] public Light lamp;
    [HideInInspector] public Transform gate;
    [HideInInspector] public MeGUITag[] people;
    [HideInInspector] public LightDesk desk;
    float _turn, _tilt = 4;
    bool _open;

    void Start()
    {
        Make(PrimitiveType.Plane, "Ground", Vector3.zero, new Vector3(3, 1, 3), new Color(.16f, .19f, .24f));
        Make(PrimitiveType.Cube, "Wall", new Vector3(-3.1f, 1.5f, 6), new Vector3(3.8f, 3, .2f), new Color(.3f, .33f, .4f));
        Make(PrimitiveType.Cube, "Wall", new Vector3(3.1f, 1.5f, 6), new Vector3(3.8f, 3, .2f), new Color(.3f, .33f, .4f));
        gate = Make(PrimitiveType.Cube, "Door", new Vector3(0, 1.5f, 6.05f), new Vector3(2.4f, 3, .1f), new Color(.75f, .5f, .25f)).transform;
        lamp = new GameObject("Lamp").AddComponent<Light>();
        lamp.transform.position = new Vector3(0, 4, 3); lamp.type = LightType.Point; lamp.range = 14; lamp.intensity = 3;

        // A form made with MeGUI Creator, on a panel beside the door
        door.Used += (form, control) => { if (control == "open") Try(form); };
        shop.Used += (form, control) => { if (control == "buy") form.Set("text", $"You have bought {form.Number("count"):0} x {form.Text("what")}."); };

        // A panel made in code: the desk with its sides towards you
        var o = new GameObject("Desk");
        o.SetActive(false); // until everything is set
        o.transform.position = new Vector3(0, .98f, .2f); o.transform.rotation = Quaternion.Euler(25, 0, 0);
        var panel = o.AddComponent<MeGUIPanel>();
        panel.size = new Vector2(1.9f, .56f); panel.bend = 80; panel.pixelsPerMeter = 460;
        desk = o.AddComponent<LightDesk>(); desk.lamp = lamp;
        o.SetActive(true);

        // Names over heads. The prefab becomes a child of what it belongs to
        string[] names = { "Mara", "Tom", "Wolf" }, icons = { "star", "user", "zap" };
        Vector3[] places = { new Vector3(-3.7f, .8f, 2.4f), new Vector3(-1.9f, .8f, 4.6f), new Vector3(3.3f, .8f, 4.2f) };
        people = new MeGUITag[names.Length];
        for (int i = 0; i < names.Length; i++)
        {
            Transform body = Make(PrimitiveType.Capsule, names[i], places[i], Vector3.one * .8f, Color.HSVToRGB(i * .3f + .05f, .6f, .9f)).transform;
            MeGUITag tag = people[i] = Instantiate(nameTag, body);
            tag.transform.localPosition = new Vector3(0, 1.6f, 0);
            tag.title = names[i]; tag.icon = icons[i]; tag.line = i == 0 ? "Shop" : ""; tag.bar = i > 0; tag.value = 100 - i * 35;
            if (i == 2) tag.color = new Color(1, .5f, .45f);
        }

        // On any mesh: the picture is where its texture would be
        GameObject cube = Make(PrimitiveType.Cube, "Clock", new Vector3(2.6f, 1.1f, 1.5f), Vector3.one * .9f, Color.white);
        cube.transform.rotation = Quaternion.Euler(0, 180, 0); cube.SetActive(false); // one side of the cube of Unity has its texture upside down
        MeGUISurface surface = cube.AddComponent<MeGUISurface>(); surface.width = surface.height = 512;
        surface.timesPerSecond = 10; // nobody sees the difference, and it is less work
        cube.AddComponent<Clock>();
        cube.SetActive(true);
    }
    void Try(Form form)
    {
        _open = form.Text("code") == "1234";
        form.Set("text", _open ? "Welcome!" : "That is not the code. Try 1234.");
        Ui.Sound(_open ? "success" : "error", .5f);
    }

    static GameObject Make(PrimitiveType kind, string name, Vector3 at, Vector3 size, Color color)
    {
        GameObject o = GameObject.CreatePrimitive(kind);
        o.name = name; o.transform.position = at; o.transform.localScale = size;
        Renderer r = o.GetComponent<Renderer>();
        if (GraphicsSettings.currentRenderPipeline != null)
        {
            Material usual = GraphicsSettings.currentRenderPipeline.defaultMaterial; // a built game has none
            Shader lit = Shader.Find("Universal Render Pipeline/Lit");
            r.sharedMaterial = usual != null ? usual : new Material(lit != null ? lit : Shader.Find("Sprites/Default"));
        }
        r.material.color = color;
        return o;
    }

    void Update()
    {
        gate.position = Vector3.MoveTowards(gate.position, new Vector3(_open ? 2.3f : 0, 1.5f, 6.05f), 2 * Time.deltaTime);
        for (int i = 0; i < people.Length; i++) { Transform b = people[i].transform.parent; b.position = new Vector3(b.position.x, .8f + .08f * Mathf.Abs(Mathf.Sin(Time.time * 3 + i)), b.position.z); }

        Camera eye = Camera.main;
        if (eye == null || MeGUIScreen.WantsKeyboard) return; // somebody types in a text box
        Read(out Vector2 walk, out Vector2 look, out bool turn, out bool hold);
        if (hold) Cursor.lockState = Cursor.lockState == CursorLockMode.Locked ? CursorLockMode.None : CursorLockMode.Locked;
        if (turn || Cursor.lockState == CursorLockMode.Locked) { _turn += look.x; _tilt = Mathf.Clamp(_tilt - look.y, -80, 80); }
        eye.transform.rotation = Quaternion.Euler(_tilt, _turn, 0);
        Vector3 step = Quaternion.Euler(0, _turn, 0) * new Vector3(walk.x, 0, walk.y) * (3 * Time.deltaTime);
        eye.transform.position = new Vector3(Mathf.Clamp(eye.transform.position.x + step.x, -9, 9), 1.6f, Mathf.Clamp(eye.transform.position.z + step.z, -9, 9));
    }
    static void Read(out Vector2 walk, out Vector2 look, out bool turn, out bool hold)
    {
        walk = look = Vector2.zero; turn = hold = false;
#if ENABLE_LEGACY_INPUT_MANAGER
        walk = Vector2.ClampMagnitude(new Vector2(Input.GetAxisRaw("Horizontal"), Input.GetAxisRaw("Vertical")), 1);
        look = new Vector2(Input.GetAxisRaw("Mouse X"), Input.GetAxisRaw("Mouse Y")) * 2;
        turn = Input.GetMouseButton(1); hold = Input.GetKeyDown(KeyCode.Tab);
#elif ENABLE_INPUT_SYSTEM
        Keyboard k = Keyboard.current; Mouse m = Mouse.current;
        if (k != null) { walk = Vector2.ClampMagnitude(new Vector2(k.dKey.ReadValue() - k.aKey.ReadValue(), k.wKey.ReadValue() - k.sKey.ReadValue()), 1); hold = k.tabKey.wasPressedThisFrame; }
        if (m != null) { look = m.delta.ReadValue() * .1f; turn = m.rightButton.isPressed; }
#endif
    }

    /// <summary>Everything of MeGUI works on a panel. This one is the light of the room.</summary>
    public class LightDesk : MeGUIBehaviour
    {
        public Light lamp;
        public float power = 3;
        public bool on = true;
        Color _color = new Color(1, .85f, .7f);
        protected override void OnUI()
        {
            using var window = Ui.Window("Light", 0, 0, WindowFlags.Fill | WindowFlags.NoControls);
            Ui.Heading("Light of the room");
            using (Ui.Row(3))
            {
                Ui.Toggle("On", ref on);
                Ui.Slider("Power", ref power, 0, 8);
                Ui.Color("Color", ref _color);
            }
            using (Ui.Row(3))
            {
                if (Ui.Button("Evening")) { on = true; power = 2; _color = new Color(1, .6f, .35f); }
                if (Ui.Button("Day")) { on = true; power = 5; _color = new Color(.9f, .95f, 1); }
                if (Ui.Button("Party")) { on = true; power = 6; _color = Color.HSVToRGB(Random.value, .8f, 1); }
            }
            Ui.Progress("Used", on ? power / 8 : 0);
            lamp.enabled = on; lamp.intensity = power; lamp.color = _color;
        }
    }
    public class Clock : MeGUIBehaviour
    {
        protected override void OnUI()
        {
            Ui.Background("aurora");
            string now = System.DateTime.Now.ToString("HH:mm:ss");
            float w = Native.mg_text_width(now, 72, 1);
            Native.mg_draw_text((MeGUIScreen.Size.x - w) / 2, MeGUIScreen.Size.y / 2 - 45, 72, 1, 0xFFFFFFFF, now);
        }
    }
}
