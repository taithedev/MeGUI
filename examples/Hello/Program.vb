Imports MeGUI

Module Program
    Dim enabled As Boolean = True
    Dim volume As Single = 0.6F
    Dim name As String = ""

    Sub Main()
        Ui.Run("Hello MeGUI", 460, 380, AddressOf Frame)
    End Sub

    Sub Frame()
        Using Ui.Window("Hello")
            Using Ui.Header()
                Ui.Title("Hello MeGUI", "Your first window")
                Ui.HeaderRight()
                Ui.WindowControls()
            End Using
            Using Ui.Content()
                Using Ui.Card("Sound", "volume", enabled)
                    Ui.Slider("Volume", volume, 0F, 1F)
                End Using
                Using Ui.Card("Profile", "user")
                    Ui.Input("Name", name, "Type your name")
                    If Ui.Button("Say hello", ButtonStyle.Accent) Then
                        Ui.Notify(Level.Success, "Hello!", If(name = "", "Nice to meet you.", name))
                    End If
                End Using
            End Using
        End Using
    End Sub
End Module
