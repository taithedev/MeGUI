#nullable enable
using System;
using System.Collections.Generic;
using System.IO;
using NUnit.Framework;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    public sealed class MeGUITests
    {
        private MeGUIRenderer _renderer = null!;
        [SetUp] public void Start() { if (MeGUIRenderer.Problem != null) Assert.Ignore(MeGUIRenderer.Problem); Assert.IsTrue(MeGUIContext.Acquire(this)); _renderer = new MeGUIRenderer(); Ui.Animations(false); }
        [TearDown] public void Stop() { _renderer?.Dispose(); MeGUIContext.Release(this); }

        private static void Frame(Action build, int w = 800, int h = 600, float scale = 1) { Native.mg_frame_begin(w, h, scale, 1 / 60f); build(); Native.mg_frame_end(); }
        private Color32[] Picture(Texture? behind = null)
        {
            Assert.IsTrue(_renderer.Render(behind, false, Color.black));
            RenderTexture canvas = _renderer.Canvas!;
            var t = new Texture2D(canvas.width, canvas.height, TextureFormat.RGBA32, false, true);
            RenderTexture.active = canvas; t.ReadPixels(new Rect(0, 0, t.width, t.height), 0, 0); RenderTexture.active = null;
            Color32[] p = t.GetPixels32();
            string? to = Environment.GetEnvironmentVariable("MEGUI_PICTURES");
            if (!string.IsNullOrEmpty(to)) File.WriteAllBytes(Path.Combine(to, TestContext.CurrentContext.Test.Name + ".png"), t.EncodeToPNG());
            UnityEngine.Object.DestroyImmediate(t);
            return p;
        }
        // Rows of a texture go up in Unity.
        private static Color32 At(Color32[] p, int x, int y, int w = 800, int h = 600) => p[(h - 1 - y) * w + x];
        private static void Near(Color32 a, Color32 b, int most = 2) => Assert.IsTrue(Math.Abs(a.r - b.r) <= most && Math.Abs(a.g - b.g) <= most && Math.Abs(a.b - b.b) <= most, $"{a} is not {b}");

        [Test] public void Shapes()
        {
            Frame(() => { Native.mg_draw_rect(10, 20, 100, 50, 0, 0xFF0000FF); Native.mg_draw_rect(400, 500, 50, 50, 0, 0x00FF0080); });
            Color32[] p = Picture();
            Near(At(p, 60, 45), new Color32(255, 0, 0, 255)); Near(At(p, 60, 10), new Color32(0, 0, 0, 255)); Near(At(p, 60, 80), new Color32(0, 0, 0, 255)); Near(At(p, 425, 525), new Color32(0, 128, 0, 255));
        }
        [Test] public void Behind()
        {
            var t = new Texture2D(1, 2, TextureFormat.RGBA32, false, true) { filterMode = FilterMode.Point };
            t.SetPixels32(new[] { new Color32(10, 20, 200, 255), new Color32(200, 20, 10, 255) }); t.Apply();
            Frame(() => { });
            Color32[] p = Picture(t);
            Near(At(p, 5, 5), new Color32(200, 20, 10, 255)); Near(At(p, 5, 595), new Color32(10, 20, 200, 255));
            UnityEngine.Object.DestroyImmediate(t);
        }
        [Test] public void GlassShowsWhatIsBehindIt()
        {
            void Build() { Native.mg_draw_rect(0, 0, 800, 600, 0, 0x2040C0FF); Native.mg_draw_glass(200, 200, 300, 200, 20, 0xFFFFFF00); }
            for (int i = 0; i < 3; i++) Frame(Build);
            Color32 c = At(Picture(), 350, 300);
            Assert.Greater(c.b, c.g + 40); Assert.Greater(c.g, c.r);
        }
        [Test] public void Images()
        {
            var t = new Texture2D(1, 2, TextureFormat.RGBA32, false, true) { filterMode = FilterMode.Point };
            t.SetPixels32(new[] { new Color32(0, 0, 255, 255), new Color32(255, 0, 0, 255) }); t.Apply();
            uint id = Ui.TextureId(t);
            Assert.AreEqual(id, Ui.TextureId(t));
            for (int i = 0; i < 3; i++) Frame(() => { using (Ui.Window("Images")) using (Ui.Content()) Ui.Image(t, 200, 200); });
            Color32[] p = Picture();
            int red = 0, blue = 0, firstRed = 0, firstBlue = 0;
            for (int y = 0; y < 600; y++) { Color32 c = At(p, 120, y); if (c.r > 240 && c.b < 20) { red++; if (firstRed == 0) firstRed = y; } if (c.b > 240 && c.r < 20) { blue++; if (firstBlue == 0) firstBlue = y; } }
            Assert.Greater(red, 40); Assert.Greater(blue, 40); Assert.Less(firstRed, firstBlue, "upside down");
            UnityEngine.Object.DestroyImmediate(t);
        }
        [Test] public void Showcase()
        {
            var list = new List<string> { "Grüße", "日本語", "" };
            int page = 1, choice = 1; bool on = true; float volume = .6f;
            Ui.Theme("violet"); Ui.Bloom(.6f);
            for (int i = 0; i < 40; i++) Frame(() =>
            {
                using (Ui.Window("Showcase"))
                {
                    using (Ui.Sidebar()) { Ui.Brand("MeGUI", "Unity", "box"); Ui.Nav("Audio", "music", ref page, 0); Ui.Nav("Video", "monitor", ref page, 1); }
                    using (Ui.Header()) Ui.Title("Video", "Everything in one place");
                    using (Ui.Content()) using (Ui.Columns(2))
                    {
                        using (Ui.Card("Controls", "sliders")) { Ui.Toggle("Vertical sync", ref on); Ui.Slider("Volume", ref volume, 0, 1); Ui.Combo("Names", ref choice, list.ToArray()); Ui.Button("Apply", ButtonStyle.Accent, "check"); }
                        Ui.NextColumn();
                        using (Ui.Card("Load", "chart")) { Ui.PlotLine("load", new float[] { 1, 4, 2, 6, 5, 9 }); Ui.Gauge("CPU", "62%", .62f); }
                    }
                }
            }, 1000, 640);
            Assert.AreEqual(1, choice);
            Color32[] p = Picture();
            var colors = new HashSet<int>(); foreach (Color32 c in p) colors.Add(c.r << 16 | c.g << 8 | c.b);
            Assert.Greater(colors.Count, 500);
        }
        [Test] public void Backgrounds()
        {
            Assert.AreEqual(182, Ui.Backgrounds.Count);
            for (int i = 0; i < 12; i++) { var shader = Resources.Load<Shader>("MeGUIPack" + i); Assert.IsNotNull(shader); Assert.IsTrue(shader.isSupported); Assert.IsFalse(ShaderUtil.ShaderHasError(shader), "pack " + i); }
            var seen = new Dictionary<int, string>();
            foreach (string name in Ui.Backgrounds)
            {
                Native.mg_input_mouse(160, 100); // some of them are only lit where the mouse is
                for (int i = 0; i < 2; i++) Frame(() => Ui.Background(name), 320, 200);
                Color32[] p = Picture();
                var colors = new HashSet<int>(); int sum = 17; foreach (Color32 c in p) { int k = c.r << 16 | c.g << 8 | c.b; colors.Add(k); sum = unchecked(sum * 31 + k); }
                Assert.Greater(colors.Count, 12, name + " is empty");
                Assert.IsFalse(seen.ContainsKey(sum), name + " looks like " + (seen.TryGetValue(sum, out string other) ? other : "")); seen[sum] = name;
                string? to = Environment.GetEnvironmentVariable("MEGUI_PICTURES");
                if (!string.IsNullOrEmpty(to)) File.Copy(Path.Combine(to, "Backgrounds.png"), Path.Combine(to, "bg-" + name + ".png"), true);
            }
        }
        [Test] public void ClickAndType()
        {
            Form form = Form.Parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0\n");
            void Build() { using (Ui.Window("T", 400, 400)) using (Ui.Content()) form.Show(); }
            void Click(float x, float y) { Native.mg_input_mouse(x, y); Frame(Build); Native.mg_input_button(0, 1); Frame(Build); Native.mg_input_button(0, 0); Frame(Build); Frame(Build); }
            for (int i = 0; i < 10; i++) Frame(Build);
            Assert.IsTrue(form.Rect("on", out Vector4 r)); Click(r.x + r.z - 12, r.y + r.w / 2);
            Assert.IsTrue(form.On("on"));
            Assert.IsTrue(form.Rect("name", out r)); Click(r.x + 60, r.y + r.w - 12);
            var input = new MeGUIInput();
            foreach (char c in "Zoë") input.KeyEvent(new Event { type = EventType.KeyDown, character = c });
            Frame(Build);
            Assert.AreEqual("Zoë", form.Text("name"));
            input.KeyEvent(new Event { type = EventType.KeyDown, keyCode = KeyCode.Backspace }); Frame(Build);
            Assert.AreEqual("Zo", form.Text("name"));
            Assert.IsTrue(Native.mg_wants_keyboard() != 0);
        }

        [Test] public void Forms()
        {
            const string path = "Assets/MeGUI test form.megui";
            File.WriteAllText(path, "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ncombo pick at=0,60 size=300,0 items=\"x\\ny\" value=1\n");
            try
            {
                AssetDatabase.ImportAsset(path);
                var asset = AssetDatabase.LoadAssetAtPath<MeGUIForm>(path);
                Assert.IsNotNull(asset);
                Form form = asset.Open();
                Frame(() => form.Window());
                Assert.AreEqual("y", form.Text("pick")); Assert.IsTrue(form.Set("on", true) && form.On("on") && !form.Set("no", 1f));
                asset.source = asset.source.Replace("text=On", "text=Power"); // as when the designer saves
                Frame(() => form.Window());
                Assert.AreEqual("Power", form.Property("on", "text"));
                Assert.Throws<FormatException>(() => Form.Parse("bad", "nothing"));
                for (int i = 0; i < 5; i++) Frame(() => form.Designer(), 1200, 760);
                Picture();
            }
            finally { AssetDatabase.DeleteAsset(path); }
        }
        private sealed class First : MeGUIFunctions
        {
            public readonly List<string> Got = new();
            [UIEvent("on")] private void On(bool on) => Got.Add("on " + on);
            [UIEvent("on")] private void Broken() => throw new InvalidOperationException("on purpose");
        }
        private sealed class Second
        {
            public readonly List<string> Got = new();
            [UIEvent("on"), UIEvent("pick")] private void Any(MeGUIView view, string text) => Got.Add("any");
            [UIEvent("pick")] public void Pick(int index, string choice) => Got.Add(index + " " + choice);
        }
        [Test] public void SeveralScriptsHandleOneForm()
        {
            var o = new GameObject("form");
            try
            {
                var view = o.AddComponent<MeGUIView>(); var first = o.AddComponent<First>(); var second = new Second();
                view.file = ScriptableObject.CreateInstance<MeGUIForm>(); view.file.name = "several";
                view.file.source = "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ncombo pick at=0,60 size=300,0 items=\"x\\ny\" value=0\n";
                view.Add(first); view.Add(second); view.Add(second); // twice is once
                Form form = view.Form;
                void Build() { using (Ui.Window("T", 400, 400)) using (Ui.Content()) form.Show(); view.Send(form); }
                void Click(float x, float y) { Native.mg_input_mouse(x, y); Frame(Build); Native.mg_input_button(0, 1); Frame(Build); Native.mg_input_button(0, 0); Frame(Build); Frame(Build); }
                for (int i = 0; i < 10; i++) Frame(Build);
                UnityEngine.TestTools.LogAssert.Expect(LogType.Exception, "InvalidOperationException: on purpose");
                Assert.IsTrue(form.Rect("on", out Vector4 r)); Click(r.x + r.z - 12, r.y + r.w / 2);
                CollectionAssert.AreEqual(new[] { "on True" }, first.Got); CollectionAssert.AreEqual(new[] { "any" }, second.Got); // a mistake in one stops nobody
                view.Remove(second); UnityEngine.TestTools.LogAssert.Expect(LogType.Exception, "InvalidOperationException: on purpose");
                Click(r.x + r.z - 12, r.y + r.w / 2);
                Assert.AreEqual(2, first.Got.Count); Assert.AreEqual(1, second.Got.Count);
            }
            finally { UnityEngine.Object.DestroyImmediate(o); }
        }
        [Test] public void ScriptsOfAForm()
        {
            const string folder = "Assets/MeGUI test scripts", path = folder + "/Sign in.megui";
            AssetDatabase.CreateFolder("Assets", "MeGUI test scripts");
            EditorApplication.LockReloadAssemblies();
            try
            {
                File.WriteAllText(path, "megui form 1\nform title=T size=300,200\nbutton ok at=0,0 size=100,30 text=OK\ninput user at=0,40 size=200,0\nlabel info at=0,90 size=90,0 text=Hi\n");
                AssetDatabase.ImportAsset(path);
                MeGUIScripts.Create(path);
                List<MeGUIScripts.Script> all = MeGUIScripts.Of(path);
                Assert.AreEqual(2, all.Count); Assert.IsTrue(all[0].IsView); Assert.AreEqual("SignIn", all[0].Name); Assert.AreEqual("SignInFunctions", all[1].Name);
                StringAssert.Contains("void OkClicked()", all[1].Text); StringAssert.Contains("void UserChanged(string text)", all[1].Text); StringAssert.DoesNotContain("info", all[1].Text);
                MeGUIScripts.Create(path); Assert.AreEqual(2, MeGUIScripts.Of(path).Count);
                AssetDatabase.CreateFolder(folder, "other"); string twin = folder + "/other/Sign in.megui"; AssetDatabase.CopyAsset(path, twin);
                Assert.AreEqual(0, MeGUIScripts.Of(twin).Count); AssetDatabase.DeleteAsset(folder + "/other"); // the same name in another folder
                MeGUIScripts.CreateFunctions(path, new[] { "ok" }, true, "Sign in sounds"); Assert.AreEqual("SignInSounds", MeGUIScripts.Of(path)[2].Name);
                // somebody wrote code, and adds a control in the designer
                string file = all[1].Path; File.WriteAllText(file, File.ReadAllText(file).Replace("// Button \"OK\" was clicked", "Debug.Log(\"}\"); // } not the end"));
                File.AppendAllText(path, "button help at=0,120 size=100,30 text=Help\n");
                (string where, int line) = MeGUIScripts.EnsureFunction(path, "help");
                string[] lines = File.ReadAllLines(where);
                Assert.AreEqual(file, where); StringAssert.Contains("[UIEvent(\"help\")]", lines[line - 2]); StringAssert.Contains("void HelpClicked()", lines[line - 1]);
                Assert.AreEqual("}", lines[lines.Length - 1]); StringAssert.Contains("Debug.Log(\"}\")", File.ReadAllText(where));
                Assert.Throws<InvalidOperationException>(() => MeGUIScripts.EnsureFunction(path, "info"));
                string? keep = Environment.GetEnvironmentVariable("MEGUI_PICTURES");
                if (!string.IsNullOrEmpty(keep)) foreach (MeGUIScripts.Script s in MeGUIScripts.Of(path)) File.Copy(s.Path, Path.Combine(keep, s.Name + ".cs.txt"), true);
            }
            finally { AssetDatabase.DeleteAsset(folder); EditorApplication.UnlockReloadAssemblies(); }
        }
        [Test] public void TheCreatorIsAProgram()
        {
            if (Application.platform != RuntimePlatform.WindowsEditor) Assert.Ignore("Only Windows has it in this repository.");
            Assert.IsNotNull(MeGUICreator.Program);
            const string path = "Assets/MeGUI dés.megui";
            File.WriteAllText(path, "megui form 1\nform title=T size=300,200\n");
            int mine = 0;
            try
            {
                AssetDatabase.ImportAsset(path);
                MeGUICreator.Open(path);
                System.Threading.Thread.Sleep(2500);
                mine = MeGUICreator.ProcessOf(path);
                Assert.AreNotEqual(0, mine); StringAssert.StartsWith("MeGUI dés.megui", MeGUICreator.TitleOf(mine));
                MeGUICreator.Open(path); System.Threading.Thread.Sleep(500); // shows the one that runs
                Assert.AreEqual(mine, MeGUICreator.ProcessOf(path));
                File.WriteAllText(path, "megui form 1\nform title=Saved size=300,200\n"); File.SetLastWriteTimeUtc(path, DateTime.UtcNow.AddSeconds(5)); // as when the designer saves
                MeGUICreator.Follow(); StringAssert.Contains("Saved", AssetDatabase.LoadAssetAtPath<MeGUIForm>(path).source);
                Assert.AreEqual(path, MeGUICreator.Inside(Path.GetFullPath(path))); Assert.IsNull(MeGUICreator.Inside(Path.GetTempPath() + "x.megui"));
            }
            finally
            {
                if (mine != 0) using (var p = System.Diagnostics.Process.GetProcessById(mine)) { p.Kill(); p.WaitForExit(3000); }
                AssetDatabase.DeleteAsset(path);
            }
        }
        private sealed class Menu : MeGUIFunctions
        {
            public readonly List<string> Got = new();
            [UIEvent("menu/go")] private void Go() => Got.Add("menu go");
            [UIEvent("go")] private void Any() => Got.Add("any go");
            [UIEvent("o")] private void Part() => Got.Add("wrong"); // only the end of a name
            [UIPage("more")] private void More() => Got.Add("more, " + Form.Property("more/text", "text"));
        }
        [Test] public void Pages()
        {
            var o = new GameObject("pages");
            try
            {
                var view = o.AddComponent<MeGUIView>(); var menu = o.AddComponent<Menu>();
                Form form = Form.Parse("pages", "megui project 1\nproject title=P start=menu\n==== menu\nmegui form 1\nform title=P size=300,200\nbutton go at=0,0 size=300,40 text=Go goes=more\n==== more\nmegui form 1\nform title=P size=300,200\nlabel text at=0,0 size=300,0 text=Hello\nlist lines at=0,40 size=300,100\nbutton go at=0,150 size=300,40 text=Back goes=back\n");
                typeof(MeGUIView).GetField("_form", System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic)!.SetValue(view, form);
                view.Add(menu); menu.view = view;
                var draw = (Action)Delegate.CreateDelegate(typeof(Action), view, typeof(MeGUIView).GetMethod("OnUI", System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic)!);
                CollectionAssert.AreEqual(new[] { "menu", "more" }, form.Pages); Assert.AreEqual("menu", form.Page);
                UnityEngine.TestTools.LogAssert.Expect(LogType.Warning, new System.Text.RegularExpressions.Regex("waits for \"o\""));
                void Click(string control) { for (int i = 0; i < 40; i++) Frame(draw); Assert.IsTrue(form.Rect(control, out Vector4 r), control); Native.mg_input_mouse(r.x + r.z / 2, r.y + r.w / 2); Frame(draw); Native.mg_input_button(0, 1); Frame(draw); Native.mg_input_button(0, 0); Frame(draw); Frame(draw); }
                Click("menu/go");
                Assert.AreEqual("more", form.Page); CollectionAssert.AreEqual(new[] { "menu go", "any go", "more, Hello" }, menu.Got);
                Assert.IsTrue(form.Items("more/lines", new[] { "one", "two" })); Assert.AreEqual("one\ntwo", form.Property("more/lines", "items"));
                Click("more/go"); Assert.AreEqual("menu", form.Page); Assert.AreEqual("any go", menu.Got[3]); Assert.AreEqual(4, menu.Got.Count);
                Assert.IsTrue(view.Go("more")); Frame(draw); Assert.AreEqual(5, menu.Got.Count);
            }
            finally { UnityEngine.Object.DestroyImmediate(o); }
        }
        private static string Own(string code) => "megui form 1\nform title=T size=300,200 background=mine shader=\"" + code + "\"\nlabel a at=0,0 size=300,0 text=Text\n";
        [Test] public void BackgroundsOfYourOwn()
        {
            const string path = "Assets/MeGUI own background.megui";
            try
            {
                File.WriteAllText(path, Own("vec3 effect(vec2 uv, float aspect, float time) { return mix(vec3(1., 0., 0.), vec3(0., 0., 1.), uv.y); }"));
                AssetDatabase.ImportAsset(path);
                var asset = AssetDatabase.LoadAssetAtPath<MeGUIForm>(path);
                Assert.AreEqual(1, asset.backgrounds.Length); Assert.IsTrue(asset.backgrounds[0].shader.isSupported);
                Form form = asset.Open();
                for (int i = 0; i < 2; i++) Frame(() => { form.Window(); Ui.Background("mine"); }, 320, 200);
                Color32[] p = Picture(); Color32 a = p[320 * 5 + 160], b = p[320 * 195 + 160];
                Assert.IsTrue(Math.Abs(a.r - b.r) > 100 && Math.Abs(a.b - b.b) > 100, a + " " + b);

                File.WriteAllText(path, Own("vec3 effect(vec2 uv, float aspect, float time) { return nothing; }"));
                AssetDatabase.ImportAsset(path); Assert.AreEqual(0, AssetDatabase.LoadAssetAtPath<MeGUIForm>(path).backgrounds.Length);
                File.WriteAllText(path, Own("#include \\\"secret\\\"\\nvec3 effect(vec2 uv, float aspect, float time) { return BACK; }"));
                AssetDatabase.ImportAsset(path); Assert.AreEqual(0, AssetDatabase.LoadAssetAtPath<MeGUIForm>(path).backgrounds.Length);
            }
            finally { AssetDatabase.DeleteAsset(path); }
        }
        [Test] public void SurfaceInTheWorld()
        {
            GameObject o = GameObject.CreatePrimitive(PrimitiveType.Quad);
            try
            {
                var s = o.AddComponent<MeGUISurface>(); s.width = 1000; s.height = 500; s.reach = 5;
                o.transform.position = new Vector3(3, 2, 10); o.transform.rotation = Quaternion.Euler(0, 90, 0); o.transform.localScale = new Vector3(2, 1, 1);
                Vector3 front = o.transform.position - o.transform.forward * 2;
                void At(float right, float up, float x, float y) { Vector2? p = s.Hit(new Ray(front + o.transform.right * right + o.transform.up * up, o.transform.forward)); Assert.IsTrue(p.HasValue); Assert.AreEqual(x, p!.Value.x, .1f); Assert.AreEqual(y, p.Value.y, .1f); }
                At(0, 0, 500, 250); At(-.9f, .4f, 50, 50); At(.9f, -.4f, 950, 450);
                Assert.IsNull(s.Hit(new Ray(front + o.transform.right * 1.1f, o.transform.forward)), "beside it");
                Assert.IsNull(s.Hit(new Ray(front, -o.transform.forward)), "away from it"); Assert.IsNull(s.Hit(new Ray(o.transform.position + o.transform.forward, -o.transform.forward)), "from behind");
                Assert.IsNull(s.Hit(new Ray(front - o.transform.forward * 4, o.transform.forward)), "too far");
            }
            finally { UnityEngine.Object.DestroyImmediate(o); }
        }
        [Test] public void PanelInTheWorld([Values(0f, 90f, 250f, -90f, -250f)] float bend)
        {
            // The mesh that is seen and the place that is calculated are the same.
            var o = new GameObject("panel");
            try
            {
                var p = o.AddComponent<MeGUIPanel>(); p.size = new Vector2(2, 1); p.bend = bend; p.pixelsPerMeter = 500;
                var s = o.GetComponent<MeGUISurface>(); p.Give(s); Assert.AreEqual(1000, s.width); Assert.AreEqual(500, s.height);
                o.transform.position = new Vector3(3, 2, 10); o.transform.rotation = Quaternion.Euler(10, 70, 0);
                var mesh = new Mesh(); MeGUIShape.Build(mesh, p.size, bend * Mathf.Deg2Rad);
                Vector3[] at = mesh.vertices, normal = mesh.normals; Vector2[] uv = mesh.uv; int[] corner = mesh.triangles; int seen = 0;
                for (int i = 0; i < corner.Length; i += 3)
                {
                    Vector3 middle = (at[corner[i]] + at[corner[i + 1]] + at[corner[i + 2]]) / 3, front = (normal[corner[i]] + normal[corner[i + 1]] + normal[corner[i + 2]]).normalized;
                    Assert.Greater(Vector3.Dot(Vector3.Cross(at[corner[i + 1]] - at[corner[i]], at[corner[i + 2]] - at[corner[i]]).normalized, front), .99f, "it is seen from the front");
                    Vector2 want = (uv[corner[i]] + uv[corner[i + 1]] + uv[corner[i + 2]]) / 3;
                    Vector3 from = o.transform.TransformPoint(middle + front * .15f), way = o.transform.TransformDirection(-front);
                    Vector2? hit = s.Hit(new Ray(from, way), out float far);
                    Assert.IsTrue(hit.HasValue, "triangle " + i / 3); Assert.AreEqual(want.x * 1000, hit!.Value.x, 1.5f); Assert.AreEqual((1 - want.y) * 500, hit.Value.y, 1f); Assert.AreEqual(.15f, far, .004f);
                    Vector2? same = MeGUIShape.Triangles(mesh, middle + front * .15f, -front, out _); Assert.IsTrue(same.HasValue); Assert.AreEqual(want.x, same!.Value.x, .002f); Assert.AreEqual(want.y, same.Value.y, .002f);
                    Assert.IsTrue(MeGUIShape.Triangles(mesh, middle - front * .01f, front, out float d) == null || d > .2f, "from behind"); // a bent one can be hit on its other side
                    Assert.IsTrue(s.Hit(new Ray(o.transform.TransformPoint(middle - front * .05f), -way), out d) == null || d > .2f, "from behind"); seen++;
                }
                Assert.GreaterOrEqual(seen, 2);
                Assert.IsNull(s.Hit(new Ray(o.transform.TransformPoint(new Vector3(0, .7f, -.2f)), o.transform.forward)), "above it");
                Vector2? held = s.Meet(new Ray(o.transform.TransformPoint(new Vector3(0, .7f, -.2f)), o.transform.forward), true, 1, out _); Assert.AreEqual(0, held!.Value.y, .01f); Assert.AreEqual(500, held.Value.x, 1);
                UnityEngine.Object.DestroyImmediate(mesh);
            }
            finally { UnityEngine.Object.DestroyImmediate(o); }
        }
        [Test] public void PanelTurnsToThePlayer()
        {
            GameObject o = new("panel"), eye = new("eye");
            try
            {
                var p = o.AddComponent<MeGUIPanel>(); p.growsBeyond = 5; p.hiddenBeyond = 20; eye.transform.position = new Vector3(0, 6, -8); eye.transform.LookAt(o.transform);
                p.facing = MeGUIPanel.Facing.Fixed; p.Face(eye.transform); Assert.AreEqual(Quaternion.identity, o.transform.rotation); Assert.AreEqual(2, o.transform.localScale.x, .001f); Assert.IsTrue(o.GetComponent<Renderer>().enabled);
                p.facing = MeGUIPanel.Facing.Camera; p.Face(eye.transform); Assert.Less(Vector3.Angle(o.transform.forward, eye.transform.forward), .1f);
                p.facing = MeGUIPanel.Facing.Upright; eye.transform.position = new Vector3(3, 6, 0); p.Face(eye.transform); Assert.Less(Vector3.Angle(o.transform.forward, Vector3.left), .1f); Assert.Less(Vector3.Angle(o.transform.up, Vector3.up), .1f);
                eye.transform.position = new Vector3(0, 0, 21); p.Face(eye.transform); Assert.IsFalse(o.GetComponent<Renderer>().enabled); eye.transform.position = new Vector3(0, 0, 18.5f); p.Face(eye.transform); Assert.AreEqual(.5f, o.GetComponent<MeGUISurface>().Opacity, .01f);
                eye.transform.position = Vector3.back; p.Face(eye.transform); Assert.AreEqual(1, o.transform.localScale.x, .001f); Assert.AreEqual(1, o.GetComponent<MeGUISurface>().Opacity);
            }
            finally { UnityEngine.Object.DestroyImmediate(o); UnityEngine.Object.DestroyImmediate(eye); }
        }
        private static Color32 Pixel(RenderTexture of, int x, int y)
        {
            RenderTexture before = RenderTexture.active; var t = new Texture2D(1, 1, TextureFormat.RGBA32, false);
            try { RenderTexture.active = of; t.ReadPixels(new UnityEngine.Rect(x, y, 1, 1), 0, 0); return t.GetPixels32()[0]; }
            finally { RenderTexture.active = before; UnityEngine.Object.DestroyImmediate(t); }
        }
        [Test] public void SeveralSurfaces()
        {
            // Two with the same names, which share the letters. Each one is another picture and has its own clicks.
            using var letters = new MeGUILetters(); MeGUIRenderer a = new(letters), b = new(letters); int[] clicks = new int[3];
            Color32 Frame(int id, MeGUIRenderer r, string theme)
            {
                Assert.AreEqual(1, NativeSurfaces.mg_surface(id));
                Ui.Theme(theme); Native.mg_frame_begin(200, 100, 1, 1 / 60f); Assert.AreEqual(0, NativeSurfaces.mg_surface(id + 1), "in the middle of a frame");
                using (Ui.Window("Same", 0, 0, WindowFlags.Fill | WindowFlags.NoControls)) if (Ui.Button("Go")) clicks[id]++;
                Native.mg_frame_end(); Assert.IsTrue(r.Render(null, false, Color.clear)); Assert.AreEqual(200, r.Canvas!.width); return Pixel(r.Canvas, 190, 90);
            }
            try
            {
                Color32 dark = default, light = default;
                for (int i = 0; i < 20; i++) { dark = Frame(1, a, "midnight"); light = Frame(2, b, "light"); }
                Assert.Greater(light.g, dark.g + 100);
                NativeSurfaces.mg_surface(2); Native.mg_input_mouse(100, 30); Frame(1, a, "midnight"); Frame(2, b, "light"); NativeSurfaces.mg_surface(2); Native.mg_input_button(0, 1); Frame(1, a, "midnight"); Frame(2, b, "light"); NativeSurfaces.mg_surface(2); Native.mg_input_button(0, 0); Frame(1, a, "midnight"); Frame(2, b, "light");
                Assert.AreEqual(0, clicks[1]); Assert.AreEqual(1, clicks[2]);
            }
            finally { NativeSurfaces.mg_surface_free(1); NativeSurfaces.mg_surface_free(2); Assert.AreEqual(0, NativeSurfaces.mg_surface_now()); a.Dispose(); b.Dispose(); }
        }
        [Test] public void SeeThroughSurface()
        {
            var to = new RenderTexture(64, 64, 0, RenderTextureFormat.ARGB32, RenderTextureReadWrite.sRGB); to.Create();
            try
            {
                Native.mg_frame_begin(64, 64, 1, 1 / 60f); Native.mg_draw_rect(0, 0, 32, 64, 0, 0xFF0000FF); Native.mg_draw_rect(32, 0, 16, 64, 0, 0xFFFFFF80); Native.mg_frame_end();
                Assert.IsTrue(_renderer!.Render(null, false, Color.clear)); _renderer.Present(to, true);
                Color32 full = Pixel(to, 10, 32), half = Pixel(to, 40, 32), none = Pixel(to, 60, 32);
                Assert.Greater(full.a, 250); Assert.Greater(full.r, 250); Assert.AreEqual(128, half.a, 3); Assert.Greater(half.r, 100); Assert.AreEqual(0, none.a); Assert.AreEqual(0, none.r);
                _renderer.Render(null, false, Color.black); _renderer.Present(to); Assert.AreEqual(255, Pixel(to, 60, 32).a);
            }
            finally { to.Release(); UnityEngine.Object.DestroyImmediate(to); }
        }
        [Test] public void PanelInTheSceneWindow()
        {
            MeGUIContext.Release(this); _renderer?.Dispose(); _renderer = null; // it needs one of its own
            var o = (GameObject)PrefabUtility.InstantiatePrefab(AssetDatabase.LoadAssetAtPath<GameObject>(MeGUIHome.Path + "/Prefabs/3D panel.prefab"));
            try
            {
                var s = o.GetComponent<MeGUISurface>(); o.GetComponent<MeGUIPanel>().Give(s);
                Texture? t = MeGUIPanelPicture.Of(s); Assert.IsNotNull(t); Assert.AreSame(t, MeGUIPanelPicture.Of(s)); Assert.AreEqual(s.width, t!.width);
                Color32[] p = ((Texture2D)t).GetPixels32(); int bright = 0; foreach (Color32 c in p) if (c.b > 150) bright++; Assert.Greater(bright, p.Length / 50, "the form is on it");
            }
            finally { UnityEngine.Object.DestroyImmediate(o); }
        }
        [Test] public void GuideAndAI()
        {
            MeGUIGuide w = MeGUIGuide.Open(0);
            try
            {
                int drawn = 0; w.Drawn = () => drawn++;
                foreach (int tab in new[] { 0, 1, 2 }) for (int step = 0; step < (tab == 0 ? 6 : 1); step++) { w.Look(tab, step); w.SendEvent(new Event { type = EventType.Repaint }); }
                Assert.GreaterOrEqual(drawn, 8); // a mistake while drawing is an error in the Console, which fails this test
                StringAssert.Contains("\"command\": \"C:/a b/megui_mcp.exe\"", MeGUIGuide.Settings("C:/a b/megui_mcp.exe", "mcpServers"));
            }
            finally { w.Close(); }
            const string path = "Assets/MeGUI guide test/Counter.megui";
            try { MeGUIGuide.MakeForm(path); Form f = AssetDatabase.LoadAssetAtPath<MeGUIForm>(path).Open(); Assert.AreEqual("click", f.Gives("add")); Assert.AreEqual("switch", f.Gives("fast")); }
            finally { AssetDatabase.DeleteAsset("Assets/MeGUI guide test"); }
            Assert.AreEqual(2, Form.Parse("new pages", MeGUIFormImporter.Pages).Pages.Count);
        }
        [Test] public void ElementsWithoutAForm()
        {
            Ui.Theme("violet");
            var made = new List<GameObject>();
            try
            {
                MeGUIElement Make(MeGUIElement.Kind kind, TextAnchor at) { var o = new GameObject(kind.ToString()); made.Add(o); var e = o.AddComponent<MeGUIElement>(); e.kind = kind; e.text = kind.ToString(); e.anchor = at; e.offset = new Vector2(20, 20); return e; }
                MeGUIElement button = Make(MeGUIElement.Kind.Button, TextAnchor.UpperLeft), turn = Make(MeGUIElement.Kind.Switch, TextAnchor.UpperRight), slider = Make(MeGUIElement.Kind.Slider, TextAnchor.LowerLeft), box = Make(MeGUIElement.Kind.TextBox, TextAnchor.LowerRight), text = Make(MeGUIElement.Kind.Text, TextAnchor.MiddleCenter);
                int clicks = 0, code = 0; bool on = false; float value = -1; string typed = "";
                button.clicked.AddListener(() => clicks++); turn.switched.AddListener(v => on = v); slider.moved.AddListener(v => value = v); box.typed.AddListener(v => typed = v);
                var draw = new List<Action>();
                foreach (GameObject o in made) draw.Add((Action)Delegate.CreateDelegate(typeof(Action), o.GetComponent<MeGUIElement>(), typeof(MeGUIElement).GetMethod("OnUI", System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic)!));
                Vector2 before = MeGUIScreen.Size;
                void Build()
                {
                    Native.mg_draw_rect(0, 0, 800, 600, 0, 0x206040FF);
                    MeGUIScreen.Size = new Vector2(800, 600);
                    try { foreach (Action d in draw) d(); } finally { MeGUIScreen.Size = before; }
                    using (Ui.Free("code", 300, 100, 200)) if (Ui.Button("Code")) code++;
                }
                void Click(float x, float y) { Native.mg_input_mouse(x, y); Frame(Build); Frame(Build); Native.mg_input_button(0, 1); Frame(Build); Native.mg_input_button(0, 0); Frame(Build); Frame(Build); }
                for (int i = 0; i < 5; i++) Frame(Build);
                Color32[] p = Picture();
                Near(At(p, 400, 200), new Color32(0x20, 0x60, 0x40, 255)); // the game
                Near(At(p, 15, 15), new Color32(0x20, 0x60, 0x40, 255), 24); // beside the button there is no window, only its shadow
                Assert.AreNotEqual(new Color32(0x20, 0x60, 0x40, 255), At(p, 60, 35));
                Click(120, 38); Assert.AreEqual(1, clicks); Assert.IsTrue(Native.mg_wants_mouse() != 0);
                Click(400, 118); Assert.AreEqual(1, code);
                Click(768, 38); Assert.IsTrue(on && turn.on);
                Click(60, 571); Assert.AreNotEqual(-1f, value); Assert.AreEqual(value, slider.value);
                Click(700, 560); new MeGUIInput().KeyEvent(new Event { type = EventType.KeyDown, character = 'a' }); Frame(Build); Assert.AreEqual("a", typed);
                Native.mg_input_mouse(400, 200); Frame(Build); Frame(Build); Assert.IsTrue(Native.mg_wants_mouse() == 0, "the game gets the mouse beside them");
                button.offset = new Vector2(20, 120); Click(120, 38); Assert.AreEqual(1, clicks); Click(120, 138); Assert.AreEqual(2, clicks); // it moves
                string glass = ""; foreach (string t in Ui.Themes) if (glass.Length == 0 && t.Contains("liquid")) glass = t;
                Assert.IsNotEmpty(glass); Ui.Theme(glass); for (int i = 0; i < 5; i++) Frame(Build);
                p = Picture(); Near(At(p, 302, 325), new Color32(0x20, 0x60, 0x40, 255)); // no sheet of glass either
            }
            finally { foreach (GameObject o in made) UnityEngine.Object.DestroyImmediate(o); }
        }
        [Test] public void Clipboard()
        {
            string before = GUIUtility.systemCopyBuffer;
            try { GUIUtility.systemCopyBuffer = "Grüße"; Assert.AreEqual("Grüße", Ui.Str(MeGUIContext.Get())); }
            finally { GUIUtility.systemCopyBuffer = before; }
        }
        [Test] public void Keys() { Assert.AreEqual(65, MeGUIInput.KeyOf(KeyCode.A)); Assert.AreEqual(48, MeGUIInput.KeyOf(KeyCode.Alpha0)); Assert.AreEqual(257, MeGUIInput.KeyOf(KeyCode.Return)); Assert.AreEqual(0, MeGUIInput.KeyOf(KeyCode.None)); }
        [Test] public void EveryFunctionIsInTheLibrary()
        {
            foreach (Type t in new[] { typeof(Native), typeof(NativeSurfaces) }) foreach (var m in t.GetMethods(System.Reflection.BindingFlags.Static | System.Reflection.BindingFlags.Public | System.Reflection.BindingFlags.NonPublic))
                if ((m.Attributes & System.Reflection.MethodAttributes.PinvokeImpl) != 0) Assert.DoesNotThrow(() => System.Runtime.InteropServices.Marshal.Prelink(m), m.Name);
        }
    }
}
