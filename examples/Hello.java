import static megui.UI.*;

public class Hello {
    static boolean enabled = true;
    static double volume = 0.6;

    public static void main(String[] args) {
        run("Hello MeGUI", 460, 380, () -> window("Hello", () -> content(() -> {
            enabled = cardToggle("Sound", "volume", enabled, () -> {
                volume = slider("Volume", volume, 0, 1);
            });
            if (button("Say hello", Style.ACCENT)) {
                toast(Level.SUCCESS, "Hello!", "It works.");
                burst("confetti");
            }
        })));
    }
}
