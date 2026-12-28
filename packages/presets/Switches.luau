-- Made by tools/presets.mjs
return {
	{
		name = "Quick settings",
		icon = "sliders",
		hint = "Four tiles, as on a phone",
		form = false,
		text = [=[
megui form 1
form title="Quick settings" size=420,136
tile wi_fi at=0,0 size=204,0 text=Wi-Fi hint=Home icon=wifi value=true
tile bluetooth at=216,0 size=204,0 text=Bluetooth hint=Off icon=bluetooth anchor=left,top,right
tile quiet at=0,74 size=204,0 text=Quiet hint="Until 7:00" icon=moon value=true
tile plane_mode at=216,74 size=204,0 text="Plane mode" hint=Off icon=plane anchor=left,top,right
]=],
	},
	{
		name = "Switch list",
		icon = "toggle-on",
		hint = "Four settings below each other",
		form = false,
		text = [=[
megui form 1
form title="Switch list" size=320,148
toggle notifications at=0,0 size=320,0 text=Notifications anchor=left,top,right value=true
toggle sounds at=0,40 size=320,0 text=Sounds anchor=left,top,right value=true
toggle updates at=0,80 size=320,0 text=Updates anchor=left,top,right
toggle dark_mode at=0,120 size=320,0 text="Dark mode" anchor=left,top,right value=true
]=],
	},
	{
		name = "Volume group",
		icon = "volume",
		hint = "Three sliders in a card",
		form = false,
		text = [=[
megui form 1
form title="Volume group" size=320,196
card sound at=0,0 size=320,196 text=Sound icon=volume anchor=left,top,right
  slider everything at=0,0 size=292,0 text=Everything min=0 max=100 format="%.0f%%" anchor=left,top,right value=80
  slider music at=0,50 size=292,0 text=Music min=0 max=100 format="%.0f%%" anchor=left,top,right value=50
  slider effects at=0,100 size=292,0 text=Effects min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
]=],
	},
	{
		name = "Synth knobs",
		icon = "disc",
		hint = "Four knobs in a row",
		form = false,
		text = [=[
megui form 1
form title="Synth knobs" size=440,162
card filter at=0,0 size=440,162 text=Filter icon=wave-sine anchor=left,top,right
  knob cutoff at=0,0 size=94,0 text=Cutoff value=64
  knob peak at=106,0 size=94,0 text=Peak value=20
  knob attack at=212,0 size=94,0 text=Attack value=8
  knob release at=318,0 size=94,0 text=Release anchor=left,top,right value=45
]=],
	},
	{
		name = "Permissions",
		icon = "shield",
		hint = "What an app may do",
		form = false,
		text = [=[
megui form 1
form title=Permissions size=340,206
card it_may_use at=0,0 size=340,206 text="It may use" icon=shield anchor=left,top,right
  toggle camera at=0,0 size=312,0 text=Camera anchor=left,top,right
  toggle microphone at=0,40 size=312,0 text=Microphone anchor=left,top,right value=true
  toggle place at=0,80 size=312,0 text=Place anchor=left,top,right
  toggle contacts at=0,120 size=312,0 text=Contacts anchor=left,top,right
]=],
	},
	{
		name = "Choose a size",
		icon = "maximize",
		hint = "Small, medium or large",
		form = false,
		text = [=[
megui form 1
form title="Choose a size" size=300,60
label label at=0,0 size=300,0 text=Size anchor=left,top,right
chips chips at=0,31 size=300,0 items="S\nM\nL\nXL" anchor=left,top,right value=1
]=],
	},
}
