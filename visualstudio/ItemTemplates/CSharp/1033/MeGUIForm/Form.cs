// What $class$ does. How it looks is in $file$: double-click that file to draw it.
// To show it, write in Program.cs:  new $namespace$.$class$().Run();
namespace $namespace$
{
    public class $class$
    {
        public MeGUI.Form Form { get; } = MeGUI.Form.Load(System.IO.Path.Combine(System.AppContext.BaseDirectory, @"$path$"));

        /// <summary>Shows the form until it is closed.</summary>
        public void Run() => Form.Run(Frame);

        private void Frame()
        {
$calls$            // [MeGUI calls] The designer adds a line above this one for each control that has a function.
        }

$functions$        // [MeGUI functions] The designer adds new functions above this line. Everything here is yours to change.
    }
}
