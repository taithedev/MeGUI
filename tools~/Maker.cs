// Makes the prefabs, the theme assets and the scene of the sample "Small game". Copy it into Assets/Editor of an empty project that has the package from a folder on the disk
// and Samples~/SmallGame copied to Assets/SmallGame, then: Unity -batchmode -projectPath <project> -executeMethod Maker.Make -quit
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using MeGUI;
using UnityEditor;
using UnityEditor.Events;
using UnityEditor.SceneManagement;
using UnityEngine;

public static class Maker
{
    const string Home = "Packages/com.taithedev.megui/", Game = "Assets/SmallGame/";
    static string Disk => UnityEditor.PackageManager.PackageInfo.FindForAssembly(typeof(MeGUILook).Assembly).resolvedPath + "/";

    public static void Make()
    {
        Assembly editor = System.AppDomain.CurrentDomain.GetAssemblies().First(a => a.GetName().Name == "MeGUI.Editor");
        System.Type window = editor.GetType("MeGUI.MeGUIAssets"), kind = editor.GetType("MeGUI.MeGUIAssets+Kind");
        var themes = Ui.Themes.ToList();
        var made = (List<string>)window.GetMethod("AddAll", BindingFlags.NonPublic | BindingFlags.Static).Invoke(null, new[] { System.Enum.Parse(kind, "Themes"), themes });
        if (made == null || made.Count != themes.Count) throw new System.Exception("themes: " + (made == null ? "busy" : made.Count.ToString()));
        foreach (string m in made) File.Copy(m, Disk + "Themes/" + Path.GetFileName(m), true);

        Prefab("Look", o => { var l = o.AddComponent<MeGUILook>(); l.builtInTheme = "midnight"; });
        Prefab("Main menu", o => { var m = o.AddComponent<MeGUIGameMenu>(); m.file = AssetDatabase.LoadAssetAtPath<MeGUIForm>(Home + "Prefabs/Main menu.megui"); m.title = "My game"; });
        Prefab("HUD", o => { var h = o.AddComponent<MeGUIHud>(); h.slots = new List<MeGUIHud.Slot> { new MeGUIHud.Slot { icon = "sword" }, new MeGUIHud.Slot { icon = "heart", count = 3 }, new MeGUIHud.Slot { icon = "key" }, new MeGUIHud.Slot(), new MeGUIHud.Slot() }; });
        Prefab("Inventory", o => o.AddComponent<MeGUIInventory>());
        Prefab("Dialogue", o => o.AddComponent<MeGUIDialogue>());
        Prefab("Console", o => o.AddComponent<MeGUIConsole>());
        Prefab("Loading screen", o => o.AddComponent<MeGUILoading>());
        Prefab("Terminal", o =>
        {
            o.AddComponent<MeshFilter>().sharedMesh = Resources.GetBuiltinResource<Mesh>("Quad.fbx");
            o.AddComponent<MeshRenderer>().sharedMaterial = AssetDatabase.GetBuiltinExtraResource<Material>("Default-Material.mat");
            o.transform.localScale = new Vector3(1.6f, 1, 1);
            var s = o.AddComponent<MeGUISurface>(); s.width = 640; s.height = 400;
            var v = o.AddComponent<MeGUIView>(); v.file = AssetDatabase.LoadAssetAtPath<MeGUIForm>(Home + "Prefabs/Door code.megui");
            o.AddComponent<MeGUIEvents>().entries.Add(new MeGUIEvents.Entry { control = "open" });
        });
        AssetDatabase.Refresh();

        var crystal = Asset<MeGUIItem>("Crystal", i => { i.about = "It hums when you hold it. Mara collects them."; i.icon = "gem"; i.use = ""; });
        var apple = Asset<MeGUIItem>("Apple", i => { i.about = "Gives 25 health."; i.icon = "apple"; i.use = "Eat"; });
        var hello = Asset<MeGUIConversation>("Hello", c => c.lines = new List<MeGUIConversation.Line>
        {
            Line("", "Mara", "Hello! You look like somebody who likes to walk."),
            new MeGUIConversation.Line { speaker = "Mara", text = "There are crystals all over this place. Could you bring me five of them?", answers = new List<MeGUIConversation.Answer> { new MeGUIConversation.Answer { text = "Of course.", next = "yes" }, new MeGUIConversation.Answer { text = "What are they for?", next = "why" } } },
            Line("why", "Mara", "They are the only light we have at night."),
            Line("yes", "Mara", "Thank you! Come back when you have them.", true),
        });
        var thanks = Asset<MeGUIConversation>("Thanks", c => c.lines = new List<MeGUIConversation.Line> { Line("", "Mara", "Five crystals! You have no idea how much this helps."), Line("", "Mara", "Take these apples. They are the best ones I have.", true) });

        var scene = EditorSceneManager.NewScene(NewSceneSetup.DefaultGameObjects, NewSceneMode.Single);
        GameObject look = Put("Look"), hud = Put("HUD"), bag = Put("Inventory"), talk = Put("Dialogue"), menu = Put("Main menu"); Put("Console");
        look.GetComponent<MeGUILook>().builtInTheme = "midnight";
        talk.GetComponent<MeGUIDialogue>().playAtStart = false;
        menu.GetComponent<MeGUIGameMenu>().title = "Small game"; menu.GetComponent<MeGUIGameMenu>().gameMusic = "adventure";
        hud.GetComponent<MeGUIHud>().slots.Clear();
        bag.GetComponent<MeGUIInventory>().items = new List<MeGUIInventory.Place> { new MeGUIInventory.Place { item = apple, count = 2 } };
        var game = new GameObject("Small game").AddComponent<SmallGame>();
        game.hud = hud.GetComponent<MeGUIHud>(); game.bag = bag.GetComponent<MeGUIInventory>(); game.talk = talk.GetComponent<MeGUIDialogue>();
        game.crystal = crystal; game.apple = apple; game.hello = hello; game.thanks = thanks;
        EditorSceneManager.SaveScene(scene, Game + "Small game.unity");
        AssetDatabase.SaveAssets();
        Debug.Log("MAKER DONE");
    }
    // The prefabs for the world, and the scene of the sample "World" (Samples~/World copied to Assets/World): -executeMethod Maker.MakeWorld
    public static void MakeWorld()
    {
        MeGUIForm Form(string name) => AssetDatabase.LoadAssetAtPath<MeGUIForm>(Home + "Prefabs/" + name + ".megui");
        void Panel(string name, Vector2 size, float pixels, System.Action<GameObject, MeGUIPanel, MeGUISurface> more) => Prefab(name, o =>
        {
            var p = o.AddComponent<MeGUIPanel>(); p.size = size; p.pixelsPerMeter = pixels;
            more(o, p, o.GetComponent<MeGUISurface>());
        });
        void Show(GameObject o, string form) { o.AddComponent<MeGUIView>().file = Form(form); o.AddComponent<MeGUIEvents>(); }
        Panel("3D panel", new Vector2(1.2f, .8f), 420, (o, p, s) => Show(o, "Door code"));
        Panel("3D curved panel", new Vector2(1.8f, .9f), 400, (o, p, s) => { p.bend = 70; Show(o, "Shop"); });
        Panel("3D window in the air", new Vector2(1.2f, 1), 440, (o, p, s) => { s.transparent = true; p.facing = MeGUIPanel.Facing.Upright; p.hiddenBeyond = 12; Show(o, "Shop"); });
        Panel("3D name tag", new Vector2(1.6f, .5f), 240, (o, p, s) => { s.transparent = true; s.reach = 0; s.timesPerSecond = 30; p.facing = MeGUIPanel.Facing.Camera; p.hiddenBeyond = 25; p.growsBeyond = 7; o.AddComponent<MeGUITag>(); });
        AssetDatabase.Refresh();

        var scene = EditorSceneManager.NewScene(NewSceneSetup.DefaultGameObjects, NewSceneMode.Single);
        Camera.main.transform.position = new Vector3(0, 1.6f, -1.5f); Camera.main.transform.rotation = Quaternion.Euler(4, 0, 0);
        Object.FindObjectOfType<Light>().intensity = .5f;
        Put("Look").GetComponent<MeGUILook>().builtInTheme = "midnight";
        var hud = Put("HUD").GetComponent<MeGUIHud>(); hud.slots.Clear(); hud.goal = "Open the door"; hud.pointsName = ""; hud.crosshair = true;
        GameObject door = Put("3D panel"), shop = Put("3D window in the air");
        door.transform.position = new Vector3(2.1f, 1.6f, 5.88f); shop.transform.position = new Vector3(-2.2f, 1.6f, 1.6f);
        var world = new GameObject("World").AddComponent<World>();
        world.door = door.GetComponent<MeGUIView>(); world.shop = shop.GetComponent<MeGUIView>();
        world.nameTag = AssetDatabase.LoadAssetAtPath<GameObject>(Home + "Prefabs/3D name tag.prefab").GetComponent<MeGUITag>();
        EditorSceneManager.SaveScene(scene, "Assets/World/World.unity");
        AssetDatabase.SaveAssets();
        Debug.Log("MAKER DONE");
    }
    static MeGUIConversation.Line Line(string name, string who, string text, bool end = false) => new MeGUIConversation.Line { name = name, speaker = who, text = text, end = end };
    static GameObject Put(string prefab) => (GameObject)PrefabUtility.InstantiatePrefab(AssetDatabase.LoadAssetAtPath<GameObject>(Home + "Prefabs/" + prefab + ".prefab"));
    static T Asset<T>(string name, System.Action<T> fill) where T : ScriptableObject { var a = ScriptableObject.CreateInstance<T>(); fill(a); AssetDatabase.CreateAsset(a, Game + name + ".asset"); return a; }
    static void Prefab(string name, System.Action<GameObject> fill)
    {
        var o = new GameObject(name);
        fill(o);
        string mine = "Assets/" + name + ".prefab"; // a package cannot be written through the AssetDatabase in every version
        PrefabUtility.SaveAsPrefabAsset(o, mine);
        Object.DestroyImmediate(o);
        File.Copy(mine, Disk + "Prefabs/" + name + ".prefab", true);
        AssetDatabase.DeleteAsset(mine);
    }
}
