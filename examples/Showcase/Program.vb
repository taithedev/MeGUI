' Pages, charts, the controls of 1.13 and a preset, in Visual Basic.
Imports MeGUI

Module Program
    Enum Page
        Home
        Controls
        Games
        Form
        Look
    End Enum
    Enum Season
        Spring
        Summer
        Autumn
        Winter
    End Enum

    Dim current As Page = Page.Home
    Dim started, more As Boolean
    Dim music, wifi As Boolean
    Dim volume As Single = 0.6F, near As Single = 20, far As Single = 80, life As Single = 80
    Dim name As String = "Nova", code As String = "", secret As String = "", background As String = "aurora"
    Dim time As Season = Season.Summer
    Dim view As Integer = 1, slot As Integer = 0, question As Integer = -1, stars As Integer = 4
    ReadOnly visitors As Single() = {12, 18, 14, 25, 31, 28, 40}
    Dim account As MeGUI.Form

    Sub Main()
        music = True
        wifi = True
        account = MeGUI.Form.Parse("account", Ui.Presets.First(Function(p) p.Name = "Create an account").Text)
        Ui.Run("MeGUI for Visual Basic", 1000, 680, AddressOf Frame)
    End Sub

    Sub Frame()
        If Not started Then
            started = True
            Ui.Theme("emerald")
            Ui.PageMotion(Motion.Up)
        End If
        Ui.Background(background)
        Using Ui.Window("Showcase")
            Using Ui.Sidebar()
                Ui.Brand("MeGUI", "for Visual Basic", "planet")
                Ui.Nav("Home", "home", current, Page.Home)
                Ui.Nav("Controls", "sliders", current, Page.Controls)
                Ui.Nav("Games", "gamepad", current, Page.Games)
                Ui.Nav("A form", "layout", current, Page.Form)
                Ui.Nav("Look", "palette", current, Page.Look)
            End Using
            Using Ui.Header()
                Ui.Title(current.ToString())
                Ui.HeaderRight()
                Ui.WindowControls()
            End Using
            Using Ui.Content()
                Select Case current
                    Case Page.Home : Home()
                    Case Page.Controls : Controls()
                    Case Page.Games : Games()
                    Case Page.Form : account.Show()
                    Case Page.Look : Look()
                End Select
            End Using
        End Using
        For Each control In account.Events
            If account.Gives(control) = "click" Then Ui.Notify(Level.Success, control & " was clicked")
        Next
    End Sub

    Sub Home()
        Using Ui.Row(3)
            Ui.Stat("Visitors", "1,284", "+12%")
            Ui.Stat("Sales", "$3,120", "+4%")
            Ui.Stat("Errors", "3", "-2", Level.Warning)
        End Using
        Using Ui.Card("This week", "chart")
            Ui.PlotLine("visitors", visitors, 0, 0, 200)
        End Using
    End Sub

    Sub Controls()
        Using Ui.Columns(2)
            Using Ui.Card("Sound", "volume")
                Ui.Toggle("Music", music)
                Ui.Slider("Volume", volume, 0F, 1F)
                Ui.Range("Distance", near, far, 0, 100)
                Using part = Ui.Fold("More options", more)
                    If part.Open Then Ui.Rating("Quality", stars)
                End Using
            End Using
            Ui.NextColumn()
            Using Ui.Card("You", "user")
                Ui.Input("Name", name)
                Ui.Combo("Season", time)
                Ui.Segmented("View", view, "Day", "Week", "Month")
                Ui.Pin("Code", code, 4)
                Ui.Password("New password", secret)
                Ui.Tile("Wi-Fi", "wifi", wifi, "Home")
            End Using
        End Using
    End Sub

    Sub Games()
        Using Ui.Columns(2)
            Using Ui.Card("Player", "gamepad")
                Ui.Health("Health", life)
                Ui.Slots("Bag", {"sword", "heart", "", "key"}, slot, 4, {1, 5, 0, 2})
                If Ui.Hold("Hold to take damage", "zap") Then life = Math.Max(0, life - 15)
            End Using
            Ui.NextColumn()
            Using Ui.Card("Skills", "star")
                Ui.Radar("Skills", {"Speed", "Power", "Luck", "Mind", "Craft"}, New Single() {8, 5, 3, 9, 6})
                Ui.Faq("Help", {"How do I save?", "Can I trade?"}, {"It happens on its own.", "At the harbor."}, question)
            End Using
        End Using
    End Sub

    Sub Look()
        Using Ui.Card("Look", "palette")
            Ui.Look()
            Ui.BackgroundPicker("Background", background)
        End Using
    End Sub
End Module
