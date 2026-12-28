using System.Collections.Generic;
using MeGUI;
using UnityEngine;
using UnityEngine.Rendering;
#if ENABLE_INPUT_SYSTEM && !ENABLE_LEGACY_INPUT_MANAGER
using UnityEngine.InputSystem;
#endif

/// <summary>
/// A small game out of the prefabs of MeGUI: walk with WASD, collect the crystals, bring them to Mara. I is the bag, Escape the menu, F1 the console.
/// Open the scene "Small game" and press Play. This script only makes the world and connects the parts.
/// </summary>
public class SmallGame : MonoBehaviour
{
    public MeGUIHud hud;
    public MeGUIInventory bag;
    public MeGUIDialogue talk;
    public MeGUIItem crystal, apple;
    public MeGUIConversation hello, thanks;
    [Min(1)] public int wanted = 5;

    Transform _player, _mara;
    readonly List<Transform> _crystals = new List<Transform>();
    bool _asked, _done;
    float _next;

    void Start()
    {
        Make(PrimitiveType.Plane, "Ground", Vector3.zero, new Vector3(4, 1, 4), new Color(.2f, .28f, .24f));
        _player = Make(PrimitiveType.Capsule, "Player", new Vector3(0, 1, -6), Vector3.one, new Color(.35f, .6f, 1)).transform;
        _mara = Make(PrimitiveType.Capsule, "Mara", new Vector3(0, 1, 4), Vector3.one, new Color(1, .6f, .3f)).transform;
        for (int i = 0; i < wanted + 3; i++)
        {
            float a = i * 2.4f, far = 5 + i * 1.3f;
            _crystals.Add(Make(PrimitiveType.Cube, "Crystal", new Vector3(Mathf.Cos(a) * far, .8f, Mathf.Sin(a) * far), Vector3.one * .6f, new Color(.7f, .4f, 1)).transform);
        }
        hud.goal = "Talk to Mara (E)";
        bag.used.AddListener(item => { if (item == apple) { hud.Set("Health", hud.Find("Health").value + 25); Ui.Notify(Level.Success, "Tasty", "+25 health"); } });
        talk.ended.AddListener(Ended);
        MeGUIConsole.Command("crystals", "Gives crystals: crystals 5", w => { bag.Add(crystal, w.Length > 0 && int.TryParse(w[0], out int n) ? n : 1); });
    }
    void OnDestroy() => MeGUIConsole.Forget("crystals");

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
    static Vector2 Walk()
    {
#if ENABLE_LEGACY_INPUT_MANAGER
        return new Vector2(Input.GetAxisRaw("Horizontal"), Input.GetAxisRaw("Vertical"));
#elif ENABLE_INPUT_SYSTEM
        Keyboard k = Keyboard.current;
        return k == null ? Vector2.zero : new Vector2(k.dKey.ReadValue() - k.aKey.ReadValue(), k.wKey.ReadValue() - k.sKey.ReadValue());
#else
        return Vector2.zero;
#endif
    }
    static bool Press()
    {
#if ENABLE_LEGACY_INPUT_MANAGER
        return Input.GetKeyDown(KeyCode.E);
#elif ENABLE_INPUT_SYSTEM
        return Keyboard.current != null && Keyboard.current.eKey.wasPressedThisFrame;
#else
        return false;
#endif
    }

    void Update()
    {
        if (Camera.main != null) { Camera.main.transform.position = Vector3.Lerp(Camera.main.transform.position, _player.position + new Vector3(0, 9, -9), 1 - Mathf.Exp(-6 * Time.unscaledDeltaTime)); Camera.main.transform.rotation = Quaternion.Euler(42, 0, 0); }
        if (MeGUIGameMenu.Open || talk.Playing || MeGUIScreen.WantsKeyboard || Time.timeScale == 0) return;
        Vector2 way = Vector2.ClampMagnitude(Walk(), 1);
        Vector3 to = _player.position + new Vector3(way.x, 0, way.y) * (6 * Time.deltaTime);
        _player.position = new Vector3(Mathf.Clamp(to.x, -19, 19), 1, Mathf.Clamp(to.z, -19, 19));
        MeGUIHud.Bar energy = hud.Find("Energy");
        energy.value = Mathf.Clamp(energy.value + (way.sqrMagnitude > 0 ? -4 : 12) * Time.deltaTime, 0, energy.most);

        foreach (Transform c in _crystals.ToArray())
        {
            c.Rotate(20 * Time.deltaTime, 60 * Time.deltaTime, 0);
            if (Vector3.Distance(c.position, _player.position) > 1.2f) continue;
            if (bag.Add(crystal) > 0) { if (Time.time > _next) { _next = Time.time + 3; Ui.Notify(Level.Warning, "Your bag is full"); } continue; }
            _crystals.Remove(c); Destroy(c.gameObject);
            hud.AddPoints(100); Ui.Sound("coin", .6f); Goal();
        }
        if (Press() && Vector3.Distance(_mara.position, _player.position) < 3) talk.Play(_asked && !_done && bag.Count(crystal) >= wanted ? thanks : hello);
    }
    void Goal() => hud.goal = _done ? "" : !_asked ? "Talk to Mara (E)" : bag.Count(crystal) >= wanted ? "Bring the crystals to Mara" : $"Crystals: {bag.Count(crystal)} of {wanted}";
    void Ended()
    {
        if (!_asked) _asked = true;
        else if (!_done && talk.conversation == thanks && bag.Remove(crystal, wanted)) { _done = true; hud.AddPoints(1000); bag.Add(apple, 3); Ui.Burst("confetti"); Ui.Notify(Level.Success, "Done!", "Mara gave you 3 apples. Open the bag with I."); }
        Goal();
    }
}
