-- Made by tools/presets.mjs
return {
	{
		name = "Quiz",
		icon = "help",
		hint = "A question with four answers",
		form = true,
		text = [=[
megui form 1
form title=Quiz size=460,293
progress question_4_of_10 at=0,0 size=460,0 text="Question 4 of 10" anchor=left,top,right value=40
label label at=0,46 size=460,0 text="Which planet is the largest?" style=title anchor=left,top,right
radio radio at=0,83 size=460,0 items="Mars\nJupiter\nVenus\nSaturn" anchor=left,top,right value=1
badge points at=0,211 size=224,0 text=Points hint=30 style=success
badge time at=236,211 size=224,0 text=Time hint="12 s" style=warning anchor=left,top,right
button check at=0,249 size=460,44 text=Check icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Flash cards",
		icon = "book",
		hint = "Learn words, one by one",
		form = true,
		text = [=[
megui form 1
form title="Flash cards" size=400,315
progress n12_of_40 at=0,0 size=400,0 text="12 of 40" anchor=left,top,right value=30
card english at=0,46 size=400,177 text=English icon=book anchor=left,top,right
  label label at=0,0 size=372,0 text=lighthouse style=gradient font=30 align=center anchor=left,top,right
  icon lighthouse at=0,59 size=372,60 icon=lighthouse style=accent anchor=left,top,right
button show_the_answer at=0,235 size=400,34 text="Show the answer" icon=eye anchor=left,top,right
button again at=0,281 size=125,34 text=Again icon=rotate-left style=danger
button hard at=137,281 size=125,34 text=Hard
button easy at=274,281 size=126,34 text=Easy icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Course",
		icon = "school",
		hint = "Lessons and how far one is",
		form = true,
		text = [=[
megui form 1
form title=Course size=560,319
label label at=0,0 size=560,0 text="Draw your first form" style=title anchor=left,top,right
progress n3_of_8_lessons at=0,37 size=560,0 text="3 of 8 lessons" anchor=left,top,right value=37
list list at=0,83 size=219,236 items="1. Hello\n2. Buttons\n3. Colors\n4. Sound" icon=circle-play value=2
card n3_colors at=231,83 size=329,236 text="3. Colors" icon=palette anchor=left,top,right
  effect effect at=0,0 size=301,80 anchor=left,top,right value=mesh
  markdown markdown at=0,92 size=301,0 text="Every form has a **theme**. You can change each color." anchor=left,top,right
  button go_on at=0,144 size=301,34 text="Go on" icon=play style=accent anchor=left,top,right
]=],
	},
	{
		name = "Appointment",
		icon = "stethoscope",
		hint = "A day, a time and why",
		form = true,
		text = [=[
megui form 1
form title=Appointment size=440,360
combo doctor at=0,0 size=440,0 text=Doctor items="Dr. Hopper\nDr. Turing" anchor=left,top,right value=0
date day at=0,46 size=440,0 text=Day anchor=left,top,right value=2027-01-20
label label at=0,92 size=440,0 text="Free times" anchor=left,top,right
chips chips at=0,123 size=440,0 items="9:00\n9:30\n11:00\n14:00\n15:30" anchor=left,top,right value=2
label label2 at=0,163 size=440,0 text="What is it about?" anchor=left,top,right
textarea textarea at=0,194 size=440,70 anchor=left,top,right
checkbox it_is_my_first_visit at=0,276 size=440,0 text="It is my first visit" anchor=left,top,right
button book_it at=0,316 size=440,44 text="Book it" icon=calendar-check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Recipe",
		icon = "chef-hat",
		hint = "What one needs and what to do",
		form = true,
		text = [=[
megui form 1
form title=Recipe size=560,390
effect effect at=0,0 size=274,150 value=dunes
card pancakes at=286,0 size=274,164 text=Pancakes icon=chef-hat anchor=left,top,right
  badge time at=0,0 size=246,0 text=Time hint="20 min" style=info anchor=left,top,right
  badge for at=0,38 size=246,0 text=For hint="2 people" style=info anchor=left,top,right
  rating rating at=0,76 size=246,0 text=Rating anchor=left,top,right value=5
card you_need at=0,176 size=274,168 text="You need" icon=basket
  checkbox n2_eggs at=0,0 size=246,0 text="2 eggs" anchor=left,top,right value=true
  checkbox n200_g_flour at=0,40 size=246,0 text="200 g flour" anchor=left,top,right
  checkbox n300_ml_milk at=0,80 size=246,0 text="300 ml milk" anchor=left,top,right
card do_this at=286,176 size=274,168 text="Do this" icon=list-check anchor=left,top,right
  markdown markdown at=0,0 size=246,0 text="1. Mix everything\n2. Wait 10 minutes\n3. Bake in a hot pan" anchor=left,top,right
button cook_along at=0,356 size=560,34 text="Cook along" icon=play style=accent anchor=left,top,right
]=],
	},
	{
		name = "Habit tracker",
		icon = "calendar-check",
		hint = "Small things, every day",
		form = true,
		text = [=[
megui form 1
form title="Habit tracker" size=420,525
label label at=0,0 size=420,0 text=Today style=title anchor=left,top,right
checkbox drink_water at=0,37 size=420,0 text="Drink water" anchor=left,top,right value=true
checkbox read_10_pages at=0,77 size=420,0 text="Read 10 pages" anchor=left,top,right value=true
checkbox go_for_a_walk at=0,117 size=420,0 text="Go for a walk" anchor=left,top,right
checkbox no_phone_after_10 at=0,157 size=420,0 text="No phone after 10" anchor=left,top,right
card this_month at=0,197 size=420,178 text="This month" icon=chart anchor=left,top,right
  chart done at=0,0 size=392,120 text=Done items="2\n3\n4\n3\n4\n4\n2\n3\n4" style=bars anchor=left,top,right
stat in_a_row at=0,387 size=420,0 text="In a row" hint="Best: 21" style=info anchor=left,top,right value="9 days"
button new_habit at=0,491 size=420,34 text="New habit" icon=plus anchor=left,top,right
]=],
	},
	{
		name = "Travel plan",
		icon = "plane",
		hint = "Where, when and what to bring",
		form = true,
		text = [=[
megui form 1
form title="Travel plan" size=520,380
input from at=0,0 size=254,0 text=From hint=Berlin
input to at=266,0 size=254,0 text=To hint=Tokyo anchor=left,top,right
date out at=0,66 size=254,0 text=Out value=2027-04-02
date back at=266,66 size=254,0 text=Back anchor=left,top,right value=2027-04-16
number people at=0,112 size=254,0 text=People min=1 max=9 value=2
combo class at=266,112 size=254,0 text=Class items="Economy\nBusiness\nFirst" anchor=left,top,right value=0
card do_not_forget at=0,158 size=520,166 text="Do not forget" icon=suitcase anchor=left,top,right
  checkbox passport at=0,0 size=492,0 text=Passport anchor=left,top,right value=true
  checkbox adapter at=0,40 size=492,0 text=Adapter anchor=left,top,right
  checkbox rain_jacket at=0,80 size=492,0 text="Rain jacket" anchor=left,top,right
button find_flights at=0,336 size=520,44 text="Find flights" icon=search style=accent anchor=left,top,right
]=],
	},
	{
		name = "Train departures",
		icon = "train",
		hint = "Which train leaves when",
		form = true,
		text = [=[
megui form 1
form title="Train departures" size=560,309 theme=contrast
label label at=0,0 size=560,0 text=Departures style=title anchor=left,top,right
table table at=0,37 size=560,200 items="Time | To | Track | Late\n14:02 | Hamburg | 4 | \n14:10 | Munich | 7 | 5 min\n14:21 | Cologne | 2 | \n14:35 | Dresden | 9 | 12 min" anchor=left,top,right
alert track_change at=0,249 size=560,0 text="Track change" hint="The 14:10 to Munich leaves from track 7." style=warning anchor=left,top,right
]=],
	},
	{
		name = "Alarm clock",
		icon = "clock",
		hint = "When to wake up, and how",
		form = true,
		text = [=[
megui form 1
form title="Alarm clock" size=380,300
time wake_me_at at=0,0 size=380,0 text="Wake me at" anchor=left,top,right value="07:00"
chips chips at=0,46 size=380,0 items="Mo\nTu\nWe\nTh\nFr\nSa\nSu" anchor=left,top,right value=0,1,2,3,4
combo sound at=0,120 size=380,0 text=Sound items="Chime\nBirds\nRadio" anchor=left,top,right value=1
slider volume at=0,166 size=380,0 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=60
toggle a_little_later_five_mi at=0,216 size=380,0 text="A little later, five minutes" anchor=left,top,right value=true
button good_night at=0,256 size=380,44 text="Good night" icon=moon style=accent anchor=left,top,right
]=],
	},
	{
		name = "Pick a day and a time",
		icon = "calendar",
		hint = "A month, and when on that day",
		form = true,
		text = [=[
megui form 1
form title="Pick a day and a time" size=620,318
calendar calendar at=0,0 size=304,0 value=2027-01-15
card on_that_day at=316,0 size=304,272 text="On that day" icon=clock anchor=left,top,right
  time from at=0,0 size=276,0 text=From anchor=left,top,right value="14:30"
  time to at=0,46 size=276,0 text=To anchor=left,top,right value="15:30"
  combo where at=0,92 size=276,0 text=Where items="Room 1\nRoom 2\nOnline" anchor=left,top,right value=0
  toggle remind_me at=0,138 size=276,0 text="Remind me" anchor=left,top,right value=true
button cancel at=0,284 size=304,34 text=Cancel
button take_it at=316,284 size=304,34 text="Take it" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "New Year",
		icon = "sparkles",
		hint = "Counts down to midnight",
		form = true,
		text = [=[
megui form 1
form title="New Year" size=480,208 background=fireworks
label label at=0,0 size=480,0 text="Happy New Year" style=rainbow font=34 align=center anchor=left,top,right
countdown midnight_in at=0,66 size=480,0 text="Midnight in" anchor=left,top,right value=3725
button celebrate at=0,164 size=480,44 text=Celebrate icon=sparkles style=accent effect=confetti anchor=left,top,right
]=],
	},
	{
		name = "Share the Wi-Fi",
		icon = "wifi",
		hint = "Guests scan it instead of typing",
		form = true,
		text = [=[
megui form 1
form title="Share the Wi-Fi" size=340,369
icon wifi at=0,0 size=340,44 icon=wifi style=accent anchor=left,top,right
label label at=0,56 size=340,0 text="Guests welcome" style=title anchor=left,top,right
qr qr at=0,93 size=340,200 anchor=left,top,right value="WIFI:T:WPA;S:Our home;P:make your own;;"
label label2 at=0,305 size=340,0 text="Point the camera of your phone at it." style=dim anchor=left,top,right
button print_it at=0,335 size=340,34 text="Print it" icon=printer anchor=left,top,right
]=],
	},
}
