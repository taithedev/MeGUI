namespace MeGUI

open System

/// A date without a time. Before .NET 6 there is only DateTime.
#if NET8_0_OR_GREATER
type Day = DateOnly
#else
type Day = DateTime
#endif

/// A part of the page, such as a window or a card. What belongs into it stands in braces:
/// ui.card("Sound", "volume") { volume <- ui.slider("Volume", volume, 0f, 1f) }
/// A part that is closed, such as a popup, skips what is in it.
[<Sealed>]
type Part<'T>(run: (unit -> unit) -> 'T) =
    member _.Zero() = ()
    member _.Delay(body: unit -> unit) = body
    member _.Combine((), rest: unit -> unit) = rest ()
    member _.For(items: seq<'a>, body: 'a -> unit) = for item in items do body item
    member _.While(on: unit -> bool, body: unit -> unit) = while on () do body ()
    member _.Using(it: 'a, body: 'a -> unit) = try body it finally (match box it with :? IDisposable as d -> d.Dispose() | _ -> ())
    member _.TryFinally(body: unit -> unit, after: unit -> unit) = try body () finally after ()
    member _.TryWith(body: unit -> unit, handler: exn -> unit) = try body () with e -> handler e
    member _.Run(body: unit -> unit) = run body
