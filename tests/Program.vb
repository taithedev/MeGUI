' Tests without a window: dotnet run --project tests
Imports System.Numerics
Imports System.Runtime.InteropServices
Imports MeGUI

Module Program
    Dim checks, failed As Integer
    Dim ison As Boolean, more As Boolean
    Dim volume As Single = 5, low As Single = 2, high As Single = 8
    Dim text As String = "héllo €", code As String = "12", secret As String = "abc"
    Dim pick As Integer = 1, part As Integer = 1, slot As Integer = 1, asked As Integer = -1, hour As Integer = 9, minute As Integer = 30, inside As Integer
    Dim mask As UInteger = 3
    Dim fruit As Fruits = Fruits.Banana
    Dim day As New DateOnly(2026, 12, 24)
    Dim stick As Vector2
    Dim rect As Vector4
    Enum Fruits
        Apple
        Banana
        Cherry
    End Enum

    <DllImport("megui_native")>
    Private Function mg_embed_init(options As IntPtr) As Integer
    End Function
    Sub Check(ok As Boolean, what As String)
        checks += 1
        If Not ok Then
            failed += 1
            Console.WriteLine("  FAILED " & what)
        End If
    End Sub
    Sub Page(Optional times As Integer = 1)
        For i = 1 To times
            Native.mg_frame_begin(800, 900, 1, 1.0F / 60)
            Using Ui.Window("W", 600, 880)
            Using Ui.Content()
                Using Ui.Card("Card ä", "home")
                    Ui.Item("mark", 0, 10, rect)
                    Ui.Toggle("Toggle", ison)
                    Ui.Slider("Slider", volume, 0F, 10F)
                    Ui.Input("Text", text)
                    Ui.Combo("Fruit", fruit)
                    Ui.Combo("Items", pick, "a", "b", "c")
                    Ui.MultiCombo("Many", mask, "a", "b", "c")
                    Ui.Range("Range", low, high, 0, 10)
                    Ui.Date("Day", day)
                End Using
                Ui.Segmented("Size", part, "S", "M", "L")
                Ui.Pin("Code", code, 4)
                Ui.Password("Password", secret)
                Ui.Clock("Time", hour, minute)
                Ui.Joystick("Move", stick)
                Ui.Faq("Help", {"How?", "Why?"}, {"Like this", "Because"}, asked)
                Ui.Slots("Bag", {"sword", "", "heart"}, slot, 0, {1, 0, 5})
                Dim count As Single = 3, turn As Single = 20, liked = True, listens = False, chosen = 2
                Check(Not Ui.Stepper("Count", count, 0, 9) AndAlso Not Ui.Like("Like", liked, 4) AndAlso Not Ui.Wheel("Wheel", {"a", "b", "c"}, chosen) AndAlso Not Ui.Model("Body", ModelShape.Gem, turn), "new controls")
                Check(count = 3 AndAlso turn = 20 AndAlso liked AndAlso chosen = 2 AndAlso Not Ui.MicrophoneButton("Mic", listens) AndAlso Not Ui.Voice("Ada", "", 0, VoiceStyle.Orb), "nobody speaks")
                Using Ui.Mask(MaskShape.Star, 20, Sides.Left)
                    Ui.Muted("Cut")
                End Using
                Ui.Radar("Skills", {"Speed", "Power", "Luck"}, New Single() {3, 5, 2})
                Ui.Donut("Parts", 120, ("A", 2), ("B", 1))
                Using fold = Ui.Fold("More", more)
                    If fold.Open Then inside += 1
                End Using
                Using popup = Ui.Popup("never")
                    If popup.Open Then inside += 100
                End Using
            End Using
            End Using
            Native.mg_frame_end()
        Next
    End Sub

    Function Main() As Integer
        Check(mg_embed_init(IntPtr.Zero) = 1, "starts without a window")
        Check(Ui.Version = "1.14.0" AndAlso Ui.Themes.Count = 316 AndAlso Ui.Backgrounds.Count = 182 AndAlso Ui.Icons.Count() = 913, "names")
        Page(30)
        Check(Not ison AndAlso volume = 5 AndAlso text = "héllo €" AndAlso fruit = Fruits.Banana AndAlso pick = 1 AndAlso mask = 3 AndAlso low = 2 AndAlso high = 8 AndAlso day = New DateOnly(2026, 12, 24), "drawing changes nothing")
        Check(part = 1 AndAlso code = "12" AndAlso secret = "abc" AndAlso hour = 9 AndAlso minute = 30 AndAlso asked = -1 AndAlso slot = 1 AndAlso stick = Vector2.Zero, "nor do the new controls")
        Check(Ui.Primitives > 100 AndAlso inside = 0, "something was drawn, and closed parts were not")
        Native.mg_input_mouse(rect.X + 20, rect.Y + 29)
        Page()
        Native.mg_input_button(0, 1)
        Page()
        Native.mg_input_button(0, 0)
        Page()
        Check(ison, "a click on the switch comes back")
        more = True
        Page(30)
        Check(more AndAlso inside > 0, "an open part shows what is in it")
        Check(Ui.Presets.Count = 200 AndAlso Ui.Soundtracks.Count = 43, "presets and music")
        Dim form = MeGUI.Form.Parse("f", "megui form 1
form title=T size=300,200
button go at=0,0 size=100,30 text=Go
input who at=0,40 size=200,0 text=Name value=Nova
")
        Check(form.Text("who") = "Nova" AndAlso Not form.Event("go") AndAlso form.Set("who", "Ada") AndAlso form.Text("who") = "Ada", "a form")
        Check(Ui.ParseTheme("mine", Ui.ThemeText) AndAlso Ui.Themes.Contains("mine"), "themes")
        Console.WriteLine($"{checks} checks, {failed} failed")
        Return If(failed = 0, 0, 1)
    End Function
End Module
