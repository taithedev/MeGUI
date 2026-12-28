-- Made by tools/presets.mjs
return {
	{
		name = "Sales overview",
		icon = "trending-up",
		hint = "Four numbers, a chart and the best products",
		form = true,
		text = [=[
megui form 1
form title="Sales overview" size=760,552
stat revenue at=0,0 size=181,0 text=Revenue hint="+12%" style=success value="$48,120"
stat orders at=193,0 size=181,0 text=Orders hint="+4%" style=success value=1,284
stat customers at=386,0 size=181,0 text=Customers hint="+9%" style=success value=862
stat returns at=579,0 size=181,0 text=Returns hint=+3 style=warning anchor=left,top,right value=18
card this_month at=0,104 size=467,248 text="This month" icon=chart
  chart revenue2 at=0,0 size=439,190 text=Revenue items="12\n18\n15\n22\n28\n26\n34\n31\n40" style=area anchor=left,top,right
card by_country at=479,104 size=281,248 text="By country" icon=globe anchor=left,top,right
  donut donut at=0,0 size=253,190 items="USA = 42\nGermany = 23\nJapan = 18\nOther = 17" anchor=left,top,right
card best_products at=0,364 size=760,188 text="Best products" icon=award anchor=left,top,right
  table table at=0,0 size=732,130 items="Product | Sold | Total\nLamp | 320 | $9,600\nChair | 184 | $22,080\nDesk | 92 | $27,600" anchor=left,top,right
]=],
	},
	{
		name = "Server monitor",
		icon = "server",
		hint = "Processor, memory, disk and a log",
		form = true,
		text = [=[
megui form 1
form title="Server monitor" size=720,600
card processor at=0,0 size=171,182 text=Processor icon=cpu
  gauge of_16_cores at=0,0 size=143,0 text="of 16 cores" format="%.0f%%" anchor=left,top,right value=38
card memory at=183,0 size=171,182 text=Memory icon=database
  gauge of_64_gb at=0,0 size=143,0 text="of 64 GB" format="%.0f%%" anchor=left,top,right value=71
card disk at=366,0 size=171,182 text=Disk icon=hard-drive
  gauge of_2_tb at=0,0 size=143,0 text="of 2 TB" format="%.0f%%" anchor=left,top,right value=55
card network at=549,0 size=171,182 text=Network icon=wifi anchor=left,top,right
  gauge of_1_gbit at=0,0 size=143,0 text="of 1 Gbit" format="%.0f%%" anchor=left,top,right value=24
card requests_per_second at=0,194 size=720,208 text="Requests per second" icon=activity anchor=left,top,right
  chart requests at=0,0 size=692,150 text=Requests items="120\n180\n150\n240\n210\n320\n290\n410\n380" style=line anchor=left,top,right
table table at=0,414 size=720,140 items="Service | State | Uptime\nweb | running | 41 days\ndatabase | running | 41 days\nmail | restarting | 2 min" anchor=left,top,right
button restart_mail at=0,566 size=354,34 text="Restart mail" icon=refresh
button open_the_log at=366,566 size=354,34 text="Open the log" icon=file-text anchor=left,top,right
]=],
	},
	{
		name = "Website statistics",
		icon = "eye",
		hint = "Visitors, pages and where they come from",
		form = true,
		text = [=[
megui form 1
form title="Website statistics" size=700,532
stat visitors at=0,0 size=225,0 text=Visitors hint="+18%" style=success value=24,310
stat pages_read at=237,0 size=225,0 text="Pages read" hint="+7%" style=success value=91,204
stat time at=474,0 size=226,0 text=Time hint="+0:12" style=success anchor=left,top,right value="3:42"
card visitors2 at=0,104 size=700,228 text=Visitors icon=users anchor=left,top,right
  chart visitors3 at=0,0 size=672,170 text=Visitors items="310\n420\n380\n510\n640\n590\n720" style=bars anchor=left,top,right
card pages at=0,344 size=344,188 text=Pages icon=file-text
  table table at=0,0 size=316,130 items="Page | Visits\n/ | 9,210\n/docs | 6,034\n/blog | 3,100" anchor=left,top,right
card come_from at=356,344 size=344,188 text="Come from" icon=link anchor=left,top,right
  donut donut at=0,0 size=316,130 items="Search = 55\nLinks = 25\nSocial = 20" anchor=left,top,right
]=],
	},
	{
		name = "Fitness",
		icon = "heart-pulse",
		hint = "Steps, pulse and goals of the day",
		form = true,
		text = [=[
megui form 1
form title=Fitness size=520,530
avatar good_morning_ada at=0,0 size=520,0 text="Good morning, Ada" hint="2 of 3 goals done" style=online anchor=left,top,right
gauge steps at=0,56 size=165,0 text=Steps format="%.0f%%" value=82
gauge calories at=177,56 size=165,0 text=Calories format="%.0f%%" value=64
gauge sleep at=354,56 size=166,0 text=Sleep format="%.0f%%" anchor=left,top,right value=91
card pulse at=0,192 size=520,188 text=Pulse icon=heart anchor=left,top,right
  chart pulse2 at=0,0 size=492,130 text=Pulse items="62\n65\n70\n92\n121\n98\n74\n68" style=line anchor=left,top,right
stat distance at=0,392 size=254,0 text=Distance hint=+0.8 style=success value="6.2 km"
stat active at=266,392 size=254,0 text=Active hint=+12 style=success anchor=left,top,right value="54 min"
button start_a_workout at=0,496 size=520,34 text="Start a workout" icon=play style=accent anchor=left,top,right
]=],
	},
	{
		name = "Smart home",
		icon = "home",
		hint = "Lights, warmth and doors",
		form = true,
		text = [=[
megui form 1
form title="Smart home" size=560,406
tile living_room at=0,0 size=274,0 text="Living room" hint="4 lights on" icon=bulb value=true
tile kitchen at=286,0 size=274,0 text=Kitchen hint=Off icon=bulb anchor=left,top,right
tile front_door at=0,74 size=274,0 text="Front door" hint=Locked icon=lock value=true
tile music at=286,74 size=274,0 text=Music hint=Jazz icon=music anchor=left,top,right value=true
card warmth at=0,148 size=274,208 text=Warmth icon=thermometer
  knob degrees at=0,0 size=246,0 text=Degrees min=14 max=28 anchor=left,top,right value=21
  combo mode at=0,116 size=246,0 text=Mode items="Home\nAway\nNight" anchor=left,top,right value=0
card energy at=286,148 size=274,208 text=Energy icon=zap anchor=left,top,right
  gauge of_a_usual_day at=0,0 size=246,0 text="of a usual day" format="%.0f%%" anchor=left,top,right value=47
slider all_lights at=0,368 size=560,0 text="All lights" min=0 max=100 format="%.0f%%" anchor=left,top,right value=60
]=],
	},
	{
		name = "Stocks",
		icon = "chart-candles",
		hint = "Prices, a chart and a watch list",
		form = true,
		text = [=[
megui form 1
form title=Stocks size=680,412
stat portfolio at=0,0 size=218,0 text=Portfolio hint="+1.8%" style=success value="$124,300"
stat today at=230,0 size=218,0 text=Today hint="+1.8%" style=success value="+$2,210"
stat cash at=460,0 size=220,0 text=Cash hint="0%" style=info anchor=left,top,right value="$8,400"
card one_year at=0,104 size=400,278 text="One year" icon=chart-line
  chart value at=0,0 size=372,220 text=Value items="82\n88\n85\n93\n97\n91\n104\n112\n108\n118\n124" style=line anchor=left,top,right
card watching at=412,104 size=268,278 text=Watching icon=eye anchor=left,top,right
  table table at=0,0 size=240,220 items="Name | Price | Day\nACME | 212.40 | +2.1\nGLOBEX | 98.15 | -0.6\nINITECH | 41.02 | +0.3" anchor=left,top,right
label label at=0,394 size=680,0 text="Example data. This form does not place orders." style=dim anchor=left,top,right
]=],
	},
	{
		name = "Game server",
		icon = "gamepad",
		hint = "Players, ping and a console",
		form = true,
		text = [=[
megui form 1
form title="Game server" size=640,426
stat players at=0,0 size=205,0 text=Players hint=+6 style=success value="38 / 64"
stat ping at=217,0 size=205,0 text=Ping hint=-3 style=success value="24 ms"
stat uptime at=434,0 size=206,0 text=Uptime style=info anchor=left,top,right value="9 days"
card console at=0,104 size=376,276 text=Console icon=terminal
  textarea textarea at=0,0 size=348,170 style="read only" anchor=left,top,right value="[12:01] Ada joined\n[12:03] Linus joined\n[12:04] Map changed to Harbor"
  input input at=0,182 size=348,0 hint="Type a command" anchor=left,top,right
card players2 at=388,104 size=252,276 text=Players icon=users anchor=left,top,right
  list list at=0,0 size=224,218 items="Ada\nLinus\nGrace\nAlan" icon=user anchor=left,top,right value=0
button restart at=0,392 size=205,34 text=Restart icon=refresh style=danger
button change_map at=217,392 size=205,34 text="Change map" icon=map
button save_the_world at=434,392 size=206,34 text="Save the world" icon=save style=accent anchor=left,top,right
]=],
	},
	{
		name = "Weather",
		icon = "cloud-sun",
		hint = "Now, the next hours and the week",
		form = true,
		text = [=[
megui form 1
form title=Weather size=460,472 background=clouds backdrop=40
icon cloud_sun at=0,0 size=224,72 icon=cloud-sun style=accent
label label at=236,0 size=224,0 text="21°" style=gradient font=44 align=center anchor=left,top,right
label label2 at=0,84 size=460,0 text="Berlin, a few clouds" style=dim anchor=left,top,right
card next_hours at=0,114 size=460,178 text="Next hours" icon=clock anchor=left,top,right
  chart degrees at=0,0 size=432,120 text=Degrees items="18\n20\n21\n23\n22\n19\n17" style=area anchor=left,top,right
table table at=0,304 size=460,130 items="Day | Low | High\nMonday | 14 | 23\nTuesday | 13 | 19\nWednesday | 11 | 17" anchor=left,top,right
badge rain at=0,446 size=224,0 text=Rain hint="20%" style=info
badge wind at=236,446 size=224,0 text=Wind hint="12 km/h" style=success anchor=left,top,right
]=],
	},
}
