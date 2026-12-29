' What $class$ does. How it looks is in $file$: double-click that file to draw it.
' To show it, write in Sub Main:  Call New $class$().Run()
Public Class $class$
    Public ReadOnly Property Form As MeGUI.Form = MeGUI.Form.Load(System.IO.Path.Combine(System.AppContext.BaseDirectory, "$path$"))

    ''' <summary>Shows the form until it is closed.</summary>
    Public Sub Run()
        Form.Run(AddressOf Frame)
    End Sub

    Private Sub Frame()
$calls$        ' [MeGUI calls] The designer adds a line above this one for each control that has a function.
    End Sub

$functions$    ' [MeGUI functions] The designer adds new functions above this line. Everything here is yours to change.
End Class
