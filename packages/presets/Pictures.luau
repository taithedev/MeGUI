-- Made by tools/presets.mjs
return {
	{
		name = "Hero",
		icon = "image",
		hint = "A moving picture, large words and a button",
		form = false,
		text = [=[
megui form 1
form title=Hero size=560,318
effect effect at=0,0 size=560,180 anchor=left,top,right value=aurora
label label at=0,192 size=560,0 text="Make something great" style=gradient font=32 align=center anchor=left,top,right
label label2 at=0,254 size=560,0 text="A window that looks finished from the start." style=dim anchor=left,top,right
button see_how at=0,284 size=274,34 text="See how" icon=play
button start at=286,284 size=274,34 text=Start icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Space banner",
		icon = "planet",
		hint = "A galaxy with words below",
		form = false,
		text = [=[
megui form 1
form title="Space banner" size=480,206
effect effect at=0,0 size=480,150 anchor=left,top,right value=galaxy
label label at=0,162 size=480,0 text="Out there" style=shimmer font=28 align=center anchor=left,top,right
]=],
	},
	{
		name = "Picture row",
		icon = "gallery",
		hint = "Three moving pictures",
		form = false,
		text = [=[
megui form 1
form title="Picture row" size=480,110
effect effect at=0,0 size=152,110 value=ocean
effect effect2 at=164,0 size=152,110 value=sunset
effect effect3 at=328,0 size=152,110 anchor=left,top,right value=mountains
]=],
	},
	{
		name = "Logo and name",
		icon = "sparkles",
		hint = "For the top of a window",
		form = false,
		text = [=[
megui form 1
form title="Logo and name" size=300,109
icon sparkles at=0,0 size=300,56 icon=sparkles style=accent anchor=left,top,right
label label at=0,68 size=300,0 text="Your app" style=gradient font=26 align=center anchor=left,top,right
]=],
	},
	{
		name = "Team",
		icon = "users",
		hint = "Four people with what they do",
		form = false,
		text = [=[
megui form 1
form title=Team size=460,100
avatar ada at=0,0 size=224,0 text=Ada hint=Idea style=online
avatar linus at=236,0 size=224,0 text=Linus hint=Code style=online anchor=left,top,right
avatar grace at=0,56 size=224,0 text=Grace hint=Design style=away
avatar alan at=236,56 size=224,0 text=Alan hint=Tests style=busy anchor=left,top,right
]=],
	},
	{
		name = "Questions and answers",
		icon = "help",
		hint = "Click a question to see its answer",
		form = false,
		text = [=[
megui form 1
form title="Questions and answers" size=440,209
label label at=0,0 size=440,0 text=Questions style=title anchor=left,top,right
faq faq at=0,37 size=440,0 items="Is it free? | Yes, for as long as you like.\nCan I use it at work? | Yes, you can.\nWhere are my files? | On your computer." anchor=left,top,right value=0
]=],
	},
}
