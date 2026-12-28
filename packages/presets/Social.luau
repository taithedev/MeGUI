-- Made by tools/presets.mjs
return {
	{
		name = "Chat",
		icon = "chat",
		hint = "People on the left, words on the right",
		form = true,
		text = [=[
megui form 1
form title=Chat size=680,374
card chats at=0,0 size=222,374 text=Chats icon=users
  input input at=0,0 size=194,0 hint=Find style=search anchor=left,top,right
  list list at=0,46 size=194,270 items="Ada\nLinus\nTeam\nGrace" icon=user anchor=left,top,right value=0
card ada at=234,0 size=446,374 text=Ada icon=chat anchor=left,top,right
  textarea textarea at=0,0 size=418,264 style="read only" anchor=left,top,right value="Ada: Did you see the new version?\nYou: Yes! The colors are great.\nAda: Shall we send it?"
  input input2 at=0,276 size=338,0 hint="Write something"
  button send at=350,276 size=68,34 icon=send style=accent anchor=left,top,right
]=],
	},
	{
		name = "Profile page",
		icon = "user-circle",
		hint = "Who somebody is, with numbers",
		form = true,
		text = [=[
megui form 1
form title="Profile page" size=440,368 background=mesh backdrop=35
effect effect at=0,0 size=440,90 anchor=left,top,right value=ribbons
avatar ada_lovelace at=0,102 size=440,0 text="Ada Lovelace" hint="@ada, London" style=online anchor=left,top,right
markdown markdown at=0,158 size=440,0 text="Numbers, machines and **poetry**." anchor=left,top,right
stat posts at=0,190 size=214,0 text=Posts style=info value=128
stat followers at=226,190 size=214,0 text=Followers hint=+31 style=success anchor=left,top,right value=2,410
chips chips at=0,294 size=440,0 items="Math\nMusic\nBooks" anchor=left,top,right value=0,1,2
button message at=0,334 size=214,34 text=Message icon=send
button follow at=226,334 size=214,34 text=Follow icon=user-plus style=accent anchor=left,top,right
]=],
	},
	{
		name = "New post",
		icon = "edit",
		hint = "Text, a picture and who sees it",
		form = true,
		text = [=[
megui form 1
form title="New post" size=440,364
avatar ada_lovelace at=0,0 size=440,0 text="Ada Lovelace" hint="Posts to everybody" style=online anchor=left,top,right
textarea textarea at=0,56 size=440,120 anchor=left,top,right
button picture at=0,188 size=138,34 text=Picture icon=image style=ghost
button place at=150,188 size=138,34 text=Place icon=map-pin style=ghost
button feeling at=300,188 size=140,34 text=Feeling icon=smile style=ghost anchor=left,top,right
combo who_sees_it at=0,234 size=440,0 text="Who sees it" items="Everybody\nFriends\nOnly me" anchor=left,top,right value=1
toggle allow_answers at=0,280 size=440,0 text="Allow answers" anchor=left,top,right value=true
button post_it at=0,320 size=440,44 text="Post it" icon=send style=accent anchor=left,top,right
]=],
	},
	{
		name = "Send feedback",
		icon = "heart",
		hint = "Stars and a few words",
		form = true,
		text = [=[
megui form 1
form title="Send feedback" size=380,336
label label at=0,0 size=380,0 text="How do you like it?" style=title anchor=left,top,right
rating your_rating at=0,37 size=380,0 text="Your rating" anchor=left,top,right value=4
chips chips at=0,79 size=380,0 items="Fast\nPretty\nEasy\nUseful" anchor=left,top,right value=1
label label2 at=0,119 size=380,0 text="What could be better?" anchor=left,top,right
textarea textarea at=0,150 size=380,90 anchor=left,top,right
checkbox you_may_ask_me_about_i at=0,252 size=380,0 text="You may ask me about it" anchor=left,top,right
button send at=0,292 size=380,44 text=Send icon=send style=accent anchor=left,top,right
]=],
	},
	{
		name = "Survey",
		icon = "list-check",
		hint = "One question at a time",
		form = true,
		text = [=[
megui form 1
form title=Survey size=460,295
progress question_3_of_8 at=0,0 size=460,0 text="Question 3 of 8" anchor=left,top,right value=37
label label at=0,46 size=460,0 text="How often do you use it?" style=title anchor=left,top,right
radio radio at=0,83 size=460,0 items="Every day\nEvery week\nSometimes\nThis is the first time" anchor=left,top,right value=0
slider how_easy_is_it at=0,211 size=460,0 text="How easy is it?" min=0 max=10 anchor=left,top,right value=8
button back at=0,261 size=224,34 text=Back icon=arrow-left
button next at=236,261 size=224,34 text=Next icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Video call",
		icon = "video",
		hint = "A big picture and the buttons below",
		form = true,
		text = [=[
megui form 1
form title="Video call" size=640,382
effect effect at=0,0 size=640,280 anchor=left,top,right value=bokeh
avatar ada at=0,292 size=314,0 text=Ada hint=Talking style=online
avatar linus at=326,292 size=314,0 text=Linus hint=Muted style=busy anchor=left,top,right
button mute at=0,348 size=151,34 text=Mute icon=mic
button camera at=163,348 size=151,34 text=Camera icon=video
button share at=326,348 size=151,34 text=Share icon=monitor
button leave at=489,348 size=151,34 text=Leave icon=phone style=danger anchor=left,top,right
]=],
	},
	{
		name = "Mailbox",
		icon = "inbox",
		hint = "Folders, messages and the text",
		form = true,
		text = [=[
megui form 1
form title=Mailbox size=760,340
list list at=0,0 size=147,340 items="Inbox\nStarred\nSent\nDrafts\nTrash" icon=inbox value=0
list list2 at=159,0 size=220,340 items="Ada: The new version\nLinus: Tests\nGrace: Lunch?" icon=mail value=0
card the_new_version at=391,0 size=369,340 text="The new version" icon=mail anchor=left,top,right
  avatar ada_lovelace at=0,0 size=341,0 text="Ada Lovelace" hint="to you, 09:14" style=online anchor=left,top,right
  markdown markdown at=0,56 size=341,0 text="Hello,\n\nthe **new version** is ready. Have a look when you have time." anchor=left,top,right
  button reply at=0,188 size=105,34 text=Reply icon=reply style=accent
  button forward at=117,188 size=105,34 text=Forward icon=forward
  button trash at=234,188 size=107,34 icon=trash style=danger anchor=left,top,right
]=],
	},
	{
		name = "Friends list",
		icon = "users",
		hint = "Who is there right now",
		form = true,
		text = [=[
megui form 1
form title="Friends list" size=320,364
input input at=0,0 size=320,0 hint="Find a friend" style=search anchor=left,top,right
label label at=0,46 size=320,0 text="Here now" style=dim anchor=left,top,right
avatar ada at=0,76 size=320,0 text=Ada hint="Plays Harbor" style=online anchor=left,top,right
avatar linus at=0,132 size=320,0 text=Linus hint="In the menu" style=online anchor=left,top,right
label label2 at=0,188 size=320,0 text=Away style=dim anchor=left,top,right
avatar grace at=0,218 size=320,0 text=Grace hint="Back at 8" style=away anchor=left,top,right
avatar alan at=0,274 size=320,0 text=Alan hint="Do not disturb" style=busy anchor=left,top,right
button add_a_friend at=0,330 size=320,34 text="Add a friend" icon=user-plus style=accent anchor=left,top,right
]=],
	},
	{
		name = "Event page",
		icon = "party",
		hint = "What, when, and who comes",
		form = true,
		text = [=[
megui form 1
form title="Event page" size=460,256 background=fireworks backdrop=45
label label at=0,0 size=460,0 text="New Year Party" style=rainbow font=28 align=center anchor=left,top,right
label label2 at=0,56 size=460,0 text="31 December, 20:00, at Ada's" style=dim anchor=left,top,right
markdown markdown at=0,86 size=460,0 text="Bring something to eat. There is **music** and a fire outside." anchor=left,top,right
stat come at=0,118 size=224,0 text=Come hint=+3 style=success value=18
stat maybe at=236,118 size=224,0 text=Maybe style=info anchor=left,top,right value=5
button i_cannot at=0,222 size=145,34 text="I cannot"
button maybe2 at=157,222 size=145,34 text=Maybe
button i_come at=314,222 size=146,34 text="I come" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Group chat",
		icon = "chat",
		hint = "Bubbles, names and times",
		form = true,
		text = [=[
megui form 1
form title="Group chat" size=460,300
bubble did_anybody_see_the_ne at=0,0 size=460,0 text="Did anybody see the new build?" hint="Ada | 10:24" anchor=left,top,right
bubble it_is_up_since_this_mo at=0,77 size=460,0 text="It is up since this morning." style=mine anchor=left,top,right
bubble the_glass_looks_great at=0,124 size=460,0 text="The glass looks great. Can we make the corners a bit rounder?" hint="Linus | 10:31" anchor=left,top,right
bubble on_it at=0,219 size=460,0 text="On it." style=mine anchor=left,top,right
input input at=0,266 size=373,0 hint="Write something"
button send at=385,266 size=75,34 icon=send style=accent anchor=left,top,right
]=],
	},
	{
		name = "What happened",
		icon = "bell",
		hint = "Everything new since yesterday",
		form = true,
		text = [=[
megui form 1
form title="What happened" size=440,286
segmented segmented at=0,0 size=440,0 items="Everything\nAbout me" anchor=left,top,right value=0
activity activity at=0,48 size=440,0 items="Ada liked your form | Night drive | 5 min\nLinus wrote to you | See you at eight? | 1 h\nGrace follows you | She has 12 forms | 3 h\nNew version | 1.13 is here | Yesterday" anchor=left,top,right value=0
button i_have_seen_it_all at=0,252 size=440,34 text="I have seen it all" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Business card",
		icon = "user",
		hint = "Who you are, and a code that opens it",
		form = true,
		text = [=[
megui form 1
form title="Business card" size=420,208
card card at=0,0 size=244,162
  avatar ada_lovelace at=0,0 size=216,0 text="Ada Lovelace" hint=Mathematician style=online anchor=left,top,right
  label label at=0,56 size=216,0 text="ada@example.com" style=dim anchor=left,top,right
  label label2 at=0,86 size=216,0 text=London style=dim anchor=left,top,right
qr qr at=256,0 size=164,140 anchor=left,top,right value="https://example.com/ada"
button send_it at=0,174 size=204,34 text="Send it" icon=send style=accent
button copy_the_link at=216,174 size=204,34 text="Copy the link" icon=copy anchor=left,top,right
]=],
	},
}
