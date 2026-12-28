#nullable enable
using System;
using UnityEngine;

namespace MeGUI
{
    /// <summary>
    /// An interface in the world, with a size in meters: flat or bent like a cockpit, standing still or turning to the player. Put a form onto the same object.
    /// It makes its own mesh and has a <see cref="MeGUISurface"/> for everything else.
    /// </summary>
    [ExecuteAlways, DefaultExecutionOrder(31000), RequireComponent(typeof(MeshFilter), typeof(MeshRenderer), typeof(MeGUISurface)), AddComponentMenu("MeGUI/Panel in the world")]
    public sealed class MeGUIPanel : MonoBehaviour
    {
        public enum Facing { [InspectorName("Stays as it is")] Fixed, [InspectorName("Turns to the camera")] Camera, [InspectorName("Turns to the camera, but stays upright")] Upright }

        [Tooltip("In meters.")] public Vector2 size = new(1.6f, 1);
        [Tooltip("How sharp it is, and how small everything on it: pixels for one meter."), Range(100, 4000)] public float pixelsPerMeter = 640;
        [Tooltip("In degrees. Above 0 the sides come towards you, below 0 they go away."), Range(-340, 340)] public float bend;
        public Facing facing;
        [Tooltip("In meters. From farther away it is not seen, and it fades before. 0 is never. It has to be transparent to fade."), Min(0)] public float hiddenBeyond;
        [Tooltip("In meters. From farther away it grows, so that it stays readable. 0 is never."), Min(0)] public float growsBeyond;

        private Mesh? _mesh;
        private (Vector2, float) _built;
        private Vector3 _scale;
        private MeshRenderer _shown = null!;
        private MeGUISurface _surface = null!;

        private void OnEnable()
        {
            _shown = GetComponent<MeshRenderer>(); _surface = GetComponent<MeGUISurface>(); _scale = transform.localScale;
            Build();
        }
        private void OnDisable()
        {
            if (Application.isPlaying) { transform.localScale = _scale; _shown.enabled = true; }
            Kill(ref _mesh); Kill(ref _preview);
            _built = default;
        }
        private static void Kill<T>(ref T? o) where T : UnityEngine.Object { if (o != null) { if (Application.isPlaying) Destroy(o); else DestroyImmediate(o); } o = null; }

        private Vector2 Size => new(Mathf.Max(.01f, size.x), Mathf.Max(.01f, size.y));
        private float Angle => bend * Mathf.Deg2Rad;
        private bool IsFlat => Mathf.Abs(bend) < .1f;
        private void Build()
        {
            if (_mesh != null && _built == (size, bend)) return;
            if (_mesh == null) _mesh = new Mesh { name = "MeGUI panel", hideFlags = HideFlags.HideAndDontSave };
            MeGUIShape.Build(_mesh, Size, IsFlat ? 0 : Angle);
            _built = (size, bend);
            GetComponent<MeshFilter>().sharedMesh = _mesh;
        }
        internal void Give(MeGUISurface surface)
        {
            Vector2 s = Size;
            float sharp = Mathf.Min(pixelsPerMeter, 4096 / Mathf.Max(s.x, s.y)); // more is no use and fills the memory
            surface.width = Mathf.Max(64, Mathf.RoundToInt(s.x * sharp)); surface.height = Mathf.Max(64, Mathf.RoundToInt(s.y * sharp));
        }
        internal Vector2? Meet(Vector3 from, Vector3 way, bool beside, out float distance)
        {
            distance = 0;
            if (Application.isPlaying && _shown != null && !_shown.enabled) return null;
            return IsFlat ? MeGUIShape.Flat(from, way, Size, beside, out distance) : MeGUIShape.Bent(from, way, Size, Angle, beside, out distance);
        }

        private void LateUpdate() // before the surfaces are drawn, and after the camera has moved
        {
            Build();
            if (!Application.isPlaying) { Preview(); return; }
            Camera? c = _surface.view != null ? _surface.view : Camera.main;
            if (c == null) return;
            Face(c.transform);
        }
        internal void Face(Transform eye)
        {
            Vector3 way = transform.position - eye.position;
            float far = way.magnitude;
            if (facing == Facing.Upright) way.y = 0;
            if (facing != Facing.Fixed && way.sqrMagnitude > 1e-6f) transform.rotation = Quaternion.LookRotation(way, facing == Facing.Upright ? Vector3.up : eye.up);
            if (growsBeyond > 0) transform.localScale = _scale * Mathf.Max(1, far / growsBeyond);
            if (hiddenBeyond > 0) { _shown.enabled = far < hiddenBeyond; _surface.Opacity = Mathf.Clamp01((hiddenBeyond - far) / (hiddenBeyond * .15f)); }
            else if (!_shown.enabled) { _shown.enabled = true; _surface.Opacity = 1; }
        }

        // ---- in the Scene window, while the game does not run ----

        /// <summary>The editor makes a picture of the form.</summary>
        internal static Func<MeGUISurface, Texture?>? Picture;
        private Material? _preview;
        private void Preview()
        {
            if (_surface.keepMaterial) return;
            if (_preview == null)
            {
                Shader s = Resources.Load<Shader>("MeGUISurface");
                if (s == null) return;
                _preview = new Material(s) { name = "MeGUI panel", hideFlags = HideFlags.HideAndDontSave };
            }
            if (_shown.sharedMaterial != _preview) _shown.sharedMaterial = _preview;
            Give(_surface);
            _preview.mainTexture = Picture?.Invoke(_surface);
            MeGUISurface.Dress(_preview, _surface.transparent, _surface.alwaysInFront);
        }
    }
}
