"""Run it: python examples/hello.py"""
import megui as ui

enabled, volume = True, 0.6

for _ in ui.run("Hello MeGUI", 460, 380):
    with ui.window("Hello"), ui.content():
        with ui.card_toggle("Sound", "volume", enabled) as enabled:
            volume = ui.slider("Volume", volume, 0, 1)
        if ui.button("Say hello", "accent"):
            ui.notify("success", "Hello!", "It works.")
            ui.burst("confetti")
