-- Made by tools/presets.mjs
return {
	{
		name = "Save and cancel",
		icon = "check",
		hint = "Two buttons at the end of a form",
		form = false,
		text = [=[
megui form 1
form title="Save and cancel" size=320,60
button cancel at=0,0 size=154,34 text=Cancel
button save at=166,0 size=154,34 text=Save icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Yes, no, cancel",
		icon = "help",
		hint = "Three answers to a question",
		form = false,
		text = [=[
megui form 1
form title="Yes, no, cancel" size=380,60
button cancel at=0,0 size=118,34 text=Cancel style=ghost
button no at=130,0 size=118,34 text=No
button yes at=260,0 size=120,34 text=Yes icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Delete with a warning",
		icon = "trash",
		hint = "Says what happens before it does",
		form = false,
		text = [=[
megui form 1
form title="Delete with a warning" size=380,106
alert delete_3_files at=0,0 size=380,0 text="Delete 3 files?" hint="You cannot get them back." style=error anchor=left,top,right
button keep_them at=0,72 size=184,34 text="Keep them"
button delete at=196,72 size=184,34 text=Delete icon=trash style=danger anchor=left,top,right
]=],
	},
	{
		name = "Icon toolbar",
		icon = "wrench",
		hint = "Six small buttons in a row",
		form = false,
		text = [=[
megui form 1
form title="Icon toolbar" size=340,60
button file_plus at=0,0 size=46,34 icon=file-plus style=ghost
button folder at=58,0 size=46,34 icon=folder style=ghost
button save at=116,0 size=46,34 icon=save style=ghost
button copy at=174,0 size=46,34 icon=copy style=ghost
button clipboard at=232,0 size=46,34 icon=clipboard style=ghost
button trash at=290,0 size=50,34 icon=trash style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Player buttons",
		icon = "play",
		hint = "Back, play and next",
		form = false,
		text = [=[
megui form 1
form title="Player buttons" size=260,60
button skip_back at=0,0 size=78,34 icon=skip-back style=glass
button play at=90,0 size=78,34 icon=play style=accent
button skip_forward at=180,0 size=80,34 icon=skip-forward style=glass anchor=left,top,right
]=],
	},
	{
		name = "Back and next",
		icon = "arrow-right",
		hint = "For pages that follow each other",
		form = false,
		text = [=[
megui form 1
form title="Back and next" size=340,60
button back at=0,0 size=164,34 text=Back icon=arrow-left
button next at=176,0 size=164,34 text=Next icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Shining call",
		icon = "sparkles",
		hint = "One large button that wants to be clicked",
		form = false,
		text = [=[
megui form 1
form title="Shining call" size=280,74
button get_started at=0,0 size=280,44 text="Get started" icon=arrow-right style=accent effect=shine radius=22 anchor=left,top,right
label label at=0,56 size=280,0 text="Free for 14 days." style=dim anchor=left,top,right
]=],
	},
	{
		name = "Search bar",
		icon = "search",
		hint = "A search with a filter and a button",
		form = false,
		text = [=[
megui form 1
form title="Search bar" size=520,60
input input at=0,0 size=283,0 hint="What are you looking for?" style=search
combo combo at=295,0 size=141,0 items="Everything\nFiles\nPeople" value=0
button go at=448,0 size=72,34 text=Go style=accent anchor=left,top,right
]=],
	},
	{
		name = "Segments",
		icon = "sliders",
		hint = "One of three, side by side",
		form = false,
		text = [=[
megui form 1
form title=Segments size=320,60
segmented segmented at=0,0 size=320,0 items="Day\nWeek\nMonth" anchor=left,top,right value=1
]=],
	},
	{
		name = "Hold to delete",
		icon = "trash",
		hint = "Nobody presses it by accident",
		form = false,
		text = [=[
megui form 1
form title="Hold to delete" size=300,66
hold hold_to_delete at=0,0 size=300,0 text="Hold to delete" icon=trash style=danger anchor=left,top,right
label label at=0,48 size=300,0 text="Keep it pressed until the bar is full." style=dim anchor=left,top,right
]=],
	},
}
