-- Made by tools/presets.mjs
return {
	{
		name = "Profile card",
		icon = "user-circle",
		hint = "A person with two buttons",
		form = false,
		text = [=[
megui form 1
form title="Profile card" size=320,180
card profile at=0,0 size=320,180 text=Profile icon=user anchor=left,top,right
  avatar ada_lovelace at=0,0 size=292,0 text="Ada Lovelace" hint=Mathematician style=online anchor=left,top,right
  markdown markdown at=0,56 size=292,0 text="Wrote the **first program**." anchor=left,top,right
  button message at=0,88 size=140,34 text=Message icon=send
  button follow at=152,88 size=140,34 text=Follow icon=heart style=accent anchor=left,top,right
]=],
	},
	{
		name = "Product card",
		icon = "bag",
		hint = "A picture, a price, a button",
		form = false,
		text = [=[
megui form 1
form title="Product card" size=260,294
card desk_lamp at=0,0 size=260,294 text="Desk lamp" icon=lamp-desk anchor=left,top,right
  effect effect at=0,0 size=232,110 anchor=left,top,right value=lights
  rating n124 at=0,122 size=232,0 text=124 anchor=left,top,right value=4
  badge price at=0,164 size=232,0 text=Price hint="$49" style=success anchor=left,top,right
  button into_the_cart at=0,202 size=232,34 text="Into the cart" icon=shopping-cart style=accent anchor=left,top,right
]=],
	},
	{
		name = "Price card",
		icon = "gem",
		hint = "One plan with what is in it",
		form = false,
		text = [=[
megui form 1
form title="Price card" size=260,214
price pro at=0,0 size=260,0 text=Pro hint="$20 | a month" icon="Most chosen" items="Everything in Free\n5 people at once\nExtra icons and sounds" anchor=left,top,right value="Take Pro"
]=],
	},
	{
		name = "Article card",
		icon = "newspaper",
		hint = "A picture, a headline, a few lines",
		form = false,
		text = [=[
megui form 1
form title="Article card" size=340,281
card news at=0,0 size=340,281 text=News icon=newspaper anchor=left,top,right
  effect effect at=0,0 size=312,110 anchor=left,top,right value=mesh
  label label at=0,122 size=312,0 text="Glass that flows" style=title anchor=left,top,right
  label label2 at=0,159 size=312,0 text="How two drops become one, in twelve lines." style=dim anchor=left,top,right
  button read at=0,189 size=312,34 text=Read icon=book-open style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Song card",
		icon = "music",
		hint = "What plays right now",
		form = false,
		text = [=[
megui form 1
form title="Song card" size=340,178
card now_playing at=0,0 size=340,178 text="Now playing" icon=music anchor=left,top,right
  effect effect at=0,0 size=100,70 value=orbs
  avatar northern_lights at=112,0 size=200,0 text="Northern Lights" hint="The Demo Band" anchor=left,top,right
  slider position at=0,82 size=312,0 text=Position min=0 max=100 format="%.0f%%" anchor=left,top,right value=35
]=],
	},
	{
		name = "Weather card",
		icon = "cloud-sun",
		hint = "Degrees and the sky",
		form = false,
		text = [=[
megui form 1
form title="Weather card" size=260,194
card berlin at=0,0 size=260,194 text=Berlin icon=cloud-sun anchor=left,top,right
  label label at=0,0 size=232,0 text="21°" style=gradient font=38 align=center anchor=left,top,right
  badge rain at=0,72 size=232,0 text=Rain hint="20%" style=info anchor=left,top,right
  badge wind at=0,110 size=232,0 text=Wind hint="12 km/h" style=info anchor=left,top,right
]=],
	},
	{
		name = "Event card",
		icon = "calendar",
		hint = "A date and who comes",
		form = false,
		text = [=[
megui form 1
form title="Event card" size=320,159
card friday_19_00 at=0,0 size=320,159 text="Friday, 19:00" icon=calendar anchor=left,top,right
  label label at=0,0 size=292,0 text="Summer party" style=title anchor=left,top,right
  label label2 at=0,37 size=292,0 text="In the garden behind the house." style=dim anchor=left,top,right
  button no at=0,67 size=140,34 text=No
  button i_come at=152,67 size=140,34 text="I come" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Task card",
		icon = "check-square",
		hint = "One task with its steps",
		form = false,
		text = [=[
megui form 1
form title="Task card" size=320,212
card new_website at=0,0 size=320,212 text="New website" icon=check-square anchor=left,top,right
  progress n2_of_3 at=0,0 size=292,0 text="2 of 3" anchor=left,top,right value=66
  checkbox text at=0,46 size=292,0 text=Text anchor=left,top,right value=true
  checkbox pictures at=0,86 size=292,0 text=Pictures anchor=left,top,right value=true
  checkbox publish at=0,126 size=292,0 text=Publish anchor=left,top,right
]=],
	},
	{
		name = "File card",
		icon = "file",
		hint = "A file and what to do with it",
		form = false,
		text = [=[
megui form 1
form title="File card" size=320,168
card report_pdf at=0,0 size=320,168 text=Report.pdf icon=file-text anchor=left,top,right
  badge size at=0,0 size=292,0 text=Size hint="2.4 MB" style=info anchor=left,top,right
  badge changed at=0,38 size=292,0 text=Changed hint=Today style=info anchor=left,top,right
  button open at=0,76 size=140,34 text=Open icon=folder
  button share at=152,76 size=140,34 text=Share icon=share style=accent anchor=left,top,right
]=],
	},
	{
		name = "Quote",
		icon = "quote-open",
		hint = "Words somebody said",
		form = false,
		text = [=[
megui form 1
form title=Quote size=380,134
card card at=0,0 size=380,134 icon=quote-open anchor=left,top,right
  markdown markdown at=0,0 size=352,0 text="*It looks finished without any work.*" anchor=left,top,right
  avatar grace_hopper at=0,32 size=352,0 text="Grace Hopper" hint=Captain anchor=left,top,right
]=],
	},
	{
		name = "Code to scan",
		icon = "smartphone",
		hint = "Opens a page on a phone",
		form = false,
		text = [=[
megui form 1
form title="Code to scan" size=240,228
card scan_me at=0,0 size=240,228 text="Scan me" icon=smartphone anchor=left,top,right
  qr qr at=0,0 size=212,170 anchor=left,top,right value="https://example.com"
]=],
	},
	{
		name = "Two plans",
		icon = "tag",
		hint = "Prices next to each other",
		form = false,
		text = [=[
megui form 1
form title="Two plans" size=520,190
price free at=0,0 size=254,0 text=Free hint="$0 | for ever" items="One project\nHelp by email" value=Start
price pro at=266,0 size=254,0 text=Pro hint="$20 | a month" icon=Best items="Every project\nHelp in a day" anchor=left,top,right value="Take Pro"
]=],
	},
}
