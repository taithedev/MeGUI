-- Made by tools/presets.mjs
return {
	{
		name = "File manager",
		icon = "folder",
		hint = "Folders, files and a path",
		form = true,
		text = [=[
megui form 1
form title="File manager" size=720,366
crumbs crumbs at=0,0 size=720,0 items="Home\nDocuments\nWork" anchor=left,top,right value=2
list list at=0,40 size=177,280 items="Home\nDesktop\nDocuments\nPictures\nMusic" icon=folder value=0
table table at=189,40 size=531,280 items="Name | Size | Changed\nPlan.txt | 4 KB | Today\nBudget.csv | 12 KB | Monday\nPhoto.png | 2.1 MB | 3 May" anchor=left,top,right
button new_folder at=0,332 size=171,34 text="New folder" icon=folder-plus
button copy at=183,332 size=171,34 text=Copy icon=copy
button move at=366,332 size=171,34 text=Move icon=arrow-right
button delete at=549,332 size=171,34 text=Delete icon=trash style=danger anchor=left,top,right
]=],
	},
	{
		name = "Text editor",
		icon = "file-text",
		hint = "Open, write and save",
		form = true,
		text = [=[
megui form 1
form title="Text editor" size=640,414
button new at=0,0 size=151,34 text=New icon=file-plus
button open at=163,0 size=151,34 text=Open icon=folder
button save at=326,0 size=151,34 text=Save icon=save style=accent
button find at=489,0 size=151,34 text=Find icon=search anchor=left,top,right
textarea textarea at=0,46 size=640,330 anchor=left,top,right value="Write here."
badge lines at=0,388 size=205,0 text=Lines hint=1 style=info
badge words at=217,388 size=205,0 text=Words hint=2 style=info
badge saved at=434,388 size=206,0 text=Saved hint=yes style=success anchor=left,top,right
]=],
	},
	{
		name = "Code runner",
		icon = "terminal",
		hint = "Code on top, what it says below",
		form = true,
		text = [=[
megui form 1
form title="Code runner" size=680,419
combo language at=0,0 size=218,0 text=Language items="Python\nJavaScript\nLua" value=0
button run at=230,0 size=218,34 text=Run icon=play style=accent
button stop at=460,0 size=220,34 text=Stop icon=square anchor=left,top,right
textarea textarea at=0,46 size=680,220 style=code anchor=left,top,right value="for n in range(3):\n    print('Hello', n)"
label label at=0,278 size=680,0 text=Output anchor=left,top,right
textarea textarea2 at=0,309 size=680,110 style="read only" anchor=left,top,right value="Hello 0\nHello 1\nHello 2"
]=],
	},
	{
		name = "Database browser",
		icon = "database",
		hint = "Tables, a question and the answer",
		form = true,
		text = [=[
megui form 1
form title="Database browser" size=740,396
card tables at=0,0 size=182,396 text=Tables icon=table
  list list at=0,0 size=154,330 items="customers\norders\nproducts" icon=table anchor=left,top,right value=0
card question at=194,0 size=546,396 text=Question icon=code anchor=left,top,right
  textarea textarea at=0,0 size=518,100 style=code anchor=left,top,right value="SELECT name, city FROM customers"
  button ask at=0,112 size=518,34 text=Ask icon=play style=accent anchor=left,top,right
  table table at=0,158 size=518,180 items="name | city\nAda | London\nGrace | New York\nLinus | Helsinki" anchor=left,top,right
]=],
	},
	{
		name = "Request tester",
		icon = "send",
		hint = "Sends something to an address and shows the answer",
		form = true,
		text = [=[
megui form 1
form title="Request tester" size=660,390
combo combo at=0,0 size=106,0 items="GET\nPOST\nPUT\nDELETE" value=0
input input at=118,0 size=424,0 hint="https://api.example.com/v1"
button send at=554,0 size=106,34 text=Send icon=send style=accent anchor=left,top,right
tabs tabs at=0,46 size=660,154 items="Body\nHeaders" anchor=left,top,right
  textarea textarea at=0,0 size=660,110 style=code anchor=left,top,right value="{\n  \"name\": \"Ada\"\n}"
  table table at=0,0 size=660,110 page=1 items="Name | Value\nAccept | application/json" anchor=left,top,right
badge answer at=0,212 size=324,0 text=Answer hint="200 OK" style=success
badge time at=336,212 size=324,0 text=Time hint="84 ms" style=info anchor=left,top,right
textarea textarea2 at=0,250 size=660,140 style=code anchor=left,top,right value="{ \"ok\": true }"
]=],
	},
	{
		name = "Converter",
		icon = "refresh",
		hint = "From one unit to another",
		form = true,
		text = [=[
megui form 1
form title=Converter size=380,212
combo what at=0,0 size=380,0 text=What items="Length\nWeight\nWarmth\nSpeed" anchor=left,top,right value=0
number from at=0,46 size=184,0 text=From min=0 max=100000 format="%.2f" value=1
combo combo at=196,46 size=184,0 items="Meter\nFoot\nMile" anchor=left,top,right value=0
icon arrow_down at=0,92 size=380,28 icon=arrow-down style=accent anchor=left,top,right
number to at=0,132 size=184,0 text=To min=0 max=100000 format="%.2f" value=3.28
combo combo2 at=196,132 size=184,0 items="Meter\nFoot\nMile" anchor=left,top,right value=1
button swap at=0,178 size=380,34 text=Swap icon=arrow-up-down anchor=left,top,right
]=],
	},
	{
		name = "Calculator",
		icon = "calculator",
		hint = "Digits and the four operations",
		form = true,
		text = [=[
megui form 1
form title=Calculator size=300,284
input result at=0,0 size=300,0 text=Result style="read only" anchor=left,top,right value=0
button c at=0,66 size=66,34 text=C style=danger
button button at=78,66 size=66,34 text="("
button button2 at=156,66 size=66,34 text=")"
button button3 at=234,66 size=66,34 text="/" anchor=left,top,right
button n7 at=0,112 size=66,34 text=7
button n8 at=78,112 size=66,34 text=8
button n9 at=156,112 size=66,34 text=9
button times at=234,112 size=66,34 text=x anchor=left,top,right
button n4 at=0,158 size=66,34 text=4
button n5 at=78,158 size=66,34 text=5
button n6 at=156,158 size=66,34 text=6
button minus at=234,158 size=66,34 text=- anchor=left,top,right
button n1 at=0,204 size=66,34 text=1
button n2 at=78,204 size=66,34 text=2
button n3 at=156,204 size=66,34 text=3
button plus at=234,204 size=66,34 text=+ anchor=left,top,right
button n0 at=0,250 size=92,34 text=0
button button4 at=104,250 size=92,34 text=.
button equals at=208,250 size=92,34 text="=" style=accent anchor=left,top,right
]=],
	},
	{
		name = "Color tool",
		icon = "palette",
		hint = "A color, its values and friends",
		form = true,
		text = [=[
megui form 1
form title="Color tool" size=420,344
effect effect at=0,0 size=420,100 anchor=left,top,right value=prism
color color at=0,112 size=420,0 text=Color anchor=left,top,right value=#4C8DFF
slider red at=0,154 size=132,0 text=Red min=0 max=255 value=76
slider green at=144,154 size=132,0 text=Green min=0 max=255 value=141
slider blue at=288,154 size=132,0 text=Blue min=0 max=255 anchor=left,top,right value=255
input hex at=0,204 size=204,0 text=Hex style="read only" value=#4C8DFF
input hsl at=216,204 size=204,0 text=HSL style="read only" anchor=left,top,right value="218, 100%, 65%"
chips chips at=0,270 size=420,0 items="Lighter\nDarker\nOpposite\nNeighbors" anchor=left,top,right value=2
button copy at=0,310 size=420,34 text=Copy icon=copy style=accent anchor=left,top,right
]=],
	},
	{
		name = "Install wizard",
		icon = "package-open",
		hint = "Next, next, done",
		form = true,
		text = [=[
megui form 1
form title="Install wizard" size=520,419
steps steps at=0,0 size=520,0 items="Welcome\nWhere\nInstall\nDone" anchor=left,top,right value=1
label label at=0,66 size=520,0 text="Where should it go?" style=title anchor=left,top,right
input folder at=0,103 size=406,0 text=Folder hint="C:\\Programs\\App"
button browse at=418,103 size=102,34 text=Browse icon=folder anchor=left,top,right
card what_to_install at=0,169 size=520,166 text="What to install" icon=package-open anchor=left,top,right
  checkbox the_program at=0,0 size=492,0 text="The program" anchor=left,top,right value=true
  checkbox examples at=0,40 size=492,0 text=Examples anchor=left,top,right value=true
  checkbox an_icon_on_the_desktop at=0,80 size=492,0 text="An icon on the desktop" anchor=left,top,right
badge needs at=0,347 size=520,0 text=Needs hint="240 MB" style=info anchor=left,top,right
button back at=0,385 size=254,34 text=Back icon=arrow-left
button install at=266,385 size=254,34 text=Install icon=download style=accent anchor=left,top,right
]=],
	},
	{
		name = "Downloads",
		icon = "download",
		hint = "What comes and how far it is",
		form = true,
		text = [=[
megui form 1
form title=Downloads size=520,456
card game_update at=0,0 size=520,138 text="Game update" icon=package-open anchor=left,top,right
  progress n1_2_of_2_0_gb at=0,0 size=492,0 text="1.2 of 2.0 GB" anchor=left,top,right value=60
  button pause at=0,46 size=240,34 text=Pause icon=pause
  button cancel at=252,46 size=240,34 text=Cancel icon=x style=danger anchor=left,top,right
card music_pack at=0,150 size=520,138 text="Music pack" icon=music anchor=left,top,right
  progress waiting at=0,0 size=492,0 text=Waiting anchor=left,top,right value=0
  button first at=0,46 size=240,34 text=First icon=arrow-up
  button cancel2 at=252,46 size=240,34 text=Cancel icon=x style=danger anchor=left,top,right
table table at=0,300 size=520,110 items="Done | Size\nPicture.zip | 40 MB\nSetup.exe | 82 MB" anchor=left,top,right
button open_the_folder at=0,422 size=520,34 text="Open the folder" icon=folder anchor=left,top,right
]=],
	},
	{
		name = "Update available",
		icon = "refresh",
		hint = "What is new, and two buttons",
		form = true,
		text = [=[
megui form 1
form title="Update available" size=440,234
icon sparkles at=0,0 size=214,56 icon=sparkles style=accent
label label at=226,0 size=214,0 text="Version 2.0 is here" style=title anchor=left,top,right
markdown markdown at=0,68 size=440,0 text="- Faster start\n- New colors\n- **Sounds** for buttons" anchor=left,top,right
toggle do_this_by_itself_next at=0,160 size=440,0 text="Do this by itself next time" anchor=left,top,right value=true
button later at=0,200 size=214,34 text=Later
button update_now at=226,200 size=214,34 text="Update now" icon=download style=accent anchor=left,top,right
]=],
	},
	{
		name = "Disk cleaner",
		icon = "trash",
		hint = "What can go, and how much that is",
		form = true,
		text = [=[
megui form 1
form title="Disk cleaner" size=480,404
donut donut at=0,0 size=480,170 items="Programs = 180\nPictures = 90\nRubbish = 24\nFree = 206" anchor=left,top,right
card can_go at=0,182 size=480,166 text="Can go" icon=trash anchor=left,top,right
  checkbox temporary_files_12_gb at=0,0 size=452,0 text="Temporary files, 12 GB" anchor=left,top,right value=true
  checkbox old_updates_9_gb at=0,40 size=452,0 text="Old updates, 9 GB" anchor=left,top,right value=true
  checkbox the_bin_3_gb at=0,80 size=452,0 text="The bin, 3 GB" anchor=left,top,right
button make_21_gb_free at=0,360 size=480,44 text="Make 21 GB free" icon=eraser style=accent anchor=left,top,right
]=],
	},
	{
		name = "Log viewer",
		icon = "file-text",
		hint = "Lines, filters and a search",
		form = true,
		text = [=[
megui form 1
form title="Log viewer" size=720,352
input input at=0,0 size=417,0 hint="Find in the log" style=search
combo combo at=429,0 size=139,0 items="Everything\nWarnings\nErrors" value=0
button clear at=580,0 size=140,34 text=Clear icon=eraser anchor=left,top,right
table table at=0,46 size=720,260 items="Time | Level | What\n12:01:04 | info | Started\n12:01:05 | info | Listening on 8080\n12:03:41 | warning | Slow answer, 1.2 s\n12:04:02 | error | Cannot reach the database" anchor=left,top,right
toggle follow_new_lines at=0,318 size=354,0 text="Follow new lines" value=true
button save_as_a_file at=366,318 size=354,34 text="Save as a file" icon=save anchor=left,top,right
]=],
	},
}
