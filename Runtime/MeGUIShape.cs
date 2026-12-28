// The shapes an interface can have in the world: how they are made, and where a ray meets them.
#nullable enable
using System.Collections.Generic;
using UnityEngine;

namespace MeGUI
{
    internal static class MeGUIShape
    {
        /// <summary>A quad goes from -0.5 to 0.5 and looks to -z. u goes to the right and v up, as in a texture.</summary>
        internal static Vector2? Flat(Vector3 from, Vector3 way, Vector2 size, bool beside, out float distance)
        {
            distance = 0;
            if (way.z <= 1e-6f || from.z > 0) return null; // from behind
            distance = -from.z / way.z;
            return Inside((from.x + way.x * distance) / size.x + .5f, (from.y + way.y * distance) / size.y + .5f, beside);
        }
        private static Vector2? Inside(float u, float v, bool beside) => beside ? new Vector2(Mathf.Clamp01(u), Mathf.Clamp01(v)) : u < 0 || u > 1 || v < 0 || v > 1 ? null : new Vector2(u, v);

        /// <summary>A part of a cylinder. The angle in radians: above 0 its sides come towards you, below 0 they go away. The middle stays where it is.</summary>
        internal static Vector2? Bent(Vector3 from, Vector3 way, Vector2 size, float angle, bool beside, out float distance)
        {
            distance = 0;
            float all = Mathf.Abs(angle), r = size.x / all, side = angle > 0 ? 1 : -1; // the middle of the circle is at z = -r * side
            float ox = from.x, oz = from.z + r * side, a = way.x * way.x + way.z * way.z, b = ox * way.x + oz * way.z, c = ox * ox + oz * oz - r * r, d = b * b - a * c;
            if (a < 1e-12f || d < 0) return null;
            float root = Mathf.Sqrt(d);
            for (int i = 0; i < 2; i++)
            {
                float t = (-b + (i == 0 ? -root : root)) / a;
                if (t < 0) continue;
                float x = ox + way.x * t, z = oz + way.z * t;
                if ((x * way.x + z * way.z) * side <= 0) continue; // from behind
                float u = Mathf.Atan2(x, z * side) / all + .5f;
                if (beside ? Mathf.Abs(u - .5f) * all > Mathf.PI * .5f + all * .5f : u < 0 || u > 1) continue;
                Vector2? at = Inside(u, (from.y + way.y * t) / size.y + .5f, beside);
                if (at == null) continue;
                distance = t;
                return at;
            }
            return null;
        }

        internal static void Build(Mesh mesh, Vector2 size, float angle)
        {
            float all = Mathf.Abs(angle), side = angle > 0 ? 1 : -1;
            bool flat = all < .001f;
            int n = flat ? 1 : Mathf.Clamp(Mathf.CeilToInt(all * Mathf.Rad2Deg / 3), 4, 120);
            var at = new Vector3[(n + 1) * 2]; var normal = new Vector3[at.Length]; var uv = new Vector2[at.Length]; var corner = new int[n * 6];
            for (int i = 0; i <= n; i++)
            {
                float u = (float)i / n, w = (u - .5f) * all, r = flat ? 0 : size.x / all;
                float x = flat ? (u - .5f) * size.x : r * Mathf.Sin(w), z = flat ? 0 : (r * Mathf.Cos(w) - r) * side;
                for (int k = 0; k < 2; k++)
                {
                    int j = i * 2 + k;
                    at[j] = new Vector3(x, (k - .5f) * size.y, z); uv[j] = new Vector2(u, k);
                    normal[j] = flat ? Vector3.back : new Vector3(-Mathf.Sin(w) * side, 0, -Mathf.Cos(w));
                }
                if (i == n) break;
                int q = i * 2, c = i * 6;
                corner[c] = q; corner[c + 1] = q + 1; corner[c + 2] = q + 2; corner[c + 3] = q + 2; corner[c + 4] = q + 1; corner[c + 5] = q + 3;
            }
            mesh.Clear();
            mesh.vertices = at; mesh.normals = normal; mesh.uv = uv; mesh.triangles = corner;
            mesh.RecalculateBounds();
        }

        internal static bool IsQuad(GameObject o, out Mesh? mesh)
        {
            mesh = o.TryGetComponent(out MeshFilter f) ? f.sharedMesh : null;
            return mesh == null || (mesh.vertexCount == 4 && mesh.bounds.size.z < 1e-4f);
        }

        // ---- any mesh: the picture is where its texture is ----

        private sealed class Kept { public Vector3[] At = null!; public Vector2[] Uv = null!; public int[] Corner = null!; }
        private static readonly Dictionary<Mesh, Kept?> _kept = new();
        internal static Vector2? Triangles(Mesh? mesh, Vector3 from, Vector3 way, out float distance)
        {
            distance = 0;
            if (mesh == null || !mesh.bounds.IntersectRay(new Ray(from, way))) return null;
            if (!_kept.TryGetValue(mesh, out Kept? m))
            {
                if (mesh.isReadable) m = new Kept { At = mesh.vertices, Uv = mesh.uv, Corner = mesh.triangles };
                if (m == null || m.Uv.Length != m.At.Length) { m = null; Debug.LogWarning($"MeGUI: the pointer does not work on the mesh \"{mesh.name}\". Switch on Read/Write in its import settings, and it needs texture coordinates.", mesh); }
                _kept[mesh] = m;
            }
            if (m == null) return null;
            Vector2? found = null;
            float nearest = float.MaxValue;
            for (int i = 0; i + 2 < m.Corner.Length; i += 3)
            {
                int a = m.Corner[i], b = m.Corner[i + 1], c = m.Corner[i + 2];
                Vector3 p = m.At[a], e1 = m.At[b] - p, e2 = m.At[c] - p, h = Vector3.Cross(way, e2);
                float det = Vector3.Dot(e1, h);
                if (det <= 1e-12f) continue; // from behind, or along it
                Vector3 s = from - p, q = Vector3.Cross(s, e1);
                float u = Vector3.Dot(s, h) / det, v = Vector3.Dot(way, q) / det, t = Vector3.Dot(e2, q) / det;
                if (u < 0 || v < 0 || u + v > 1 || t < 0 || t >= nearest) continue;
                nearest = t;
                Vector2 uv = m.Uv[a] * (1 - u - v) + m.Uv[b] * u + m.Uv[c] * v;
                found = new Vector2(uv.x - Mathf.Floor(uv.x), uv.y - Mathf.Floor(uv.y));
            }
            distance = found == null ? 0 : nearest;
            return found;
        }
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)] internal static void Forget() => _kept.Clear();
    }
}
