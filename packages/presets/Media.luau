-- Made by tools/presets.mjs
return {
	{
		name = "Music player",
		icon = "music",
		hint = "Cover, title and the buttons",
		form = true,
		text = [=[
megui form 1
form title="Music player" size=360,413 background=waveform backdrop=45
effect effect at=0,0 size=360,190 anchor=left,top,right value=orbs
label label at=0,202 size=360,0 text="Northern Lights" style=shimmer font=22 align=center anchor=left,top,right
label label2 at=0,249 size=360,0 text="The Demo Band" style=dim anchor=left,top,right
slider position at=0,279 size=360,0 text=Position min=0 max=100 format="%.0f%%" anchor=left,top,right value=35
button skip_back at=0,329 size=112,34 icon=skip-back style=glass
button play at=124,329 size=112,34 icon=play style=accent
button skip_forward at=248,329 size=112,34 icon=skip-forward style=glass anchor=left,top,right
slider volume at=0,375 size=360,0 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
]=],
	},
	{
		name = "Video player",
		icon = "film",
		hint = "A picture with everything below it",
		form = true,
		text = [=[
megui form 1
form title="Video player" size=680,472
effect effect at=0,0 size=680,330 anchor=left,top,right value=skyline
slider position at=0,342 size=680,0 text=Position min=0 max=100 format="%.0f%%" anchor=left,top,right value=22
button skip_back at=0,392 size=161,34 icon=skip-back
button play at=173,392 size=161,34 text=Play icon=play style=accent
button skip_forward at=346,392 size=161,34 icon=skip-forward
button full_screen at=519,392 size=161,34 text="Full screen" icon=maximize anchor=left,top,right
combo quality at=0,438 size=218,0 text=Quality items="4K\n1080p\n720p" value=1
combo subtitles at=230,438 size=218,0 text=Subtitles items="None\nEnglish\nDeutsch" value=1
combo speed at=460,438 size=220,0 text=Speed items="0.5x\n1x\n1.5x\n2x" anchor=left,top,right value=1
]=],
	},
	{
		name = "Mixer",
		icon = "sliders",
		hint = "Four channels with knobs",
		form = true,
		text = [=[
megui form 1
form title=Mixer size=620,414
card drums at=0,0 size=146,318 text=Drums icon=music
  knob volume at=0,0 size=118,0 text=Volume anchor=left,top,right value=80
  knob pan at=0,116 size=118,0 text=Pan min=-50 max=50 anchor=left,top,right value=0
  toggle mute at=0,232 size=118,0 text=Mute anchor=left,top,right
card bass at=158,0 size=146,318 text=Bass icon=music
  knob volume2 at=0,0 size=118,0 text=Volume anchor=left,top,right value=70
  knob pan2 at=0,116 size=118,0 text=Pan min=-50 max=50 anchor=left,top,right value=0
  toggle mute2 at=0,232 size=118,0 text=Mute anchor=left,top,right
card voice at=316,0 size=146,318 text=Voice icon=music
  knob volume3 at=0,0 size=118,0 text=Volume anchor=left,top,right value=90
  knob pan3 at=0,116 size=118,0 text=Pan min=-50 max=50 anchor=left,top,right value=0
  toggle mute3 at=0,232 size=118,0 text=Mute anchor=left,top,right
card keys at=474,0 size=146,318 text=Keys icon=music anchor=left,top,right
  knob volume4 at=0,0 size=118,0 text=Volume anchor=left,top,right value=60
  knob pan4 at=0,116 size=118,0 text=Pan min=-50 max=50 anchor=left,top,right value=0
  toggle mute4 at=0,232 size=118,0 text=Mute anchor=left,top,right
slider everything at=0,330 size=620,0 text=Everything min=0 max=100 format="%.0f%%" anchor=left,top,right value=82
button play at=0,380 size=198,34 text=Play icon=play style=accent
button stop at=210,380 size=198,34 text=Stop icon=square
button record at=420,380 size=200,34 text=Record icon=circle style=danger anchor=left,top,right
]=],
	},
	{
		name = "Photo editor",
		icon = "image",
		hint = "A picture and its sliders",
		form = true,
		text = [=[
megui form 1
form title="Photo editor" size=720,426
effect effect at=0,0 size=442,380 value=sunset
card adjust at=454,0 size=266,380 text=Adjust icon=sliders anchor=left,top,right
  slider light at=0,0 size=238,0 text=Light min=-100 max=100 anchor=left,top,right value=10
  slider contrast at=0,50 size=238,0 text=Contrast min=-100 max=100 anchor=left,top,right value=15
  slider color at=0,100 size=238,0 text=Color min=-100 max=100 anchor=left,top,right value=5
  slider warmth at=0,150 size=238,0 text=Warmth min=-100 max=100 anchor=left,top,right value=20
  combo filter at=0,200 size=238,0 text=Filter items="None\nFilm\nBlack and white\nDream" anchor=left,top,right value=0
  button reset at=0,246 size=238,34 text=Reset icon=rotate-left anchor=left,top,right
button crop at=0,392 size=232,34 text=Crop icon=crop
button turn at=244,392 size=232,34 text=Turn icon=rotate-right
button save at=488,392 size=232,34 text=Save icon=save style=accent anchor=left,top,right
]=],
	},
	{
		name = "Podcast",
		icon = "mic",
		hint = "Episodes and what plays now",
		form = true,
		text = [=[
megui form 1
form title=Podcast size=520,370
avatar the_machine_hour at=0,0 size=520,0 text="The Machine Hour" hint="42 episodes" style=online anchor=left,top,right
list list at=0,56 size=520,160 items="42: How to draw glass\n41: Colors\n40: A talk with Grace\n39: Sound" icon=headphones anchor=left,top,right value=0
card n42_how_to_draw_glass at=0,228 size=520,142 text="42: How to draw glass" icon=headphones anchor=left,top,right
  slider position at=0,0 size=492,0 text=Position min=0 max=54 format="%.0f min" anchor=left,top,right value=12
  button n15_s at=0,50 size=156,34 text="-15 s" icon=rotate-left
  button play at=168,50 size=156,34 text=Play icon=play style=accent
  button n30_s at=336,50 size=156,34 text="+30 s" icon=rotate-right anchor=left,top,right
]=],
	},
	{
		name = "Gallery",
		icon = "gallery",
		hint = "Pictures in rows",
		form = true,
		text = [=[
megui form 1
form title=Gallery size=600,340
input input at=0,0 size=441,0 hint="Find a picture" style=search
combo combo at=453,0 size=147,0 items="Newest\nOldest\nName" anchor=left,top,right value=0
effect effect at=0,46 size=192,120 value=ocean
effect effect2 at=204,46 size=192,120 value=mountains
effect effect3 at=408,46 size=192,120 anchor=left,top,right value=forest
effect effect4 at=0,178 size=192,120 value=galaxy
effect effect5 at=204,178 size=192,120 value=rainbow
effect effect6 at=408,178 size=192,120 anchor=left,top,right value=lanterns
pages pages at=0,310 size=600,0 max=8 anchor=left,top,right value=1
]=],
	},
	{
		name = "Recorder",
		icon = "circle",
		hint = "A big button and the level",
		form = true,
		text = [=[
megui form 1
form title=Recorder size=360,333
label label at=0,0 size=360,0 text="00:12" style=gradient font=44 align=center anchor=left,top,right
effect effect at=0,81 size=360,110 anchor=left,top,right value=equalizer
combo microphone at=0,203 size=360,0 text=Microphone items="Built in\nHeadset" anchor=left,top,right value=0
slider level at=0,249 size=360,0 text=Level min=0 max=100 format="%.0f%%" anchor=left,top,right value=65
button pause at=0,299 size=174,34 text=Pause icon=pause
button stop at=186,299 size=174,34 text=Stop icon=square style=danger anchor=left,top,right
]=],
	},
	{
		name = "Equalizer",
		icon = "sliders",
		hint = "Six bands and what they do",
		form = true,
		text = [=[
megui form 1
form title=Equalizer size=460,386
visualizer visualizer at=0,0 size=460,90 style=mirror anchor=left,top,right
segmented segmented at=0,102 size=460,0 items="Flat\nRock\nVoice\nNight" anchor=left,top,right value=1
equalizer equalizer at=0,150 size=460,190 items="60\n150\n400\n1k\n2.4k\n15k" min=-12 max=12 anchor=left,top,right value=4,2,-1,1,3,5
button reset at=0,352 size=224,34 text=Reset icon=rotate-left
button keep_it at=236,352 size=224,34 text="Keep it" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Radio",
		icon = "radio",
		hint = "What plays now, with moving bars",
		form = true,
		text = [=[
megui form 1
form title=Radio size=400,441
ticker now_northern_lights_by at=0,0 size=400,0 text="Now: Northern Lights by The Demo Band   *   Next: Harbor at Night" step=45 anchor=left,top,right
visualizer visualizer at=0,42 size=400,110 style=bars anchor=left,top,right
label label at=0,164 size=400,0 text="Night radio" style=title anchor=left,top,right
slider volume at=0,201 size=400,0 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
button skip_back at=0,251 size=125,34 icon=skip-back style=glass
button play at=137,251 size=125,34 icon=play style=accent
button skip_forward at=274,251 size=126,34 icon=skip-forward style=glass anchor=left,top,right
activity activity at=0,297 size=400,0 items="Northern Lights | The Demo Band | now\nSlow Train | Ada and the Engines | 4 min\nPaper Boats | Grace | 9 min" anchor=left,top,right value=0
]=],
	},
}
