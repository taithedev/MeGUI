// How lists of numbers are passed. .NET Framework has no spans without another package, so it takes arrays.
#if NETFRAMEWORK
global using Floats = float[];
global using Points = System.Numerics.Vector2[];
global using Bytes = byte[];
global using FloatSpan = float[];
global using BoolSpan = bool[];
#else
global using Floats = System.ReadOnlySpan<float>;
global using Points = System.ReadOnlySpan<System.Numerics.Vector2>;
global using Bytes = System.ReadOnlySpan<byte>;
global using FloatSpan = System.Span<float>;
global using BoolSpan = System.Span<bool>;
#endif
