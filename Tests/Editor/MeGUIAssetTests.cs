#nullable enable
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using NUnit.Framework;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    /// <summary>The prefabs, the theme assets, the ready-made parts of a game, and what the window "MeGUI Assets" writes.</summary>
    public sealed class MeGUIAssetTests
    {
        private readonly List<GameObject> _made = new();
        [SetUp] public void Start() { if (MeGUIRenderer.Problem != null) Assert.Ignore(MeGUIRenderer.Problem); }
        [TearDown] public void Stop() { MeGUIContext.Release(this); foreach (GameObject o in _made) UnityEngine.Object.DestroyImmediate(o); _made.Clear(); Time.timeScale = 1; if (Directory.Exists(MeGUIExport.Root)) AssetDatabase.DeleteAsset(MeGUIExport.Root); }

        private void Begin() { Assert.IsTrue(MeGUIContext.Acquire(this)); Ui.Animations(false); }
        private T Make<T>(bool begin = true) where T : MonoBehaviour { if (begin && MeGUIContext.Owner == null) Begin(); var o = new GameObject("test"); _made.Add(o); return o.AddComponent<T>(); }
        private static void Draw(MeGUIBehaviour part, int frames = 1) { for (int i = 0; i < frames; i++) Frame(() => Call(part, "OnUI")); }
        private static void Frame(Action build) { MeGUIScreen.Size = new Vector2(1000, 700); Native.mg_frame_begin(1000, 700, 1, 1 / 60f); build(); Native.mg_frame_end(); }
        private static void Call(object part, string name)
        {
            MethodInfo? m = null;
            for (Type? t = part.GetType(); t != null && m == null; t = t.BaseType) m = t.GetMethod(name, BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public | BindingFlags.DeclaredOnly);
            try { m!.Invoke(part, null); } catch (TargetInvocationException e) { throw e.InnerException!; }
        }
        private static void Press(MeGUIBehaviour part, KeyCode key) { int k = MeGUIInput.KeyOf(key); Native.mg_input_key(k, 1, 0); Draw(part); Native.mg_input_key(k, 0, 0); Draw(part); }

        [Test] public void PrefabsAreWhole()
        {
            string[] want = { "3D curved panel", "3D name tag", "3D panel", "3D window in the air", "Console", "Dialogue", "HUD", "Inventory", "Loading screen", "Look", "Main menu", "Terminal" };
            foreach (string name in want)
            {
                var p = AssetDatabase.LoadAssetAtPath<GameObject>($"{MeGUIHome.Path}/Prefabs/{name}.prefab");
                Assert.IsNotNull(p, name);
                Assert.AreEqual(0, GameObjectUtility.GetMonoBehavioursWithMissingScriptCount(p), name);
                Assert.IsNotNull(p.GetComponent<MeGUIBehaviour>(), name);
                if (p.GetComponent<MeGUIView>() is { } view) { Assert.IsNotNull(view.file, name); Begin(); Assert.Greater(view.file!.Open().Controls.Count(), 2); MeGUIContext.Release(this); }
            }
            CollectionAssert.AreEquivalent(want, MeGUIAssets.Things(MeGUIAssets.Kind.Prefabs).Select(t => t.Name));
        }
        [Test] public void ThemeAssetsAreTheBuiltInOnes()
        {
            Begin();
            string[] built = Ui.Themes.ToArray();
            Assert.AreEqual(316, built.Length);
            foreach (string name in built)
            {
                var theme = AssetDatabase.LoadAssetAtPath<MeGUITheme>($"{MeGUIHome.Path}/Themes/{name}.asset");
                Assert.IsNotNull(theme, name);
                Ui.Theme(name);
                Assert.AreEqual(Ui.ThemeText.Trim(), theme.Text.Trim(), name);
            }
        }
        [Test] public void AThemeAssetChangesTheLook()
        {
            Begin();
            var theme = ScriptableObject.CreateInstance<MeGUITheme>();
            theme.name = "Mine";
            Assert.IsFalse(theme.Use());
            theme.Text = Ui.ThemeText;
            int accent = theme.colors.FindIndex(c => c.name == "accent");
            theme.colors[accent] = new MeGUITheme.Shade { name = "accent", color = new Color32(0x12, 0x34, 0x56, 0xFF) };
            Assert.IsTrue(theme.Use());
            StringAssert.Contains("color accent #123456FF", Ui.ThemeText);
            Assert.Throws<FormatException>(() => theme.Text = "something else");
            UnityEngine.Object.DestroyImmediate(theme);
        }
        [Test] public void TheLookOfAScene()
        {
            var look = Make<MeGUILook>();
            look.builtInTheme = "rose"; look.background = "galaxy"; look.music = "dream";
            Draw(look, 3);
            string rose = Ui.ThemeText;
            Ui.Theme("rose"); Assert.AreEqual(Ui.ThemeText, rose);
            Assert.AreEqual("dream", Ui.Str(Native.mg_soundtrack_now()));
            look.theme = AssetDatabase.LoadAssetAtPath<MeGUITheme>($"{MeGUIHome.Path}/Themes/ocean.asset");
            Draw(look, 2);
            Assert.AreEqual(look.theme.Text.Trim(), Ui.ThemeText.Trim());
        }
        [Test] public void AHud()
        {
            var hud = Make<MeGUIHud>();
            hud.goal = "Go home"; hud.crosshair = true;
            for (int i = 0; i < 3; i++) hud.slots.Add(new MeGUIHud.Slot { icon = "heart", count = i });
            Draw(hud, 3);
            Assert.Greater(Ui.Primitives, 20);
            Assert.AreEqual(0, Native.mg_wants_mouse());
            hud.Set("Health", 500); Assert.AreEqual(100, hud.Find("Health")!.value);
            hud.SetHealth(-3); Assert.AreEqual(0, hud.Find("Health")!.value);
            int chosen = -1; hud.Selected += i => chosen = i;
            Press(hud, KeyCode.Alpha3);
            Assert.AreEqual(2, hud.selected); Assert.AreEqual(2, chosen);
            Time.timeScale = 0; Draw(hud); Assert.Less(Ui.Primitives, 3);
        }
        [Test] public void ABag()
        {
            var bag = Make<MeGUIInventory>();
            MeGUIItem apple = ScriptableObject.CreateInstance<MeGUIItem>(), key = ScriptableObject.CreateInstance<MeGUIItem>();
            apple.name = "Apple"; apple.stack = 5; key.name = "Key"; key.stack = 1;
            bag.places = 3;
            Assert.AreEqual(0, bag.Add(apple, 7)); Assert.AreEqual(7, bag.Count(apple));
            CollectionAssert.AreEqual(new[] { 5, 2 }, bag.items.Select(p => p.count));
            Assert.AreEqual(1, bag.Add(key, 2)); // one place was left
            Assert.IsFalse(bag.Remove(apple, 8)); Assert.AreEqual(7, bag.Count(apple));
            Assert.IsTrue(bag.Remove(apple, 3)); Assert.AreEqual(4, bag.Count(apple));
            Assert.AreEqual(1, bag.Count(key));
            Press(bag, KeyCode.I);
            Assert.IsTrue(bag.Open); Assert.AreEqual(0, Time.timeScale);
            Draw(bag, 3); Assert.Greater(Ui.Primitives, 20);
            Press(bag, KeyCode.Escape);
            Assert.IsFalse(bag.Open); Assert.AreEqual(1, Time.timeScale);
            UnityEngine.Object.DestroyImmediate(apple); UnityEngine.Object.DestroyImmediate(key);
        }
        [Test] public void AConversation()
        {
            var talk = Make<MeGUIDialogue>();
            var c = ScriptableObject.CreateInstance<MeGUIConversation>();
            c.lines = new List<MeGUIConversation.Line>
            {
                new() { speaker = "A", text = "One" }, new() { speaker = "A", text = "Two?", answers = new List<MeGUIConversation.Answer> { new() { text = "Yes", next = "yes" }, new() { text = "No" } } },
                new() { name = "other", text = "Never" }, new() { name = "yes", text = "Good", end = true }, new() { text = "Not this" },
            };
            int ended = 0; string reached = "";
            talk.ended.AddListener(() => ended++); talk.reached.AddListener(n => reached = n);
            talk.speed = 0; talk.sound = "";
            talk.Play(c); Draw(talk, 2); Assert.AreEqual("One", talk.Line!.text); Assert.Greater(Ui.Primitives, 4);
            Press(talk, KeyCode.Space); Assert.AreEqual("Two?", talk.Line!.text);
            Press(talk, KeyCode.Space); Assert.AreEqual("Two?", talk.Line!.text); // it waits for an answer
            Press(talk, KeyCode.Alpha1); Assert.AreEqual("Good", talk.Line!.text); Assert.AreEqual("yes", reached);
            Press(talk, KeyCode.Return); Assert.IsFalse(talk.Playing); Assert.AreEqual(1, ended);
            talk.speed = 30; talk.Play(c); Draw(talk); Assert.IsTrue(talk.Playing);
            talk.Next(); Assert.AreEqual("One", talk.Line!.text); talk.Next(); Assert.AreEqual("Two?", talk.Line!.text); // first the whole text, then the next one
            UnityEngine.Object.DestroyImmediate(c);
        }
        [Test] public void AConsole()
        {
            var console = Make<MeGUIConsole>();
            string[]? got = null;
            MeGUIConsole.Command("Give", "Gives something", w => got = w);
            Assert.IsTrue(MeGUIConsole.Run("  give 3 apples ")); CollectionAssert.AreEqual(new[] { "3", "apples" }, got);
            Assert.IsFalse(MeGUIConsole.Run(""));
            UnityEngine.TestTools.LogAssert.Expect(LogType.Warning, "There is no command \"fly\". Type help."); Assert.IsFalse(MeGUIConsole.Run("fly"));
            Press(console, KeyCode.F1); Assert.IsTrue(console.Open);
            typeof(MeGUIConsole).GetMethod("Take", BindingFlags.Instance | BindingFlags.NonPublic)!.Invoke(console, new object[] { "hello", "", LogType.Log });
            Draw(console, 3); Assert.Greater(Ui.Primitives, 20);
            Press(console, KeyCode.F1); Assert.IsFalse(console.Open);
            Assert.IsTrue(MeGUIConsole.Forget("give"));
        }
        [Test] public void ALoadingScreen() { var l = Make<MeGUILoading>(); Draw(l); int none = Ui.Primitives; l.Show(.5f, "Wait"); Draw(l, 3); Assert.Greater(Ui.Primitives, none + 3); l.Show(-1); Assert.IsFalse(l.Loading); }
        [Test] public void AMenu()
        {
            Begin();
            var o = UnityEngine.Object.Instantiate(AssetDatabase.LoadAssetAtPath<GameObject>($"{MeGUIHome.Path}/Prefabs/Main menu.prefab")); _made.Add(o);
            var menu = o.GetComponent<MeGUIGameMenu>();
            menu.Add(menu);
            bool played = false; menu.played.AddListener(() => played = true);
            menu.Show("menu"); Draw(menu, 3); Assert.Greater(Ui.Primitives, 10); Assert.IsTrue(MeGUIGameMenu.Open); Assert.AreEqual(0, Time.timeScale);
            Call(menu, "Play"); Assert.IsTrue(played); Assert.IsFalse(MeGUIGameMenu.Open); Assert.AreEqual(1, Time.timeScale);
            Press(menu, KeyCode.Escape); Assert.IsTrue(MeGUIGameMenu.Open); Assert.AreEqual("pause", menu.Form.Page);
            menu.Go("settings"); Draw(menu, 3); Assert.AreEqual("settings", menu.Form.Page); Assert.AreEqual(PlayerPrefs.GetFloat("menu.volume", 80), menu.Form.Number("settings/volume"), .01f);
            Press(menu, KeyCode.Escape); Press(menu, KeyCode.Escape); Assert.IsFalse(MeGUIGameMenu.Open);
        }
        [Test] public void EventsWithoutAScript()
        {
            Begin();
            var o = new GameObject("events"); _made.Add(o);
            var view = o.AddComponent<MeGUIView>(); var events = o.AddComponent<MeGUIEvents>();
            var form = ScriptableObject.CreateInstance<MeGUIForm>(); form.name = "events"; form.source = "megui form 1\nform title=T size=300,200\nslider speed at=0,0 size=280,0 text=Speed min=0 max=10 value=4\n"; view.file = form;
            float number = 0; int used = 0;
            var e = new MeGUIEvents.Entry { control = "speed" }; e.number.AddListener(v => number = v); e.used.AddListener(() => used++); events.entries.Add(e);
            typeof(MeGUIEvents).GetMethod("Run", BindingFlags.Instance | BindingFlags.NonPublic)!.Invoke(events, new object[] { view.Form, "speed" });
            void Check() { Assert.AreEqual(1, used); Assert.AreEqual(4, number, .01f); }
            Check(); UnityEngine.Object.DestroyImmediate(form);
        }
        [Test] public void FilesFromTheAssetWindow()
        {
            string One(MeGUIAssets.Kind kind, string name) { List<string>? made = MeGUIAssets.AddAll(kind, new List<string> { name }); Assert.AreEqual(1, made!.Count, kind + " " + name); return made[0]; }
            var form = AssetDatabase.LoadAssetAtPath<MeGUIForm>(One(MeGUIAssets.Kind.Forms, "Create an account"));
            StringAssert.StartsWith("megui form 1", form.source);
            var sprite = AssetDatabase.LoadAssetAtPath<Sprite>(One(MeGUIAssets.Kind.Icons, "heart"));
            Assert.AreEqual(128, sprite.texture.width);
            var picture = new Texture2D(2, 2); picture.LoadImage(File.ReadAllBytes(AssetDatabase.GetAssetPath(sprite)));
            Color32[] p = picture.GetPixels32();
            Assert.Greater(p.Count(c => c.a > 200), 300, "the heart"); Assert.Greater(p.Count(c => c.a == 0), 5000, "nothing around it"); Assert.IsTrue(p.All(c => c.a == 0 || c.r == 255));
            var clip = AssetDatabase.LoadAssetAtPath<AudioClip>(One(MeGUIAssets.Kind.Sounds, "coin"));
            Assert.That(clip.length, Is.InRange(.05f, 3f)); Assert.AreEqual(2, clip.channels);
            var wide = AssetDatabase.LoadAssetAtPath<Sprite>(One(MeGUIAssets.Kind.Backgrounds, "galaxy"));
            picture.LoadImage(File.ReadAllBytes(AssetDatabase.GetAssetPath(wide)));
            Assert.AreEqual(1920, picture.width); Assert.Greater(picture.GetPixels32().Select(c => c.r / 16 * 256 + c.g / 16 * 16 + c.b / 16).Distinct().Count(), 20, "more than one color");
            Assert.AreEqual("asset", Path.GetExtension(One(MeGUIAssets.Kind.Themes, "rose")).Substring(1));
            UnityEngine.Object.DestroyImmediate(picture);
        }
        [Test] public void EverySoundAndMusicCanBeAFile()
        {
            foreach ((string name, _) in Ui.Sounds) { float[] s = null!; Assert.IsTrue(MeGUIExport.With(_ => s = MeGUIExport.SoundSamples(name))); Assert.Greater(s.Length, 400, name); Assert.Greater(s.Max(v => Mathf.Abs(v)), .01f, name); }
            foreach ((string name, _, _) in Ui.Soundtracks.Take(4)) { float[] s = null!; Assert.IsTrue(MeGUIExport.With(_ => s = MeGUIExport.MusicSamples(name, 6))); Assert.AreEqual(6, s.Length / 2f / MeGUIExport.Rate, .05f, name); Assert.Greater(s.Max(v => Mathf.Abs(v)), .02f, name); Assert.Less(Mathf.Abs(s[0] - s[s.Length - 2]), .2f, "it loops: " + name); }
            byte[] wav = MeGUIExport.Wav(new[] { 0f, 1, -1, .5f }); Assert.AreEqual(52, wav.Length); Assert.AreEqual((byte)'R', wav[0]); Assert.AreEqual(44, BitConverter.ToInt32(wav, 4)); Assert.AreEqual(8, BitConverter.ToInt32(wav, 40));
        }
        /// <summary>What the graphics card has, which is what a window shows.</summary>
        private static int Colors(Texture2D t)
        {
            RenderTexture rt = RenderTexture.GetTemporary(t.width, t.height, 0, RenderTextureFormat.ARGB32), before = RenderTexture.active;
            Graphics.Blit(t, rt); RenderTexture.active = rt;
            var back = new Texture2D(t.width, t.height, TextureFormat.RGBA32, false); back.ReadPixels(new Rect(0, 0, t.width, t.height), 0, 0);
            RenderTexture.active = before; RenderTexture.ReleaseTemporary(rt);
            int n = back.GetPixels32().Distinct().Take(6).Count();
            UnityEngine.Object.DestroyImmediate(back);
            return n;
        }
        [Test] public void EveryThingHasAPicture()
        {
            Assert.IsTrue(MeGUIExport.With(r =>
            {
                foreach (MeGUIAssets.Kind kind in new[] { MeGUIAssets.Kind.Forms, MeGUIAssets.Kind.Themes, MeGUIAssets.Kind.Backgrounds, MeGUIAssets.Kind.Icons })
                {
                    List<MeGUIAssets.Thing> all = MeGUIAssets.Things(kind);
                    for (int i = 0; i < all.Count; i += kind == MeGUIAssets.Kind.Icons ? 40 : kind == MeGUIAssets.Kind.Backgrounds ? 15 : 9) { Texture2D t = MeGUIAssets.Draw(r!, kind, all[i].Name); Assert.Greater(Colors(t), 4, kind + " " + all[i].Name); UnityEngine.Object.DestroyImmediate(t); }
                }
            }));
            Assert.AreEqual(200, MeGUIAssets.Things(MeGUIAssets.Kind.Forms).Count); Assert.AreEqual(182, MeGUIAssets.Things(MeGUIAssets.Kind.Backgrounds).Count); Assert.AreEqual(913, MeGUIAssets.Things(MeGUIAssets.Kind.Icons).Count);
        }
        [Test] public void FormsNameThemesThatExist()
        {
            string home = UnityEditor.PackageManager.PackageInfo.FindForAssembly(typeof(MeGUILook).Assembly)?.resolvedPath ?? MeGUIHome.Path;
            string[] files = Directory.GetFiles(home, "*.megui", SearchOption.AllDirectories);
            Assert.Greater(files.Length, 2);
            foreach (string file in files)
                foreach (System.Text.RegularExpressions.Match m in System.Text.RegularExpressions.Regex.Matches(File.ReadAllText(file), "\\b(theme|background)=(\"([^\"]*)\"|(\\S+))"))
                {
                    string name = m.Groups[3].Value + m.Groups[4].Value;
                    if (name.Length > 0) CollectionAssert.Contains(m.Groups[1].Value == "theme" ? Ui.Themes : Ui.Backgrounds, name, file);
                }
        }
        [Test] public void NamesForTheInspector()
        {
            foreach (MeGUIList list in Enum.GetValues(typeof(MeGUIList))) Assert.Greater(MeGUINameDrawer.Names(list).Count(), 5, list.ToString());
            StringAssert.Contains("color accent ", MeGUIThemeEditor.BuiltIn("ocean")); Assert.AreEqual("Text Dim", MeGUIThemeEditor.Nice("text_dim"));
        }
    }
}
