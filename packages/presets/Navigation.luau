-- Made by tools/presets.mjs
return {
	{
		name = "Path and title",
		icon = "chevron-right",
		hint = "Where somebody is",
		form = false,
		text = [=[
megui form 1
form title="Path and title" size=420,95
crumbs crumbs at=0,0 size=420,0 items="Home\nProjects\nMeGUI" anchor=left,top,right value=2
label label at=0,40 size=420,0 text=MeGUI style=title anchor=left,top,right
label label2 at=0,77 size=420,0 text="Changed 5 minutes ago" style=dim anchor=left,top,right
]=],
	},
	{
		name = "Menu list",
		icon = "menu",
		hint = "Pages below each other",
		form = false,
		text = [=[
megui form 1
form title="Menu list" size=220,160
list list at=0,0 size=220,160 items="Overview\nProjects\nPeople\nSettings" icon=chevron-right anchor=left,top,right value=0
]=],
	},
	{
		name = "Icon menu",
		icon = "home",
		hint = "Buttons with a picture",
		form = false,
		text = [=[
megui form 1
form title="Icon menu" size=200,172
button home at=0,0 size=200,34 text=Home icon=home style=accent anchor=left,top,right
button search at=0,46 size=200,34 text=Search icon=search style=ghost anchor=left,top,right
button messages at=0,92 size=200,34 text=Messages icon=chat style=ghost anchor=left,top,right
button settings at=0,138 size=200,34 text=Settings icon=settings style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Three tabs",
		icon = "folder",
		hint = "A frame for three pages",
		form = false,
		text = [=[
megui form 1
form title="Three tabs" size=440,134
tabs tabs at=0,0 size=440,134 items="Overview\nDetails\nMore" anchor=left,top,right
  markdown markdown at=0,0 size=440,0 text="Put the **most important** things here." anchor=left,top,right
  table table at=0,0 size=440,90 page=1 items="Name | Value\nSize | 12 MB" anchor=left,top,right
  toggle something_else at=0,0 size=440,0 page=2 text="Something else" anchor=left,top,right
]=],
	},
	{
		name = "Steps with buttons",
		icon = "list-check",
		hint = "Where somebody is in a process",
		form = false,
		text = [=[
megui form 1
form title="Steps with buttons" size=440,100
steps steps at=0,0 size=440,0 items="Cart\nAddress\nPay\nDone" anchor=left,top,right value=1
button back at=0,66 size=214,34 text=Back icon=arrow-left
button next at=226,66 size=214,34 text=Next icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Keyboard help",
		icon = "keyboard",
		hint = "Which keys do what",
		form = false,
		text = [=[
megui form 1
form title="Keyboard help" size=300,166
card keys at=0,0 size=300,166 text=Keys icon=keyboard anchor=left,top,right
  keys find_anything at=0,0 size=272,0 text="Find anything" hint=Ctrl+K anchor=left,top,right
  keys save at=0,40 size=272,0 text=Save hint=Ctrl+S anchor=left,top,right
  keys undo at=0,80 size=272,0 text=Undo hint=Ctrl+Z anchor=left,top,right
]=],
	},
	{
		name = "Page numbers",
		icon = "layers",
		hint = "Through a long list",
		form = false,
		text = [=[
megui form 1
form title="Page numbers" size=340,60
pages pages at=0,0 size=340,0 max=24 anchor=left,top,right value=3
]=],
	},
	{
		name = "Stick for touch",
		icon = "gamepad",
		hint = "Moves something with a finger",
		form = false,
		text = [=[
megui form 1
form title="Stick for touch" size=170,170
joystick move at=0,0 size=170,170 text=Move anchor=left,top,right
]=],
	},
}
