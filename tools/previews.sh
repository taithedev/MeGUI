#!/bin/sh
# Renders every image in docs/previews. Usage: tools/previews.sh <folder with the example programs>
b="$1"; o="$(dirname "$0")/../docs/previews"; s="$b/megui_showcase"
"$s" --shot "$o/ocean.png" --theme ocean &
"$s" --shot "$o/violet.png" --theme violet --layout 1 --back lights --effect snow &
"$s" --shot "$o/rose.png" --theme rose --page 1 --back silk &
"$s" --shot "$o/frost.png" --theme frost --page 1 --back silk &
wait
"$s" --shot "$o/crimson.png" --theme crimson --layout 2 --page 3 --back silk --effect particles --click 600,300 &
"$s" --shot "$o/eclipse.png" --theme eclipse --back stars --effect eclipse &
"$s" --shot "$o/emerald.png" --theme emerald --page 2 --back particles --size 1100x790 &
"$s" --shot "$o/light.png" --theme light --click 820,187 &
wait
"$s" --shot "$o/color.png" --theme violet --click 605,406 &
"$s" --shot "$o/loader.png" --theme lunar --loader 2.8 --size 760x480 &
"$s" --shot "$o/updates.png" --theme ocean --loader 0.6 --back silk --size 760x480 &
"$b/megui_editor" --shot "$o/editor.png" &
wait
"$s" --shot "$o/look.png" --theme ocean --page 4 --look "theme nord;color accent #E08E45FF" --size 1100x860 &
"$s" --shot "$o/nord.png" --theme nord --page 1 --back silk &
"$s" --shot "$o/cyber.png" --theme cyber --layout 1 --back grid &
wait
"$b/megui_editor" --shot "$o/docking.png" --drag &
"$s" --shot "$o/motion.png" --theme violet --page 5 --back waves --frames 100 &
"$s" --shot "$o/grid.png" --theme ocean --page 2 --back grid &
"$s" --shot "$o/burst.png" --theme ocean --page 5 --back grid --click 337,455 --frames 62 &
wait
"$b/megui_studio" --shot "$o/nodes.png" 0 violet &
"$b/megui_studio" --shot "$o/timeline.png" 1 graphite &
"$b/megui_studio" --shot "$o/charts.png" 2 emerald &
"$b/megui_studio" --shot "$o/table.png" 3 ocean &
wait
"$b/megui_studio" --shot "$o/notes.png" 4 light &
"$b/megui_studio" --shot "$o/palette.png" 2 rose 0 0 0 "o" &
wait
"$b/megui_liquid" --shot "$o/glass.png" 1 liquid flow &
"$b/megui_liquid" --shot "$o/liquid.png" 0 liquid flow &
"$b/megui_liquid" --shot "$o/sounds.png" 2 liquid flow &
"$b/megui_liquid" --shot "$o/icons.png" 3 liquid flow &
"$b/megui_liquid" --shot "$o/styles.png" 4 "liquid light" flow &
"$b/megui_liquid" --shot "$o/liquid-light.png" 0 "liquid light" flow &
wait
# windows.png: "megui_editor --shot app.png --windows" writes app.png and app-1.png, put together on a background by hand.
