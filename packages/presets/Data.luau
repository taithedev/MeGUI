-- Made by tools/presets.mjs
return {
	{
		name = "Three numbers",
		icon = "trending-up",
		hint = "Three big numbers in a row",
		form = false,
		text = [=[
megui form 1
form title="Three numbers" size=560,92
stat visitors at=0,0 size=178,0 text=Visitors hint="+12%" style=success value=24,310
stat sales at=190,0 size=178,0 text=Sales hint="+4%" style=success value="$8,120"
stat errors at=380,0 size=180,0 text=Errors hint=+3 style=error anchor=left,top,right value=17
]=],
	},
	{
		name = "Chart card",
		icon = "chart",
		hint = "A chart with a choice of days",
		form = false,
		text = [=[
megui form 1
form title="Chart card" size=460,258
card visitors at=0,0 size=460,258 text=Visitors icon=chart anchor=left,top,right
  chart visitors2 at=0,0 size=432,160 text=Visitors items="12\n19\n15\n27\n24\n33\n29" style=area anchor=left,top,right
  chips chips at=0,172 size=432,0 items="Day\nWeek\nMonth" anchor=left,top,right value=1
]=],
	},
	{
		name = "Donut card",
		icon = "pie-chart",
		hint = "Parts of a whole",
		form = false,
		text = [=[
megui form 1
form title="Donut card" size=340,228
card where_it_goes at=0,0 size=340,228 text="Where it goes" icon=pie-chart anchor=left,top,right
  donut donut at=0,0 size=312,170 items="Home = 45\nFood = 30\nFun = 25" anchor=left,top,right
]=],
	},
	{
		name = "Two charts",
		icon = "chart-line",
		hint = "Bars next to a line",
		form = false,
		text = [=[
megui form 1
form title="Two charts" size=620,198
card sold at=0,0 size=304,198 text=Sold icon=chart
  chart sold2 at=0,0 size=276,140 text=Sold items="4\n7\n5\n9\n12" style=bars anchor=left,top,right
card earned at=316,0 size=304,198 text=Earned icon=trending-up anchor=left,top,right
  chart earned2 at=0,0 size=276,140 text=Earned items="40\n62\n58\n88\n120" style=line anchor=left,top,right
]=],
	},
	{
		name = "Table with search",
		icon = "table",
		hint = "Rows, a search and pages",
		form = false,
		text = [=[
megui form 1
form title="Table with search" size=520,248
input input at=0,0 size=520,0 hint="Find a row" style=search anchor=left,top,right
table table at=0,46 size=520,160 items="Name | City | Since\nAda | London | 2019\nGrace | New York | 2020\nLinus | Helsinki | 2022" anchor=left,top,right
pages pages at=0,218 size=520,0 max=9 anchor=left,top,right value=1
]=],
	},
	{
		name = "Goals",
		icon = "target",
		hint = "Three bars that fill up",
		form = false,
		text = [=[
megui form 1
form title=Goals size=320,184
card goals at=0,0 size=320,184 text=Goals icon=target anchor=left,top,right
  progress steps at=0,0 size=292,0 text=Steps anchor=left,top,right value=82
  progress water at=0,46 size=292,0 text=Water anchor=left,top,right value=50
  progress sleep at=0,92 size=292,0 text=Sleep anchor=left,top,right value=91
]=],
	},
	{
		name = "Three gauges",
		icon = "gauge",
		hint = "Round displays for a system",
		form = false,
		text = [=[
megui form 1
form title="Three gauges" size=440,124
gauge processor at=0,0 size=138,0 text=Processor format="%.0f%%" value=38
gauge memory at=150,0 size=138,0 text=Memory format="%.0f%%" value=71
gauge disk at=300,0 size=140,0 text=Disk format="%.0f%%" anchor=left,top,right value=55
]=],
	},
	{
		name = "Status badges",
		icon = "tag",
		hint = "What runs and what does not",
		form = false,
		text = [=[
megui form 1
form title="Status badges" size=300,102
badge website at=0,0 size=300,0 text=Website hint=Works style=success anchor=left,top,right
badge mail at=0,38 size=300,0 text=Mail hint=Slow style=warning anchor=left,top,right
badge backup at=0,76 size=300,0 text=Backup hint=Failed style=error anchor=left,top,right
]=],
	},
	{
		name = "Health and energy",
		icon = "heart",
		hint = "Bars for a game",
		form = false,
		text = [=[
megui form 1
form title="Health and energy" size=300,138
health health at=0,0 size=300,0 text=Health icon=heart max=100 anchor=left,top,right value=72
health energy at=0,50 size=300,0 text=Energy icon=zap max=100 style=energy anchor=left,top,right value=45
health lives at=0,100 size=300,0 text=Lives icon=star max=5 style=parts anchor=left,top,right value=3
]=],
	},
	{
		name = "What it is good at",
		icon = "target",
		hint = "Five numbers in one shape",
		form = false,
		text = [=[
megui form 1
form title="What it is good at" size=320,210
radar radar at=0,0 size=320,210 items="Speed = 70\nPower = 88\nRange = 64\nPrice = 40\nLooks = 90" max=100 anchor=left,top,right
]=],
	},
	{
		name = "Moving sound bars",
		icon = "activity",
		hint = "They follow what plays",
		form = false,
		text = [=[
megui form 1
form title="Moving sound bars" size=320,90
visualizer visualizer at=0,0 size=320,90 style=mirror anchor=left,top,right
]=],
	},
	{
		name = "Hotbar",
		icon = "backpack",
		hint = "Eight places for a game",
		form = false,
		text = [=[
megui form 1
form title=Hotbar size=480,60
slots slots at=0,0 size=480,0 items="sword\nshield\nheart = 5\nkey\n\n\n\n\n" max=8 anchor=left,top,right value=0
]=],
	},
}
