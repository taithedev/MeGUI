-- Made by tools/presets.mjs
return {
	{
		name = "Name and email",
		icon = "user",
		hint = "The two things every form asks for",
		form = false,
		text = [=[
megui form 1
form title="Name and email" size=400,60
input name at=0,0 size=194,0 text=Name hint="Your name"
input email at=206,0 size=194,0 text=Email hint="you@example.com" anchor=left,top,right
]=],
	},
	{
		name = "Address",
		icon = "map-pin",
		hint = "Street, code and city",
		form = false,
		text = [=[
megui form 1
form title=Address size=400,166
input street at=0,0 size=400,0 text=Street hint="Street and number" anchor=left,top,right
input code at=0,66 size=129,0 text=Code hint=10115
input city at=141,66 size=259,0 text=City hint=Berlin anchor=left,top,right
combo country at=0,132 size=400,0 text=Country items="Germany\nFrance\nJapan\nUSA" anchor=left,top,right value=0
]=],
	},
	{
		name = "Password with strength",
		icon = "lock",
		hint = "Shows how good it is",
		form = false,
		text = [=[
megui form 1
form title="Password with strength" size=320,74
password password at=0,0 size=320,0 text=Password hint="At least 12 characters" anchor=left,top,right
]=],
	},
	{
		name = "Date range",
		icon = "calendar",
		hint = "From one day to another",
		form = false,
		text = [=[
megui form 1
form title="Date range" size=420,60
date from at=0,0 size=204,0 text=From value=2027-01-10
date to at=216,0 size=204,0 text=To anchor=left,top,right value=2027-01-17
]=],
	},
	{
		name = "Price filter",
		icon = "filter",
		hint = "A range and a few choices",
		form = false,
		text = [=[
megui form 1
form title="Price filter" size=320,120
range price at=0,0 size=320,0 text=Price min=0 max=200 format="$%.0f" anchor=left,top,right value=20,80
chips chips at=0,50 size=320,0 items="New\nUsed\nOn sale" anchor=left,top,right value=0
rating at_least at=0,90 size=320,0 text="At least" anchor=left,top,right value=3
]=],
	},
	{
		name = "Rating with words",
		icon = "star",
		hint = "Stars and room for a reason",
		form = false,
		text = [=[
megui form 1
form title="Rating with words" size=340,168
rating how_was_it at=0,0 size=340,0 text="How was it?" anchor=left,top,right value=4
textarea textarea at=0,42 size=340,80 anchor=left,top,right
button send at=0,134 size=340,34 text=Send icon=send style=accent anchor=left,top,right
]=],
	},
	{
		name = "Tag chooser",
		icon = "tag",
		hint = "Small switches that wrap",
		form = false,
		text = [=[
megui form 1
form title="Tag chooser" size=340,93
label label at=0,0 size=340,0 text="What do you like?" anchor=left,top,right
chips chips at=0,31 size=340,0 items="Music\nGames\nBooks\nTravel\nFood\nSport\nFilm" anchor=left,top,right value=0,2
]=],
	},
	{
		name = "Color pair",
		icon = "palette",
		hint = "Two colors that belong together",
		form = false,
		text = [=[
megui form 1
form title="Color pair" size=300,72
color from at=0,0 size=300,0 text=From anchor=left,top,right value=#4C8DFF
color to at=0,42 size=300,0 text=To anchor=left,top,right value=#A855F7
]=],
	},
	{
		name = "Quantity",
		icon = "hash",
		hint = "How many, and what that costs",
		form = false,
		text = [=[
megui form 1
form title=Quantity size=280,70
number how_many at=0,0 size=280,0 text="How many" min=1 max=99 anchor=left,top,right value=1
badge costs at=0,44 size=280,0 text=Costs hint="$49.00" style=info anchor=left,top,right
]=],
	},
	{
		name = "Upload area",
		icon = "upload",
		hint = "Where files are dropped",
		form = false,
		text = [=[
megui form 1
form title="Upload area" size=360,224
card files at=0,0 size=360,224 text=Files icon=upload anchor=left,top,right
  empty drop_files_here at=0,0 size=332,120 icon=cloud-up text="Drop files here" hint="PNG, JPG or PDF, up to 20 MB" anchor=left,top,right
  button choose_files at=0,132 size=332,34 text="Choose files" icon=folder style=accent anchor=left,top,right
]=],
	},
	{
		name = "Newsletter",
		icon = "mail",
		hint = "An email and one button",
		form = false,
		text = [=[
megui form 1
form title=Newsletter size=380,101
label label at=0,0 size=380,0 text="Stay up to date" style=title anchor=left,top,right
label label2 at=0,37 size=380,0 text="One mail a month. Leave at any time." style=dim anchor=left,top,right
input input at=0,67 size=276,0 hint="you@example.com"
button join at=288,67 size=92,34 text=Join style=accent anchor=left,top,right
]=],
	},
	{
		name = "Yes or no question",
		icon = "help",
		hint = "One question with two answers",
		form = false,
		text = [=[
megui form 1
form title="Yes or no question" size=340,87
label label at=0,0 size=340,0 text="Do you want to hear from us?" anchor=left,top,right
radio radio at=0,31 size=340,0 items="Yes, gladly\nNo, thank you" anchor=left,top,right value=0
]=],
	},
	{
		name = "Code from a phone",
		icon = "shield",
		hint = "Six boxes for six digits",
		form = false,
		text = [=[
megui form 1
form title="Code from a phone" size=340,114
pin the_code_we_sent_you at=0,0 size=340,0 text="The code we sent you" max=6 anchor=left,top,right
button send_it_again at=0,80 size=340,34 text="Send it again" icon=refresh style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Opening hours",
		icon = "clock",
		hint = "From when to when",
		form = false,
		text = [=[
megui form 1
form title="Opening hours" size=380,108
time opens at=0,0 size=184,0 text=Opens value="09:00"
time closes at=196,0 size=184,0 text=Closes anchor=left,top,right value="18:00"
chips chips at=0,46 size=380,0 items="Mo\nTu\nWe\nTh\nFr\nSa\nSu" anchor=left,top,right value=0,1,2,3,4
]=],
	},
	{
		name = "Month",
		icon = "calendar",
		hint = "A whole month to click in",
		form = false,
		text = [=[
megui form 1
form title=Month size=290,272
calendar calendar at=0,0 size=290,0 anchor=left,top,right value=2027-01-15
]=],
	},
	{
		name = "Six bands",
		icon = "sliders",
		hint = "An equalizer",
		form = false,
		text = [=[
megui form 1
form title="Six bands" size=380,160
equalizer equalizer at=0,0 size=380,160 items="60\n150\n400\n1k\n2.4k\n15k" min=-12 max=12 anchor=left,top,right value=4,2,-1,1,3,5
]=],
	},
}
