-- Made by tools/presets.mjs
return {
	{
		name = "Main menu",
		icon = "gamepad",
		hint = "Title and five buttons",
		form = true,
		text = [=[
megui form 1
form title="Main menu" size=380,356 background=synthwave
label label at=0,32 size=380,0 text="NIGHT DRIVE" style=rainbow font=34 align=center anchor=left,top,right
label label2 at=0,98 size=380,0 text="Version 1.0" style=dim anchor=left,top,right
button play at=0,128 size=380,44 text=Play icon=play style=accent effect=shine motion=up anchor=left,top,right
button garage at=0,184 size=380,34 text=Garage icon=wrench style=glass anchor=left,top,right
button friends at=0,230 size=380,34 text=Friends icon=users style=glass anchor=left,top,right
button options at=0,276 size=380,34 text=Options icon=settings style=glass anchor=left,top,right
button quit at=0,322 size=380,34 text=Quit icon=log-out style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Pause menu",
		icon = "pause",
		hint = "What people need in the middle of a game",
		form = true,
		text = [=[
megui form 1
form title="Pause menu" size=320,330 opacity=92
label label at=0,0 size=320,0 text=Paused style=gradient font=28 align=center anchor=left,top,right
button go_on at=0,56 size=320,44 text="Go on" icon=play style=accent anchor=left,top,right
button save at=0,112 size=320,34 text=Save icon=save anchor=left,top,right
button load at=0,158 size=320,34 text=Load icon=folder anchor=left,top,right
button options at=0,204 size=320,34 text=Options icon=settings anchor=left,top,right
button main_menu at=0,250 size=320,34 text="Main menu" icon=home anchor=left,top,right
button quit at=0,296 size=320,34 text=Quit icon=log-out style=danger anchor=left,top,right
]=],
	},
	{
		name = "Game options",
		icon = "sliders",
		hint = "Picture, sound and controls",
		form = true,
		text = [=[
megui form 1
form title="Game options" size=520,300
tabs tabs at=0,0 size=520,254 items="Picture\nSound\nControls" anchor=left,top,right
  combo size at=0,0 size=520,0 text=Size items="1920 x 1080\n2560 x 1440\n3840 x 2160" anchor=left,top,right value=0
  combo quality at=0,46 size=520,0 text=Quality items="Low\nMedium\nHigh\nUltra" anchor=left,top,right value=2
  slider field_of_view at=0,92 size=520,0 text="Field of view" min=60 max=120 anchor=left,top,right value=90
  toggle full_screen at=0,142 size=520,0 text="Full screen" anchor=left,top,right value=true
  toggle wait_for_the_screen at=0,182 size=520,0 text="Wait for the screen" anchor=left,top,right value=true
  slider everything at=0,0 size=520,0 page=1 text=Everything min=0 max=100 format="%.0f%%" anchor=left,top,right value=80
  slider music at=0,50 size=520,0 page=1 text=Music min=0 max=100 format="%.0f%%" anchor=left,top,right value=50
  slider effects at=0,100 size=520,0 page=1 text=Effects min=0 max=100 format="%.0f%%" anchor=left,top,right value=90
  slider mouse_speed at=0,0 size=520,0 page=2 text="Mouse speed" min=1 max=100 anchor=left,top,right value=40
  toggle mouse_upside_down at=0,50 size=520,0 page=2 text="Mouse upside down" anchor=left,top,right
  key jump at=0,90 size=520,0 page=2 text=Jump anchor=left,top,right
  key run at=0,132 size=520,0 page=2 text=Run anchor=left,top,right
button back at=0,266 size=254,34 text=Back icon=arrow-left
button apply at=266,266 size=254,34 text=Apply icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Inventory",
		icon = "backpack",
		hint = "What you carry, and one thing up close",
		form = true,
		text = [=[
megui form 1
form title=Inventory size=600,344
card backpack at=0,0 size=352,344 text=Backpack icon=backpack
  list list at=0,0 size=324,240 items="Iron sword\nSmall shield\nHealth potion x3\nOld map\nRope" icon=box anchor=left,top,right value=0
  progress weight at=0,252 size=324,0 text=Weight anchor=left,top,right value=62
card iron_sword at=364,0 size=236,344 text="Iron sword" icon=sword anchor=left,top,right
  icon sword at=0,0 size=208,80 icon=sword style=accent anchor=left,top,right
  badge damage at=0,92 size=208,0 text=Damage hint=24 style=error anchor=left,top,right
  badge worth at=0,130 size=208,0 text=Worth hint=120 style=warning anchor=left,top,right
  markdown markdown at=0,168 size=208,0 text="Made by a smith in the *north*." anchor=left,top,right
  button take_it_in_hand at=0,200 size=208,34 text="Take it in hand" icon=hand style=accent anchor=left,top,right
  button drop_it at=0,246 size=208,34 text="Drop it" icon=trash style=danger anchor=left,top,right
]=],
	},
	{
		name = "Character",
		icon = "user",
		hint = "Name, looks and points",
		form = true,
		text = [=[
megui form 1
form title=Character size=540,292
card you at=0,0 size=264,246 text=You icon=user
  input name at=0,0 size=236,0 text=Name hint="Who are you?" anchor=left,top,right
  combo kind at=0,66 size=236,0 text=Kind items="Knight\nWizard\nThief" anchor=left,top,right value=1
  color hair at=0,112 size=236,0 text=Hair anchor=left,top,right value=#8A4B2A
  color clothes at=0,154 size=236,0 text=Clothes anchor=left,top,right value=#3C5AA6
card points_5_left at=276,0 size=264,246 text="Points, 5 left" icon=star anchor=left,top,right
  slider strength at=0,0 size=236,0 text=Strength min=0 max=10 anchor=left,top,right value=4
  slider magic at=0,50 size=236,0 text=Magic min=0 max=10 anchor=left,top,right value=8
  slider speed at=0,100 size=236,0 text=Speed min=0 max=10 anchor=left,top,right value=5
  slider luck at=0,150 size=236,0 text=Luck min=0 max=10 anchor=left,top,right value=3
button by_chance at=0,258 size=264,34 text="By chance" icon=dice
button begin at=276,258 size=264,34 text=Begin icon=play style=accent anchor=left,top,right
]=],
	},
	{
		name = "Skill tree",
		icon = "tree",
		hint = "Three ways to become better",
		form = true,
		text = [=[
megui form 1
form title="Skill tree" size=620,316
stat points_to_use at=0,0 size=620,0 text="Points to use" hint="Level 12" style=info anchor=left,top,right value=3
card fight at=0,104 size=198,166 text=Fight icon=sword
  checkbox strong_hit at=0,0 size=170,0 text="Strong hit" anchor=left,top,right value=true
  checkbox block at=0,40 size=170,0 text=Block anchor=left,top,right value=true
  checkbox whirl at=0,80 size=170,0 text=Whirl anchor=left,top,right
card magic at=210,104 size=198,166 text=Magic icon=sparkles
  checkbox fire at=0,0 size=170,0 text=Fire anchor=left,top,right value=true
  checkbox ice at=0,40 size=170,0 text=Ice anchor=left,top,right
  checkbox storm at=0,80 size=170,0 text=Storm anchor=left,top,right
card hide at=420,104 size=200,166 text=Hide icon=moon anchor=left,top,right
  checkbox quiet_steps at=0,0 size=172,0 text="Quiet steps" anchor=left,top,right value=true
  checkbox lock_picking at=0,40 size=172,0 text="Lock picking" anchor=left,top,right
  checkbox shadow at=0,80 size=172,0 text=Shadow anchor=left,top,right
button take_them_back at=0,282 size=304,34 text="Take them back" icon=rotate-left
button learn at=316,282 size=304,34 text=Learn icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Leaderboard",
		icon = "trophy",
		hint = "Who is best this week",
		form = true,
		text = [=[
megui form 1
form title=Leaderboard size=460,392
label label at=0,0 size=460,0 text="Best of the week" style=gradient font=24 align=center anchor=left,top,right
tabs tabs at=0,50 size=460,224 items="This week\nAll time" anchor=left,top,right
  table table at=0,0 size=460,180 items="Place | Name | Points\n1 | Ada | 12,400\n2 | Linus | 11,050\n3 | Grace | 9,870\n4 | You | 9,120" anchor=left,top,right
  table table2 at=0,0 size=460,180 page=1 items="Place | Name | Points\n1 | Grace | 98,200\n2 | Ada | 91,300" anchor=left,top,right
alert n750_points_to_place_3 at=0,286 size=460,0 text="750 points to place 3" hint="Two good rounds are enough." style=info anchor=left,top,right
button play_a_round at=0,358 size=460,34 text="Play a round" icon=play style=accent anchor=left,top,right
]=],
	},
	{
		name = "Mission",
		icon = "target",
		hint = "What to do and what one gets",
		form = true,
		text = [=[
megui form 1
form title=Mission size=460,359
crumbs crumbs at=0,0 size=460,0 items="Harbor\nMissions\nThe lost ship" anchor=left,top,right value=2
label label at=0,40 size=460,0 text="The lost ship" style=title anchor=left,top,right
markdown markdown at=0,77 size=460,0 text="Find the captain and bring the **map** back." anchor=left,top,right
card goals at=0,109 size=460,166 text=Goals icon=target anchor=left,top,right
  checkbox talk_to_the_guard at=0,0 size=432,0 text="Talk to the guard" anchor=left,top,right value=true
  checkbox find_the_captain at=0,40 size=432,0 text="Find the captain" anchor=left,top,right
  checkbox bring_the_map_back at=0,80 size=432,0 text="Bring the map back" anchor=left,top,right
badge gold at=0,287 size=224,0 text=Gold hint=250 style=warning
badge points at=236,287 size=224,0 text=Points hint=1,200 style=success anchor=left,top,right
button not_now at=0,325 size=224,34 text="Not now"
button take_it at=236,325 size=224,34 text="Take it" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Shop keeper",
		icon = "store",
		hint = "Buy and sell",
		form = true,
		text = [=[
megui form 1
form title="Shop keeper" size=560,292
avatar marla at=0,0 size=560,0 text=Marla hint="Everything has its price." style=online anchor=left,top,right
list list at=0,56 size=328,190 items="Health potion, 25\nRope, 10\nLantern, 40\nSilver ring, 220" icon=tag value=0
card lantern at=340,56 size=220,190 text=Lantern icon=lamp anchor=left,top,right
  markdown markdown at=0,0 size=192,0 text="Burns for a whole night." anchor=left,top,right
  number how_many at=0,32 size=192,0 text="How many" min=1 max=9 anchor=left,top,right value=1
  badge costs at=0,76 size=192,0 text=Costs hint=40 style=warning anchor=left,top,right
badge your_gold at=0,258 size=178,0 text="Your gold" hint=315 style=warning
button sell at=190,258 size=178,34 text=Sell
button buy at=380,258 size=180,34 text=Buy icon=coins style=accent anchor=left,top,right
]=],
	},
	{
		name = "Lobby",
		icon = "users",
		hint = "Before the round begins",
		form = true,
		text = [=[
megui form 1
form title=Lobby size=600,250
card team_blue at=0,0 size=294,158 text="Team blue" icon=flag
  avatar ada at=0,0 size=266,0 text=Ada hint=Ready style=online anchor=left,top,right
  avatar linus at=0,56 size=266,0 text=Linus hint=Ready style=online anchor=left,top,right
card team_red at=306,0 size=294,158 text="Team red" icon=flag anchor=left,top,right
  avatar grace at=0,0 size=266,0 text=Grace hint="Not ready" style=away anchor=left,top,right
  avatar alan at=0,56 size=266,0 text=Alan hint=Ready style=online anchor=left,top,right
combo map at=0,170 size=294,0 text=Map items="Harbor\nCastle\nDesert" value=0
combo rounds at=306,170 size=294,0 text=Rounds items="3\n5\n7" anchor=left,top,right value=1
button leave at=0,216 size=192,34 text=Leave icon=log-out
button change_team at=204,216 size=192,34 text="Change team" icon=refresh
button ready at=408,216 size=192,34 text=Ready icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Game over",
		icon = "skull",
		hint = "The end, and once more",
		form = true,
		text = [=[
megui form 1
form title="Game over" size=380,306 background=embers backdrop=60
label label at=0,0 size=380,0 text="Game over" style=wave font=34 align=center anchor=left,top,right
stat points at=0,66 size=184,0 text=Points hint="New best!" style=success value=8,240
stat time at=196,66 size=184,0 text=Time style=info anchor=left,top,right value="12:40"
progress level_7 at=0,170 size=380,0 text="Level 7" anchor=left,top,right value=72
button once_more at=0,216 size=380,44 text="Once more" icon=refresh style=accent anchor=left,top,right
button main_menu at=0,272 size=380,34 text="Main menu" icon=home style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Bag with slots",
		icon = "backpack",
		hint = "24 places, health and what one costs",
		form = true,
		text = [=[
megui form 1
form title="Bag with slots" size=520,310
health health at=0,0 size=254,0 text=Health icon=heart max=100 value=72
health energy at=266,0 size=254,0 text=Energy icon=zap max=100 style=energy anchor=left,top,right value=45
slots bag at=0,50 size=520,0 text=Bag items="sword\nshield\nheart = 5\nkey = 2\nstar = 12\ngem\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n" max=8 anchor=left,top,right value=0
button use_it at=0,274 size=165,34 text="Use it" icon=hand style=accent
button sort at=177,274 size=165,34 text=Sort icon=sliders
hold throw_it_away at=354,274 size=166,0 text="Throw it away" icon=trash style=danger anchor=left,top,right
]=],
	},
	{
		name = "Fight",
		icon = "sword",
		hint = "Two sides, their health and what you can do",
		form = true,
		text = [=[
megui form 1
form title=Fight size=560,242 background=embers
card you at=0,0 size=274,196 text=You icon=user
  health health at=0,0 size=246,0 text=Health icon=heart max=100 anchor=left,top,right value=84
  health shield at=0,50 size=246,0 text=Shield icon=shield max=100 style=shield anchor=left,top,right value=40
  health energy at=0,100 size=246,0 text=Energy icon=zap max=100 style=energy anchor=left,top,right value=60
card cave_troll at=286,0 size=274,196 text="Cave troll" icon=skull anchor=left,top,right
  health health2 at=0,0 size=246,0 text=Health icon=heart max=100 anchor=left,top,right value=31
  health rage at=0,50 size=246,0 text=Rage icon=fire max=5 style=parts anchor=left,top,right value=4
  badge weak_against at=0,100 size=246,0 text="Weak against" hint=Fire style=error anchor=left,top,right
button hit at=0,208 size=131,34 text=Hit icon=sword style=accent
button fire at=143,208 size=131,34 text=Fire icon=fire
button block at=286,208 size=131,34 text=Block icon=shield
button run at=429,208 size=131,34 text=Run icon=wind style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Compare fighters",
		icon = "target",
		hint = "What two of them are good at",
		form = true,
		text = [=[
megui form 1
form title="Compare fighters" size=560,392
card ada_the_wizard at=0,0 size=274,268 text="Ada, the wizard" icon=sparkles
  radar radar at=0,0 size=246,210 items="Strength = 30\nMagic = 95\nSpeed = 55\nLuck = 70\nArmor = 25" max=100 anchor=left,top,right
card linus_the_knight at=286,0 size=274,268 text="Linus, the knight" icon=shield anchor=left,top,right
  radar radar2 at=0,0 size=246,210 items="Strength = 90\nMagic = 15\nSpeed = 40\nLuck = 45\nArmor = 95" max=100 anchor=left,top,right
segmented who_fights at=0,280 size=560,0 text="Who fights?" items="Ada\nLinus" anchor=left,top,right value=0
button fight at=0,348 size=560,44 text=Fight icon=sword style=accent anchor=left,top,right
]=],
	},
	{
		name = "Touch controls",
		icon = "gamepad",
		hint = "A stick and three buttons",
		form = true,
		text = [=[
megui form 1
form title="Touch controls" size=520,184
joystick move at=0,0 size=198,170 text=Move
card card at=321,0 size=199,184 anchor=left,top,right
  button jump at=0,0 size=171,34 text=Jump icon=arrow-up style=accent anchor=left,top,right
  button hit at=0,46 size=171,34 text=Hit icon=sword anchor=left,top,right
  button use at=0,92 size=171,34 text=Use icon=hand anchor=left,top,right
]=],
	},
	{
		name = "Daily reward",
		icon = "gift",
		hint = "Come back tomorrow for more",
		form = true,
		text = [=[
megui form 1
form title="Daily reward" size=440,268
label label at=0,0 size=440,0 text="Day 4 of 7" style=gradient font=28 align=center anchor=left,top,right
slots slots at=0,56 size=440,0 items="check\ncheck\ncheck\ngift\ngem\nstar\ntrophy" max=7 anchor=left,top,right value=3
countdown the_next_one_in at=0,126 size=440,0 text="The next one in" anchor=left,top,right value=40200
button take_it at=0,224 size=440,44 text="Take it" icon=gift style=accent effect=shine anchor=left,top,right
]=],
	},
}
