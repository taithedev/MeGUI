"""Every kind of control, with docking and effects.

Run it:            python examples/showcase.py
Render to a file:  python examples/showcase.py --shot out.png --theme violet --page 1
"""
import argparse
import math
import random

import megui as ui

parser = argparse.ArgumentParser()
parser.add_argument("--shot")
parser.add_argument("--theme", default="ocean")
parser.add_argument("--back", default="nebula")
parser.add_argument("--page", type=int, default=0)
args = parser.parse_args()

PAGES = [("Training", "chart"), ("Notebook", "code"), ("Workspace", "layers")]
MODELS = [("resnet-small", 0.941, "done"), ("mixer-base", 0.927, "running"), ("conv-tiny", 0.894, "done"), ("mlp-wide", 0.812, "failed")]
LEVELS = {"done": "success", "running": "info", "failed": "error"}
SCRIPT = '''import megui as ui

# Your variables are the state
speed = 40
for _ in ui.run("Demo", 640, 480):
    with ui.window("Demo"), ui.content():
        speed = ui.slider("Speed", speed, 0, 100)
        if ui.button("Reset"):
            speed = 40
'''
rng = random.Random(4)
loss = [1.9 * math.exp(-i / 22) + 0.16 + rng.random() * 0.06 for i in range(80)]
epochs = [58, 66, 71, 77, 80, 84, 86, 89, 90, 92, 93, 94]

page, tab, find, script = PAGES[args.page][0], 0, "", SCRIPT
augment, schedule, mixed, resume, console = True, True, True, False, True
rate, batch, warmup, crop, optimizer = 0.35, 64, 5.0, (0.4, 1.0), 1
metrics, tint, stop_key = {"Loss", "Accuracy"}, (0.36, 0.56, 0.97, 1.0), ord("S")
picked = 0


def training() -> None:
    global augment, schedule, mixed, resume, rate, batch, warmup, crop, optimizer, metrics
    with ui.row(3):
        ui.stat("Accuracy", "94.1%", "+0.8%", "success", epochs)
        ui.stat("Loss", "0.182", "-0.03", "success", loss[30:])
        ui.stat("Time left", "12 min", "+2 min", "warning", loss[:40])
    with ui.columns(2):
        with ui.card("Loss", "chart"):
            ui.plot_line("loss", loss, 150)
        with ui.card("Runs", "layers"), ui.table("runs", ["Model", "Accuracy", "Status"]) as sort:
            runs = MODELS if sort.column is None else sorted(MODELS, key=lambda m: m[sort.column], reverse=sort.descending)
            for name, accuracy, status in runs:
                ui.table_row()
                ui.cell(name)
                ui.cell(f"{accuracy:.1%}")
                ui.cell(status.title(), LEVELS[status])
        ui.next_column()
        with ui.card("Optimizer", "sliders"):
            optimizer = ui.combo("Method", optimizer, ["SGD", "AdamW", "Lion"])
            rate = ui.slider("Learning rate", rate, 0, 1)
            batch = ui.slider_int("Batch size", batch, 1, 256)
            schedule = ui.toggle("Cosine schedule", schedule)
            with ui.settings() as is_open:
                if is_open:
                    warmup = ui.number("Warmup epochs", warmup, 1, 0, 50)
            mixed = ui.toggle("Mixed precision", mixed)
        with ui.card_toggle("Augmentation", "image", augment) as augment:
            crop = ui.range("Crop", *crop, 0, 1, "%.2f")
            metrics = ui.multi_combo("Report", metrics, ["Loss", "Accuracy", "Recall"])
        with ui.row(2):
            if ui.button("Train", "accent", "play"):
                ui.notify("success", "Training started", "Epoch 1 of 40.")
                ui.burst("sparks")
            ui.effect("shine")
            if ui.button("Stop", "danger", "stop"):
                ui.open_modal("stop")
    with ui.modal("stop", "Stop this run?") as is_open:
        if is_open:
            ui.muted("The last checkpoint is kept.")
            with ui.row(2):
                if ui.button("Keep going") or ui.button("Stop run", "danger"):
                    ui.close_popup()


def workspace() -> None:
    global console, picked, tint
    with ui.dock("main"):
        with ui.dock_panel("Samples", "image", size=0.5) as visible:
            if visible:
                area = ui.item("canvas", 0, 260)
                x, y = area.x + area.width / 2, area.y + area.height / 2
                ui.emission(0.9)
                for i in range(140):
                    turn, reach = i * 2.39996, 9.6 * math.sqrt(i) * ui.animate("grow", 1, 1, "back")
                    lit = 0.5 + 0.5 * math.sin(ui.time() * 2 - i * 0.12)
                    ui.draw_circle(x + math.cos(turn) * reach, y + math.sin(turn) * reach, 2 + 2 * lit, 0x5C8FF700 | int(70 + 185 * lit))
                ui.emission()
                ui.text_effect("140 samples, drawn from Python", "shimmer", 16)
        with ui.dock_panel("Records", "list", "left", 0.27) as visible:
            if visible:
                ui.muted("1,000,000 rows")
                for i in ui.rows("records", 0, 1_000_000, 30):
                    if ui.selectable(f"Record {i + 1:,}", i == picked):
                        picked = i
        with ui.dock_panel("Details", "info", "right", 0.28) as visible:
            if visible:
                ui.badge("Record", f"{picked + 1:,}")
                tint = ui.color("Tint", tint)
                ui.progress("Reviewed", 0.64)
        with ui.dock_panel_closable("Console", "terminal", console, "bottom", 0.26) as (visible, console):
            if visible:
                with ui.log("log"):
                    ui.log_line("info", "09:14:02", "Loaded 1,000,000 records")
                    ui.log_line("warning", "09:14:05", "3 records have no label")
                    ui.log_line("success", "09:14:11", "Checkpoint saved")


for frame in ui.run("MeGUI for Python", 1100, 760, system_frame=True, hidden=args.shot is not None):
    if frame == 0:
        ui.theme(args.theme)
        ui.bloom(0.6)
        ui.page_motion("up")
    if args.shot and frame == 60:
        ui.screenshot(args.shot)
    if args.shot and frame == 61:
        ui.quit()

    ui.background(args.back)
    with ui.window("Showcase", 960, 660):
        with ui.sidebar():
            ui.brand("NOVA", "MeGUI for Python", "planet")
            ui.nav_group("Lab")
            for name, icon in PAGES:
                page = ui.nav(name, icon, page, name)
            ui.sidebar_bottom()
            ui.profile("taithedev", "Pro plan")
        with ui.header():
            if page == "Training":
                tab = ui.tabs("tab", tab, ["Run", "Compare"])
            else:
                ui.title(page)
            ui.header_right()
            find = ui.search("search", find, "Search settings")
            if ui.window_controls():
                ui.quit()
        ui.filter(find)
        with ui.content():
            if page == "Training":
                training()
            elif page == "Notebook":
                script = ui.text_area("code", script, line_numbers=True, code=True)
            else:
                workspace()
        ui.filter()
        ui.footer("Nova Studio", "Draw calls: {}  |  Primitives: {}".format(*ui.stats()))
