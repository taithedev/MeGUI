-- Made by tools/presets.mjs
return {
	{
		name = "Preferences",
		icon = "settings",
		hint = "Four tabs with the usual settings",
		form = true,
		text = [=[
megui form 1
form title=Preferences size=560,256
tabs tabs at=0,0 size=560,210 items="General\nLook\nSound\nPrivacy" anchor=left,top,right
  toggle start_with_the_compute at=0,0 size=560,0 text="Start with the computer" anchor=left,top,right value=true
  toggle close_to_the_tray at=0,40 size=560,0 text="Close to the tray" anchor=left,top,right
  combo language at=0,80 size=560,0 text=Language items="English\nDeutsch\nFrançais\nEspañol" anchor=left,top,right value=0
  combo updates at=0,126 size=560,0 text=Updates items="By themselves\nAsk me\nNever" anchor=left,top,right value=0
  combo theme at=0,0 size=560,0 page=1 text=Theme items="Dark\nLight\nAs the system" anchor=left,top,right value=0
  color accent at=0,46 size=560,0 page=1 text=Accent anchor=left,top,right value=#4C8DFF
  slider text_size at=0,88 size=560,0 page=1 text="Text size" min=10 max=24 format="%.0f px" anchor=left,top,right value=14
  toggle animations at=0,138 size=560,0 page=1 text=Animations anchor=left,top,right value=true
  slider volume at=0,0 size=560,0 page=2 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
  toggle sounds_of_buttons at=0,50 size=560,0 page=2 text="Sounds of buttons" anchor=left,top,right value=true
  combo output at=0,90 size=560,0 page=2 text=Output items="Speakers\nHeadphones" anchor=left,top,right value=0
  toggle send_crash_reports at=0,0 size=560,0 page=3 text="Send crash reports" anchor=left,top,right value=true
  toggle remember_what_i_opened at=0,40 size=560,0 page=3 text="Remember what I opened" anchor=left,top,right value=true
  button clear_the_history at=0,80 size=560,34 page=3 text="Clear the history" icon=eraser style=danger anchor=left,top,right
button reset at=0,222 size=274,34 text=Reset
button save at=286,222 size=274,34 text=Save icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Appearance",
		icon = "palette",
		hint = "Theme, colors and size",
		form = true,
		text = [=[
megui form 1
form title=Appearance size=460,351
label label at=0,0 size=460,0 text=Appearance style=title anchor=left,top,right
segmented segmented at=0,37 size=460,0 items="Dark\nLight\nAs the system" anchor=left,top,right value=0
color accent at=0,85 size=460,0 text=Accent anchor=left,top,right value=#7C6CF0
slider size at=0,127 size=460,0 text=Size min=75 max=200 format="%.0f%%" anchor=left,top,right value=100
slider corners at=0,177 size=460,0 text=Corners min=0 max=24 format="%.0f px" anchor=left,top,right value=10
slider glass at=0,227 size=460,0 text=Glass min=0 max=100 format="%.0f%%" anchor=left,top,right value=40
toggle less_movement at=0,277 size=460,0 text="Less movement" anchor=left,top,right
button back_to_normal at=0,317 size=460,34 text="Back to normal" icon=rotate-left anchor=left,top,right
]=],
	},
	{
		name = "Sound settings",
		icon = "volume",
		hint = "Devices, volumes and an equalizer",
		form = true,
		text = [=[
megui form 1
form title="Sound settings" size=520,462
combo output at=0,0 size=254,0 text=Output items="Speakers\nHeadphones" value=0
combo input at=266,0 size=254,0 text=Input items="Microphone\nWebcam" anchor=left,top,right value=0
card volume at=0,46 size=520,196 text=Volume icon=volume anchor=left,top,right
  slider everything at=0,0 size=492,0 text=Everything min=0 max=100 format="%.0f%%" anchor=left,top,right value=80
  slider music at=0,50 size=492,0 text=Music min=0 max=100 format="%.0f%%" anchor=left,top,right value=60
  slider voices at=0,100 size=492,0 text=Voices min=0 max=100 format="%.0f%%" anchor=left,top,right value=90
card equalizer at=0,254 size=520,162 text=Equalizer icon=equalizer anchor=left,top,right
  knob low at=0,0 size=114,0 text=Low value=50
  knob middle at=126,0 size=114,0 text=Middle value=60
  knob high at=252,0 size=114,0 text=High value=45
  knob air at=378,0 size=114,0 text=Air anchor=left,top,right value=70
button test at=0,428 size=254,34 text=Test icon=play
button done at=266,428 size=254,34 text=Done icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Key bindings",
		icon = "keyboard",
		hint = "Which key does what",
		form = true,
		text = [=[
megui form 1
form title="Key bindings" size=440,448
input input at=0,0 size=440,0 hint="Find an action" style=search anchor=left,top,right
card move at=0,46 size=440,172 text=Move icon=move anchor=left,top,right
  key forward at=0,0 size=412,0 text=Forward anchor=left,top,right
  key back at=0,42 size=412,0 text=Back anchor=left,top,right
  key jump at=0,84 size=412,0 text=Jump anchor=left,top,right
card act at=0,230 size=440,172 text=Act icon=zap anchor=left,top,right
  key use at=0,0 size=412,0 text=Use anchor=left,top,right
  key reload at=0,42 size=412,0 text=Reload anchor=left,top,right
  key map at=0,84 size=412,0 text=Map anchor=left,top,right
button reset_all at=0,414 size=214,34 text="Reset all" icon=rotate-left
button save at=226,414 size=214,34 text=Save icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Network settings",
		icon = "wifi",
		hint = "Address, proxy and speed",
		form = true,
		text = [=[
megui form 1
form title="Network settings" size=480,355
badge connected at=0,0 size=480,0 text=Connected hint=Wi-Fi style=success anchor=left,top,right
toggle get_the_address_by_its at=0,38 size=480,0 text="Get the address by itself" anchor=left,top,right value=true
input address at=0,78 size=234,0 text=Address hint=192.168.1.20
input router at=246,78 size=234,0 text=Router hint=192.168.1.1 anchor=left,top,right
separator separator at=0,144 size=480,0 anchor=left,top,right
toggle use_a_proxy at=0,165 size=480,0 text="Use a proxy" anchor=left,top,right
input proxy at=0,205 size=351,0 text=Proxy hint=proxy.example.com
input port at=363,205 size=117,0 text=Port hint=8080 anchor=left,top,right
slider most_speed at=0,271 size=480,0 text="Most speed" min=1 max=100 format="%.0f MB/s" anchor=left,top,right value=60
button test_the_connection at=0,321 size=234,34 text="Test the connection" icon=activity
button apply at=246,321 size=234,34 text=Apply icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Notifications",
		icon = "bell",
		hint = "What may bother you, and when",
		form = true,
		text = [=[
megui form 1
form title=Notifications size=440,440
toggle notifications at=0,0 size=440,0 text=Notifications anchor=left,top,right value=true
card about at=0,40 size=440,206 text=About icon=bell anchor=left,top,right
  checkbox messages at=0,0 size=412,0 text=Messages anchor=left,top,right value=true
  checkbox mentions at=0,40 size=412,0 text=Mentions anchor=left,top,right value=true
  checkbox news at=0,80 size=412,0 text=News anchor=left,top,right
  checkbox offers at=0,120 size=412,0 text=Offers anchor=left,top,right
card quiet_hours at=0,258 size=440,136 text="Quiet hours" icon=moon anchor=left,top,right
  toggle every_night at=0,0 size=412,0 text="Every night" anchor=left,top,right value=true
  range from_and_to at=0,40 size=412,0 text="From and to" min=18 max=34 format="%.0f h" anchor=left,top,right value=22,31
combo sound at=0,406 size=440,0 text=Sound items="Chime\nPop\nNone" anchor=left,top,right value=0
]=],
	},
	{
		name = "Accessibility",
		icon = "accessibility",
		hint = "Larger, calmer, easier to read",
		form = true,
		text = [=[
megui form 1
form title=Accessibility size=440,326
slider text_size at=0,0 size=440,0 text="Text size" min=10 max=32 format="%.0f px" anchor=left,top,right value=16
toggle strong_contrast at=0,50 size=440,0 text="Strong contrast" anchor=left,top,right
toggle less_movement at=0,90 size=440,0 text="Less movement" anchor=left,top,right
toggle read_aloud at=0,130 size=440,0 text="Read aloud" anchor=left,top,right
slider reading_speed at=0,170 size=440,0 text="Reading speed" min=50 max=200 format="%.0f%%" anchor=left,top,right value=100
combo color_help at=0,220 size=440,0 text="Color help" items="None\nRed and green\nBlue and yellow" anchor=left,top,right value=0
alert preview at=0,266 size=440,0 text=Preview hint="This is how text looks now." style=info anchor=left,top,right
]=],
	},
	{
		name = "Backup settings",
		icon = "cloud-up",
		hint = "Where to, how often, what",
		form = true,
		text = [=[
megui form 1
form title="Backup settings" size=460,342
alert last_backup at=0,0 size=460,0 text="Last backup" hint="Today at 08:12, 2.4 GB" style=success anchor=left,top,right
combo save_to at=0,72 size=460,0 text="Save to" items="This computer\nA drive\nThe cloud" anchor=left,top,right value=2
radio radio at=0,118 size=460,0 items="Every hour\nEvery day\nEvery week" anchor=left,top,right value=1
multi what at=0,216 size=460,0 text=What items="Documents\nPictures\nSettings" anchor=left,top,right value=0,1,2
progress space_used at=0,262 size=460,0 text="Space used" anchor=left,top,right value=42
button restore at=0,308 size=224,34 text=Restore icon=history
button back_up_now at=236,308 size=224,34 text="Back up now" icon=cloud-up style=accent anchor=left,top,right
]=],
	},
	{
		name = "Plugin manager",
		icon = "puzzle",
		hint = "A list, details and switches",
		form = true,
		text = [=[
megui form 1
form title="Plugin manager" size=640,306
input input at=0,0 size=640,0 hint="Find a plugin" style=search anchor=left,top,right
list list at=0,46 size=251,260 items="Git\nSpelling\nThemes\nFormatter\nNotes" icon=puzzle value=0
card git at=263,46 size=377,260 text=Git icon=git-branch anchor=left,top,right
  badge version at=0,0 size=349,0 text=Version hint=2.4.1 style=info anchor=left,top,right
  label label at=0,38 size=349,0 text="Shows what changed in your files." anchor=left,top,right
  toggle switched_on at=0,69 size=349,0 text="Switched on" anchor=left,top,right value=true
  rating rating at=0,109 size=349,0 text=Rating anchor=left,top,right value=4
  button remove at=0,151 size=168,34 text=Remove icon=trash style=danger
  button update at=180,151 size=169,34 text=Update icon=refresh style=accent anchor=left,top,right
]=],
	},
	{
		name = "Language and region",
		icon = "globe",
		hint = "Words, dates and numbers",
		form = true,
		text = [=[
megui form 1
form title="Language and region" size=420,286
combo language at=0,0 size=420,0 text=Language items="English\nDeutsch\nFrançais\n日本語" anchor=left,top,right value=0
combo region at=0,46 size=420,0 text=Region items="United States\nGermany\nJapan" anchor=left,top,right value=0
combo first_day at=0,92 size=420,0 text="First day" items="Monday\nSunday" anchor=left,top,right value=0
radio radio at=0,138 size=420,0 items="24 hours\n12 hours" anchor=left,top,right value=0
combo numbers at=0,206 size=420,0 text=Numbers items="1,234.56\n1.234,56" anchor=left,top,right value=0
button save at=0,252 size=420,34 text=Save icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Remove everything",
		icon = "trash",
		hint = "A button that has to be held",
		form = true,
		text = [=[
megui form 1
form title="Remove everything" size=400,212
alert back_to_the_first_day at=0,0 size=400,0 text="Back to the first day" hint="All settings, forms and pictures on this computer are deleted." style=warning anchor=left,top,right
checkbox keep_my_account at=0,90 size=400,0 text="Keep my account" anchor=left,top,right value=true
hold hold_for_two_seconds at=0,130 size=400,0 text="Hold for two seconds" icon=trash style=danger anchor=left,top,right
button cancel at=0,178 size=400,34 text=Cancel anchor=left,top,right
]=],
	},
}
