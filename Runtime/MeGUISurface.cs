#nullable enable
using UnityEngine;

namespace MeGUI
{
    /// <summary>
    /// Shows the interface on an object in the scene instead of the screen: a terminal, a door panel, a television. Put it on a Quad (3D Object > Quad).
    /// The mouse works on it. When the game holds the mouse in the middle, as shooters do, what you look at is where it points.
    /// </summary>
    [RequireComponent(typeof(Renderer)), AddComponentMenu("MeGUI/Surface")]
    public sealed class MeGUISurface : MonoBehaviour
    {
        [Tooltip("In pixels. The quad should have the same proportions."), Min(64)] public int width = 1024;
        [Min(64)] public int height = 640;
        [Tooltip("Size of everything on it."), Range(.5f, 4)] public float scale = 1;
        [Tooltip("From farther away it does not react.")] public float reach = 5;
        [Tooltip("Empty: the main camera.")] public Camera? view;
        [Tooltip("How much it shines."), Range(0, 4)] public float brightness = 1;
        [Tooltip("The object keeps its material, and gets the picture as the main texture. For shaders of your own, and for the High Definition pipeline.")] public bool keepMaterial;

        private RenderTexture? _texture;
        private float _before;
        private Material? _material;
        /// <summary>The picture, for a material of your own.</summary>
        public RenderTexture? Texture => _texture;

        private void OnEnable()
        {
            if (MeGUIScreen.Target != null) { Debug.LogWarning("MeGUI: there can be one Surface at a time.", this); enabled = false; return; }
            _texture = new RenderTexture(width, height, 0, RenderTextureFormat.ARGB32) { name = "MeGUI surface", useMipMap = true, autoGenerateMips = true, filterMode = FilterMode.Trilinear, anisoLevel = 8 };
            _texture.Create();
            Renderer shown = GetComponent<Renderer>();
            Shader screen = Resources.Load<Shader>("MeGUISurface");
            if (!keepMaterial && screen != null) shown.sharedMaterial = _material = new Material(screen) { name = "MeGUI surface" };
            else _material = shown.material; // a copy of its own
            _material.mainTexture = _texture;
            if (_material.HasProperty("_Brightness")) _material.SetFloat("_Brightness", brightness);
            _before = MeGUIScreen.Scale;
            MeGUIScreen.Target = _texture; MeGUIScreen.Pointer = Point; MeGUIScreen.Scale = scale;
        }
        private void OnDisable()
        {
            if (_texture == null) return;
            if (MeGUIScreen.Target == _texture) { MeGUIScreen.Target = null; MeGUIScreen.Pointer = null; MeGUIScreen.Scale = _before; }
            _texture.Release(); Destroy(_texture); _texture = null;
            if (_material != null) Destroy(_material);
        }

        private Vector2? Point()
        {
            Camera? c = view != null ? view : Camera.main;
            if (c == null) return null;
            Vector2 at = Cursor.lockState == CursorLockMode.Locked ? new Vector2(c.pixelRect.center.x, c.pixelRect.center.y) : MeGUIInput.Mouse;
            return Hit(c.ScreenPointToRay(at));
        }
        /// <summary>Where a ray meets it, in its pixels from the top left. For lasers and hands in VR: <c>MeGUIScreen.Pointer = () => surface.Hit(ray);</c></summary>
        public Vector2? Hit(Ray ray)
        {
            Vector3 from = transform.InverseTransformPoint(ray.origin), way = transform.InverseTransformVector(ray.direction); // a quad goes from -0.5 to 0.5 and looks to -z
            if (way.z <= 1e-6f || from.z > 0) return null; // from behind
            float t = -from.z / way.z;
            if (t > reach) return null;
            float u = from.x + way.x * t + .5f, v = from.y + way.y * t + .5f;
            return u < 0 || u > 1 || v < 0 || v > 1 ? null : new Vector2(u * width, (1 - v) * height);
        }
    }
}
