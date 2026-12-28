-- Made by tools/presets.mjs
return {
	{
		name = "Four messages",
		icon = "info",
		hint = "Info, success, warning and error",
		form = false,
		text = [=[
megui form 1
form title="Four messages" size=400,276
alert good_to_know at=0,0 size=400,0 text="Good to know" hint="A new version is ready." style=info anchor=left,top,right
alert saved at=0,72 size=400,0 text=Saved hint="Everything is in the cloud." style=success anchor=left,top,right
alert almost_full at=0,144 size=400,0 text="Almost full" hint="Only 2 GB are left." style=warning anchor=left,top,right
alert no_connection at=0,216 size=400,0 text="No connection" hint="Look at your network." style=error anchor=left,top,right
]=],
	},
	{
		name = "Cookie question",
		icon = "cookie",
		hint = "Asks before it stores something",
		form = false,
		text = [=[
megui form 1
form title="Cookie question" size=420,124
card cookies at=0,0 size=420,124 text=Cookies icon=cookie anchor=left,top,right
  markdown markdown at=0,0 size=392,0 text="We only store what is needed. You decide about the rest." anchor=left,top,right
  button only_what_is_needed at=0,32 size=190,34 text="Only what is needed"
  button allow_all at=202,32 size=190,34 text="Allow all" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Nothing here",
		icon = "inbox",
		hint = "For empty pages and lists",
		form = false,
		text = [=[
megui form 1
form title="Nothing here" size=320,206
empty nothing_here_yet at=0,0 size=320,160 icon=inbox text="Nothing here yet" hint="What you add shows up here." anchor=left,top,right
button add_something at=0,172 size=320,34 text="Add something" icon=plus style=accent anchor=left,top,right
]=],
	},
	{
		name = "No connection",
		icon = "wifi-off",
		hint = "And a button to try again",
		form = false,
		text = [=[
megui form 1
form title="No connection" size=320,196
empty you_are_offline at=0,0 size=320,150 icon=wifi-off text="You are offline" hint="Your work is safe on this computer." anchor=left,top,right
button try_again at=0,162 size=320,34 text="Try again" icon=refresh anchor=left,top,right
]=],
	},
	{
		name = "Loading",
		icon = "hourglass",
		hint = "Keeps the place of what comes",
		form = false,
		text = [=[
megui form 1
form title=Loading size=340,228
skeleton skeleton at=0,0 size=340,44 style=round anchor=left,top,right
skeleton skeleton2 at=0,56 size=340,60 style=text anchor=left,top,right
skeleton skeleton3 at=0,128 size=340,100 style=block anchor=left,top,right
]=],
	},
	{
		name = "Please wait",
		icon = "refresh",
		hint = "A bar and what happens right now",
		form = false,
		text = [=[
megui form 1
form title="Please wait" size=340,101
label label at=0,0 size=340,0 text="Getting things ready" style=title anchor=left,top,right
progress reading_files at=0,37 size=340,0 text="Reading files" anchor=left,top,right value=45
label label2 at=0,83 size=340,0 text="This takes about a minute." style=dim anchor=left,top,right
]=],
	},
	{
		name = "It worked",
		icon = "check-circle",
		hint = "After something is done",
		form = false,
		text = [=[
megui form 1
form title="It worked" size=320,163
icon check_circle at=0,0 size=320,64 icon=check-circle style=accent anchor=left,top,right
label label at=0,76 size=320,0 text="All done" style=gradient font=26 align=center anchor=left,top,right
button continue at=0,129 size=320,34 text=Continue icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Countdown",
		icon = "hourglass",
		hint = "Runs down to a moment, in days, hours, minutes and seconds",
		form = false,
		text = [=[
megui form 1
form title=Countdown size=380,86
countdown it_starts_in at=0,0 size=380,0 text="It starts in" anchor=left,top,right value=1066500
]=],
	},
	{
		name = "Two chat bubbles",
		icon = "chat",
		hint = "A question and an answer",
		form = false,
		text = [=[
megui form 1
form title="Two chat bubbles" size=360,112
bubble are_you_coming at=0,0 size=360,0 text="Are you coming?" hint="Ada | 10:24" anchor=left,top,right
bubble in_five_minutes at=0,77 size=360,0 text="In five minutes." style=mine anchor=left,top,right
]=],
	},
	{
		name = "Running news",
		icon = "newspaper",
		hint = "Words that move through a line",
		form = false,
		text = [=[
megui form 1
form title="Running news" size=480,60
ticker new_today_free_shippin at=0,0 size=480,0 text="New today   *   Free shipping   *   Open until ten" anchor=left,top,right
]=],
	},
	{
		name = "Latest events",
		icon = "history",
		hint = "A list with times",
		form = false,
		text = [=[
megui form 1
form title="Latest events" size=380,144
activity happened at=0,0 size=380,0 items="Saved | 3 files | now\nAda joined | From London | 5 min\nStarted | Version 1.13 | 1 h" anchor=left,top,right value=0
]=],
	},
}
