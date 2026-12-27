// Made by tools/presets.mjs from presets/*.mjs: 119 forms and 81 blocks
{"Save and cancel", "Buttons", "check", "Two buttons at the end of a form", false, R"megui(megui form 1
form title="Save and cancel" size=320,60
button cancel at=0,0 size=154,34 text=Cancel
button save at=166,0 size=154,34 text=Save icon=check style=accent anchor=left,top,right
)megui"},
{"Yes, no, cancel", "Buttons", "help", "Three answers to a question", false, R"megui(megui form 1
form title="Yes, no, cancel" size=380,60
button cancel at=0,0 size=118,34 text=Cancel style=ghost
button no at=130,0 size=118,34 text=No
button yes at=260,0 size=120,34 text=Yes icon=check style=accent anchor=left,top,right
)megui"},
{"Delete with a warning", "Buttons", "trash", "Says what happens before it does", false, R"megui(megui form 1
form title="Delete with a warning" size=380,106
alert delete_3_files at=0,0 size=380,0 text="Delete 3 files?" hint="You cannot get them back." style=error anchor=left,top,right
button keep_them at=0,72 size=184,34 text="Keep them"
button delete at=196,72 size=184,34 text=Delete icon=trash style=danger anchor=left,top,right
)megui"},
{"Icon toolbar", "Buttons", "wrench", "Six small buttons in a row", false, R"megui(megui form 1
form title="Icon toolbar" size=340,60
button file_plus at=0,0 size=46,34 icon=file-plus style=ghost
button folder at=58,0 size=46,34 icon=folder style=ghost
button save at=116,0 size=46,34 icon=save style=ghost
button copy at=174,0 size=46,34 icon=copy style=ghost
button clipboard at=232,0 size=46,34 icon=clipboard style=ghost
button trash at=290,0 size=50,34 icon=trash style=ghost anchor=left,top,right
)megui"},
{"Player buttons", "Buttons", "play", "Back, play and next", false, R"megui(megui form 1
form title="Player buttons" size=260,60
button skip_back at=0,0 size=78,34 icon=skip-back style=glass
button play at=90,0 size=78,34 icon=play style=accent
button skip_forward at=180,0 size=80,34 icon=skip-forward style=glass anchor=left,top,right
)megui"},
{"Back and next", "Buttons", "arrow-right", "For pages that follow each other", false, R"megui(megui form 1
form title="Back and next" size=340,60
button back at=0,0 size=164,34 text=Back icon=arrow-left
button next at=176,0 size=164,34 text=Next icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Shining call", "Buttons", "sparkles", "One large button that wants to be clicked", false, R"megui(megui form 1
form title="Shining call" size=280,74
button get_started at=0,0 size=280,44 text="Get started" icon=arrow-right style=accent effect=shine radius=22 anchor=left,top,right
label label at=0,56 size=280,0 text="Free for 14 days." style=dim anchor=left,top,right
)megui"},
{"Search bar", "Buttons", "search", "A search with a filter and a button", false, R"megui(megui form 1
form title="Search bar" size=520,60
input input at=0,0 size=283,0 hint="What are you looking for?" style=search
combo combo at=295,0 size=141,0 items="Everything\nFiles\nPeople" value=0
button go at=448,0 size=72,34 text=Go style=accent anchor=left,top,right
)megui"},
{"Segments", "Buttons", "sliders", "One of three, side by side", false, R"megui(megui form 1
form title=Segments size=320,60
segmented segmented at=0,0 size=320,0 items="Day\nWeek\nMonth" anchor=left,top,right value=1
)megui"},
{"Hold to delete", "Buttons", "trash", "Nobody presses it by accident", false, R"megui(megui form 1
form title="Hold to delete" size=300,66
hold hold_to_delete at=0,0 size=300,0 text="Hold to delete" icon=trash style=danger anchor=left,top,right
label label at=0,48 size=300,0 text="Keep it pressed until the bar is full." style=dim anchor=left,top,right
)megui"},
{"Name and email", "Inputs", "user", "The two things every form asks for", false, R"megui(megui form 1
form title="Name and email" size=400,60
input name at=0,0 size=194,0 text=Name hint="Your name"
input email at=206,0 size=194,0 text=Email hint="you@example.com" anchor=left,top,right
)megui"},
{"Address", "Inputs", "map-pin", "Street, code and city", false, R"megui(megui form 1
form title=Address size=400,166
input street at=0,0 size=400,0 text=Street hint="Street and number" anchor=left,top,right
input code at=0,66 size=129,0 text=Code hint=10115
input city at=141,66 size=259,0 text=City hint=Berlin anchor=left,top,right
combo country at=0,132 size=400,0 text=Country items="Germany\nFrance\nJapan\nUSA" anchor=left,top,right value=0
)megui"},
{"Password with strength", "Inputs", "lock", "Shows how good it is", false, R"megui(megui form 1
form title="Password with strength" size=320,74
password password at=0,0 size=320,0 text=Password hint="At least 12 characters" anchor=left,top,right
)megui"},
{"Date range", "Inputs", "calendar", "From one day to another", false, R"megui(megui form 1
form title="Date range" size=420,60
date from at=0,0 size=204,0 text=From value=2027-01-10
date to at=216,0 size=204,0 text=To anchor=left,top,right value=2027-01-17
)megui"},
{"Price filter", "Inputs", "filter", "A range and a few choices", false, R"megui(megui form 1
form title="Price filter" size=320,120
range price at=0,0 size=320,0 text=Price min=0 max=200 format="$%.0f" anchor=left,top,right value=20,80
chips chips at=0,50 size=320,0 items="New\nUsed\nOn sale" anchor=left,top,right value=0
rating at_least at=0,90 size=320,0 text="At least" anchor=left,top,right value=3
)megui"},
{"Rating with words", "Inputs", "star", "Stars and room for a reason", false, R"megui(megui form 1
form title="Rating with words" size=340,168
rating how_was_it at=0,0 size=340,0 text="How was it?" anchor=left,top,right value=4
textarea textarea at=0,42 size=340,80 anchor=left,top,right
button send at=0,134 size=340,34 text=Send icon=send style=accent anchor=left,top,right
)megui"},
{"Tag chooser", "Inputs", "tag", "Small switches that wrap", false, R"megui(megui form 1
form title="Tag chooser" size=340,93
label label at=0,0 size=340,0 text="What do you like?" anchor=left,top,right
chips chips at=0,31 size=340,0 items="Music\nGames\nBooks\nTravel\nFood\nSport\nFilm" anchor=left,top,right value=0,2
)megui"},
{"Color pair", "Inputs", "palette", "Two colors that belong together", false, R"megui(megui form 1
form title="Color pair" size=300,72
color from at=0,0 size=300,0 text=From anchor=left,top,right value=#4C8DFF
color to at=0,42 size=300,0 text=To anchor=left,top,right value=#A855F7
)megui"},
{"Quantity", "Inputs", "hash", "How many, and what that costs", false, R"megui(megui form 1
form title=Quantity size=280,70
number how_many at=0,0 size=280,0 text="How many" min=1 max=99 anchor=left,top,right value=1
badge costs at=0,44 size=280,0 text=Costs hint="$49.00" style=info anchor=left,top,right
)megui"},
{"Upload area", "Inputs", "upload", "Where files are dropped", false, R"megui(megui form 1
form title="Upload area" size=360,224
card files at=0,0 size=360,224 text=Files icon=upload anchor=left,top,right
  empty drop_files_here at=0,0 size=332,120 icon=cloud-up text="Drop files here" hint="PNG, JPG or PDF, up to 20 MB" anchor=left,top,right
  button choose_files at=0,132 size=332,34 text="Choose files" icon=folder style=accent anchor=left,top,right
)megui"},
{"Newsletter", "Inputs", "mail", "An email and one button", false, R"megui(megui form 1
form title=Newsletter size=380,101
label label at=0,0 size=380,0 text="Stay up to date" style=title anchor=left,top,right
label label2 at=0,37 size=380,0 text="One mail a month. Leave at any time." style=dim anchor=left,top,right
input input at=0,67 size=276,0 hint="you@example.com"
button join at=288,67 size=92,34 text=Join style=accent anchor=left,top,right
)megui"},
{"Yes or no question", "Inputs", "help", "One question with two answers", false, R"megui(megui form 1
form title="Yes or no question" size=340,87
label label at=0,0 size=340,0 text="Do you want to hear from us?" anchor=left,top,right
radio radio at=0,31 size=340,0 items="Yes, gladly\nNo, thank you" anchor=left,top,right value=0
)megui"},
{"Code from a phone", "Inputs", "shield", "Six boxes for six digits", false, R"megui(megui form 1
form title="Code from a phone" size=340,114
pin the_code_we_sent_you at=0,0 size=340,0 text="The code we sent you" max=6 anchor=left,top,right
button send_it_again at=0,80 size=340,34 text="Send it again" icon=refresh style=ghost anchor=left,top,right
)megui"},
{"Opening hours", "Inputs", "clock", "From when to when", false, R"megui(megui form 1
form title="Opening hours" size=380,108
time opens at=0,0 size=184,0 text=Opens value="09:00"
time closes at=196,0 size=184,0 text=Closes anchor=left,top,right value="18:00"
chips chips at=0,46 size=380,0 items="Mo\nTu\nWe\nTh\nFr\nSa\nSu" anchor=left,top,right value=0,1,2,3,4
)megui"},
{"Month", "Inputs", "calendar", "A whole month to click in", false, R"megui(megui form 1
form title=Month size=290,272
calendar calendar at=0,0 size=290,0 anchor=left,top,right value=2027-01-15
)megui"},
{"Six bands", "Inputs", "sliders", "An equalizer", false, R"megui(megui form 1
form title="Six bands" size=380,160
equalizer equalizer at=0,0 size=380,160 items="60\n150\n400\n1k\n2.4k\n15k" min=-12 max=12 anchor=left,top,right value=4,2,-1,1,3,5
)megui"},
{"Quick settings", "Switches", "sliders", "Four tiles, as on a phone", false, R"megui(megui form 1
form title="Quick settings" size=420,136
tile wi_fi at=0,0 size=204,0 text=Wi-Fi hint=Home icon=wifi value=true
tile bluetooth at=216,0 size=204,0 text=Bluetooth hint=Off icon=bluetooth anchor=left,top,right
tile quiet at=0,74 size=204,0 text=Quiet hint="Until 7:00" icon=moon value=true
tile plane_mode at=216,74 size=204,0 text="Plane mode" hint=Off icon=plane anchor=left,top,right
)megui"},
{"Switch list", "Switches", "toggle-on", "Four settings below each other", false, R"megui(megui form 1
form title="Switch list" size=320,148
toggle notifications at=0,0 size=320,0 text=Notifications anchor=left,top,right value=true
toggle sounds at=0,40 size=320,0 text=Sounds anchor=left,top,right value=true
toggle updates at=0,80 size=320,0 text=Updates anchor=left,top,right
toggle dark_mode at=0,120 size=320,0 text="Dark mode" anchor=left,top,right value=true
)megui"},
{"Volume group", "Switches", "volume", "Three sliders in a card", false, R"megui(megui form 1
form title="Volume group" size=320,196
card sound at=0,0 size=320,196 text=Sound icon=volume anchor=left,top,right
  slider everything at=0,0 size=292,0 text=Everything min=0 max=100 format="%.0f%%" anchor=left,top,right value=80
  slider music at=0,50 size=292,0 text=Music min=0 max=100 format="%.0f%%" anchor=left,top,right value=50
  slider effects at=0,100 size=292,0 text=Effects min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
)megui"},
{"Synth knobs", "Switches", "disc", "Four knobs in a row", false, R"megui(megui form 1
form title="Synth knobs" size=440,162
card filter at=0,0 size=440,162 text=Filter icon=wave-sine anchor=left,top,right
  knob cutoff at=0,0 size=94,0 text=Cutoff value=64
  knob peak at=106,0 size=94,0 text=Peak value=20
  knob attack at=212,0 size=94,0 text=Attack value=8
  knob release at=318,0 size=94,0 text=Release anchor=left,top,right value=45
)megui"},
{"Permissions", "Switches", "shield", "What an app may do", false, R"megui(megui form 1
form title=Permissions size=340,206
card it_may_use at=0,0 size=340,206 text="It may use" icon=shield anchor=left,top,right
  toggle camera at=0,0 size=312,0 text=Camera anchor=left,top,right
  toggle microphone at=0,40 size=312,0 text=Microphone anchor=left,top,right value=true
  toggle place at=0,80 size=312,0 text=Place anchor=left,top,right
  toggle contacts at=0,120 size=312,0 text=Contacts anchor=left,top,right
)megui"},
{"Choose a size", "Switches", "maximize", "Small, medium or large", false, R"megui(megui form 1
form title="Choose a size" size=300,60
label label at=0,0 size=300,0 text=Size anchor=left,top,right
chips chips at=0,31 size=300,0 items="S\nM\nL\nXL" anchor=left,top,right value=1
)megui"},
{"Profile card", "Cards", "user-circle", "A person with two buttons", false, R"megui(megui form 1
form title="Profile card" size=320,180
card profile at=0,0 size=320,180 text=Profile icon=user anchor=left,top,right
  avatar ada_lovelace at=0,0 size=292,0 text="Ada Lovelace" hint=Mathematician style=online anchor=left,top,right
  markdown markdown at=0,56 size=292,0 text="Wrote the **first program**." anchor=left,top,right
  button message at=0,88 size=140,34 text=Message icon=send
  button follow at=152,88 size=140,34 text=Follow icon=heart style=accent anchor=left,top,right
)megui"},
{"Product card", "Cards", "bag", "A picture, a price, a button", false, R"megui(megui form 1
form title="Product card" size=260,294
card desk_lamp at=0,0 size=260,294 text="Desk lamp" icon=lamp-desk anchor=left,top,right
  effect effect at=0,0 size=232,110 anchor=left,top,right value=lights
  rating n124 at=0,122 size=232,0 text=124 anchor=left,top,right value=4
  badge price at=0,164 size=232,0 text=Price hint="$49" style=success anchor=left,top,right
  button into_the_cart at=0,202 size=232,34 text="Into the cart" icon=shopping-cart style=accent anchor=left,top,right
)megui"},
{"Price card", "Cards", "gem", "One plan with what is in it", false, R"megui(megui form 1
form title="Price card" size=260,214
price pro at=0,0 size=260,0 text=Pro hint="$20 | a month" icon="Most chosen" items="Everything in Free\n5 people at once\nExtra icons and sounds" anchor=left,top,right value="Take Pro"
)megui"},
{"Article card", "Cards", "newspaper", "A picture, a headline, a few lines", false, R"megui(megui form 1
form title="Article card" size=340,281
card news at=0,0 size=340,281 text=News icon=newspaper anchor=left,top,right
  effect effect at=0,0 size=312,110 anchor=left,top,right value=mesh
  label label at=0,122 size=312,0 text="Glass that flows" style=title anchor=left,top,right
  label label2 at=0,159 size=312,0 text="How two drops become one, in twelve lines." style=dim anchor=left,top,right
  button read at=0,189 size=312,34 text=Read icon=book-open style=ghost anchor=left,top,right
)megui"},
{"Song card", "Cards", "music", "What plays right now", false, R"megui(megui form 1
form title="Song card" size=340,178
card now_playing at=0,0 size=340,178 text="Now playing" icon=music anchor=left,top,right
  effect effect at=0,0 size=100,70 value=orbs
  avatar northern_lights at=112,0 size=200,0 text="Northern Lights" hint="The Demo Band" anchor=left,top,right
  slider position at=0,82 size=312,0 text=Position min=0 max=100 format="%.0f%%" anchor=left,top,right value=35
)megui"},
{"Weather card", "Cards", "cloud-sun", "Degrees and the sky", false, R"megui(megui form 1
form title="Weather card" size=260,194
card berlin at=0,0 size=260,194 text=Berlin icon=cloud-sun anchor=left,top,right
  label label at=0,0 size=232,0 text="21°" style=gradient font=38 align=center anchor=left,top,right
  badge rain at=0,72 size=232,0 text=Rain hint="20%" style=info anchor=left,top,right
  badge wind at=0,110 size=232,0 text=Wind hint="12 km/h" style=info anchor=left,top,right
)megui"},
{"Event card", "Cards", "calendar", "A date and who comes", false, R"megui(megui form 1
form title="Event card" size=320,159
card friday_19_00 at=0,0 size=320,159 text="Friday, 19:00" icon=calendar anchor=left,top,right
  label label at=0,0 size=292,0 text="Summer party" style=title anchor=left,top,right
  label label2 at=0,37 size=292,0 text="In the garden behind the house." style=dim anchor=left,top,right
  button no at=0,67 size=140,34 text=No
  button i_come at=152,67 size=140,34 text="I come" icon=check style=accent anchor=left,top,right
)megui"},
{"Task card", "Cards", "check-square", "One task with its steps", false, R"megui(megui form 1
form title="Task card" size=320,212
card new_website at=0,0 size=320,212 text="New website" icon=check-square anchor=left,top,right
  progress n2_of_3 at=0,0 size=292,0 text="2 of 3" anchor=left,top,right value=66
  checkbox text at=0,46 size=292,0 text=Text anchor=left,top,right value=true
  checkbox pictures at=0,86 size=292,0 text=Pictures anchor=left,top,right value=true
  checkbox publish at=0,126 size=292,0 text=Publish anchor=left,top,right
)megui"},
{"File card", "Cards", "file", "A file and what to do with it", false, R"megui(megui form 1
form title="File card" size=320,168
card report_pdf at=0,0 size=320,168 text=Report.pdf icon=file-text anchor=left,top,right
  badge size at=0,0 size=292,0 text=Size hint="2.4 MB" style=info anchor=left,top,right
  badge changed at=0,38 size=292,0 text=Changed hint=Today style=info anchor=left,top,right
  button open at=0,76 size=140,34 text=Open icon=folder
  button share at=152,76 size=140,34 text=Share icon=share style=accent anchor=left,top,right
)megui"},
{"Quote", "Cards", "quote-open", "Words somebody said", false, R"megui(megui form 1
form title=Quote size=380,134
card card at=0,0 size=380,134 icon=quote-open anchor=left,top,right
  markdown markdown at=0,0 size=352,0 text="*It looks finished without any work.*" anchor=left,top,right
  avatar grace_hopper at=0,32 size=352,0 text="Grace Hopper" hint=Captain anchor=left,top,right
)megui"},
{"Code to scan", "Cards", "smartphone", "Opens a page on a phone", false, R"megui(megui form 1
form title="Code to scan" size=240,228
card scan_me at=0,0 size=240,228 text="Scan me" icon=smartphone anchor=left,top,right
  qr qr at=0,0 size=212,170 anchor=left,top,right value="https://example.com"
)megui"},
{"Two plans", "Cards", "tag", "Prices next to each other", false, R"megui(megui form 1
form title="Two plans" size=520,190
price free at=0,0 size=254,0 text=Free hint="$0 | for ever" items="One project\nHelp by email" value=Start
price pro at=266,0 size=254,0 text=Pro hint="$20 | a month" icon=Best items="Every project\nHelp in a day" anchor=left,top,right value="Take Pro"
)megui"},
{"Three numbers", "Data", "trending-up", "Three big numbers in a row", false, R"megui(megui form 1
form title="Three numbers" size=560,92
stat visitors at=0,0 size=178,0 text=Visitors hint="+12%" style=success value=24,310
stat sales at=190,0 size=178,0 text=Sales hint="+4%" style=success value="$8,120"
stat errors at=380,0 size=180,0 text=Errors hint=+3 style=error anchor=left,top,right value=17
)megui"},
{"Chart card", "Data", "chart", "A chart with a choice of days", false, R"megui(megui form 1
form title="Chart card" size=460,258
card visitors at=0,0 size=460,258 text=Visitors icon=chart anchor=left,top,right
  chart visitors2 at=0,0 size=432,160 text=Visitors items="12\n19\n15\n27\n24\n33\n29" style=area anchor=left,top,right
  chips chips at=0,172 size=432,0 items="Day\nWeek\nMonth" anchor=left,top,right value=1
)megui"},
{"Donut card", "Data", "pie-chart", "Parts of a whole", false, R"megui(megui form 1
form title="Donut card" size=340,228
card where_it_goes at=0,0 size=340,228 text="Where it goes" icon=pie-chart anchor=left,top,right
  donut donut at=0,0 size=312,170 items="Home = 45\nFood = 30\nFun = 25" anchor=left,top,right
)megui"},
{"Two charts", "Data", "chart-line", "Bars next to a line", false, R"megui(megui form 1
form title="Two charts" size=620,198
card sold at=0,0 size=304,198 text=Sold icon=chart
  chart sold2 at=0,0 size=276,140 text=Sold items="4\n7\n5\n9\n12" style=bars anchor=left,top,right
card earned at=316,0 size=304,198 text=Earned icon=trending-up anchor=left,top,right
  chart earned2 at=0,0 size=276,140 text=Earned items="40\n62\n58\n88\n120" style=line anchor=left,top,right
)megui"},
{"Table with search", "Data", "table", "Rows, a search and pages", false, R"megui(megui form 1
form title="Table with search" size=520,248
input input at=0,0 size=520,0 hint="Find a row" style=search anchor=left,top,right
table table at=0,46 size=520,160 items="Name | City | Since\nAda | London | 2019\nGrace | New York | 2020\nLinus | Helsinki | 2022" anchor=left,top,right
pages pages at=0,218 size=520,0 max=9 anchor=left,top,right value=1
)megui"},
{"Goals", "Data", "target", "Three bars that fill up", false, R"megui(megui form 1
form title=Goals size=320,184
card goals at=0,0 size=320,184 text=Goals icon=target anchor=left,top,right
  progress steps at=0,0 size=292,0 text=Steps anchor=left,top,right value=82
  progress water at=0,46 size=292,0 text=Water anchor=left,top,right value=50
  progress sleep at=0,92 size=292,0 text=Sleep anchor=left,top,right value=91
)megui"},
{"Three gauges", "Data", "gauge", "Round displays for a system", false, R"megui(megui form 1
form title="Three gauges" size=440,124
gauge processor at=0,0 size=138,0 text=Processor format="%.0f%%" value=38
gauge memory at=150,0 size=138,0 text=Memory format="%.0f%%" value=71
gauge disk at=300,0 size=140,0 text=Disk format="%.0f%%" anchor=left,top,right value=55
)megui"},
{"Status badges", "Data", "tag", "What runs and what does not", false, R"megui(megui form 1
form title="Status badges" size=300,102
badge website at=0,0 size=300,0 text=Website hint=Works style=success anchor=left,top,right
badge mail at=0,38 size=300,0 text=Mail hint=Slow style=warning anchor=left,top,right
badge backup at=0,76 size=300,0 text=Backup hint=Failed style=error anchor=left,top,right
)megui"},
{"Health and energy", "Data", "heart", "Bars for a game", false, R"megui(megui form 1
form title="Health and energy" size=300,138
health health at=0,0 size=300,0 text=Health icon=heart max=100 anchor=left,top,right value=72
health energy at=0,50 size=300,0 text=Energy icon=zap max=100 style=energy anchor=left,top,right value=45
health lives at=0,100 size=300,0 text=Lives icon=star max=5 style=parts anchor=left,top,right value=3
)megui"},
{"What it is good at", "Data", "target", "Five numbers in one shape", false, R"megui(megui form 1
form title="What it is good at" size=320,210
radar radar at=0,0 size=320,210 items="Speed = 70\nPower = 88\nRange = 64\nPrice = 40\nLooks = 90" max=100 anchor=left,top,right
)megui"},
{"Moving sound bars", "Data", "activity", "They follow what plays", false, R"megui(megui form 1
form title="Moving sound bars" size=320,90
visualizer visualizer at=0,0 size=320,90 style=mirror anchor=left,top,right
)megui"},
{"Hotbar", "Data", "backpack", "Eight places for a game", false, R"megui(megui form 1
form title=Hotbar size=480,60
slots slots at=0,0 size=480,0 items="sword\nshield\nheart = 5\nkey\n\n\n\n\n" max=8 anchor=left,top,right value=0
)megui"},
{"Four messages", "Messages", "info", "Info, success, warning and error", false, R"megui(megui form 1
form title="Four messages" size=400,276
alert good_to_know at=0,0 size=400,0 text="Good to know" hint="A new version is ready." style=info anchor=left,top,right
alert saved at=0,72 size=400,0 text=Saved hint="Everything is in the cloud." style=success anchor=left,top,right
alert almost_full at=0,144 size=400,0 text="Almost full" hint="Only 2 GB are left." style=warning anchor=left,top,right
alert no_connection at=0,216 size=400,0 text="No connection" hint="Look at your network." style=error anchor=left,top,right
)megui"},
{"Cookie question", "Messages", "cookie", "Asks before it stores something", false, R"megui(megui form 1
form title="Cookie question" size=420,124
card cookies at=0,0 size=420,124 text=Cookies icon=cookie anchor=left,top,right
  markdown markdown at=0,0 size=392,0 text="We only store what is needed. You decide about the rest." anchor=left,top,right
  button only_what_is_needed at=0,32 size=190,34 text="Only what is needed"
  button allow_all at=202,32 size=190,34 text="Allow all" icon=check style=accent anchor=left,top,right
)megui"},
{"Nothing here", "Messages", "inbox", "For empty pages and lists", false, R"megui(megui form 1
form title="Nothing here" size=320,206
empty nothing_here_yet at=0,0 size=320,160 icon=inbox text="Nothing here yet" hint="What you add shows up here." anchor=left,top,right
button add_something at=0,172 size=320,34 text="Add something" icon=plus style=accent anchor=left,top,right
)megui"},
{"No connection", "Messages", "wifi-off", "And a button to try again", false, R"megui(megui form 1
form title="No connection" size=320,196
empty you_are_offline at=0,0 size=320,150 icon=wifi-off text="You are offline" hint="Your work is safe on this computer." anchor=left,top,right
button try_again at=0,162 size=320,34 text="Try again" icon=refresh anchor=left,top,right
)megui"},
{"Loading", "Messages", "hourglass", "Keeps the place of what comes", false, R"megui(megui form 1
form title=Loading size=340,228
skeleton skeleton at=0,0 size=340,44 style=round anchor=left,top,right
skeleton skeleton2 at=0,56 size=340,60 style=text anchor=left,top,right
skeleton skeleton3 at=0,128 size=340,100 style=block anchor=left,top,right
)megui"},
{"Please wait", "Messages", "refresh", "A bar and what happens right now", false, R"megui(megui form 1
form title="Please wait" size=340,101
label label at=0,0 size=340,0 text="Getting things ready" style=title anchor=left,top,right
progress reading_files at=0,37 size=340,0 text="Reading files" anchor=left,top,right value=45
label label2 at=0,83 size=340,0 text="This takes about a minute." style=dim anchor=left,top,right
)megui"},
{"It worked", "Messages", "check-circle", "After something is done", false, R"megui(megui form 1
form title="It worked" size=320,163
icon check_circle at=0,0 size=320,64 icon=check-circle style=accent anchor=left,top,right
label label at=0,76 size=320,0 text="All done" style=gradient font=26 align=center anchor=left,top,right
button continue at=0,129 size=320,34 text=Continue icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Countdown", "Messages", "hourglass", "Runs down to a moment, in days, hours, minutes and seconds", false, R"megui(megui form 1
form title=Countdown size=380,86
countdown it_starts_in at=0,0 size=380,0 text="It starts in" anchor=left,top,right value=1066500
)megui"},
{"Two chat bubbles", "Messages", "chat", "A question and an answer", false, R"megui(megui form 1
form title="Two chat bubbles" size=360,112
bubble are_you_coming at=0,0 size=360,0 text="Are you coming?" hint="Ada | 10:24" anchor=left,top,right
bubble in_five_minutes at=0,77 size=360,0 text="In five minutes." style=mine anchor=left,top,right
)megui"},
{"Running news", "Messages", "newspaper", "Words that move through a line", false, R"megui(megui form 1
form title="Running news" size=480,60
ticker new_today_free_shippin at=0,0 size=480,0 text="New today   *   Free shipping   *   Open until ten" anchor=left,top,right
)megui"},
{"Latest events", "Messages", "history", "A list with times", false, R"megui(megui form 1
form title="Latest events" size=380,144
activity happened at=0,0 size=380,0 items="Saved | 3 files | now\nAda joined | From London | 5 min\nStarted | Version 1.13 | 1 h" anchor=left,top,right value=0
)megui"},
{"Path and title", "Navigation", "chevron-right", "Where somebody is", false, R"megui(megui form 1
form title="Path and title" size=420,95
crumbs crumbs at=0,0 size=420,0 items="Home\nProjects\nMeGUI" anchor=left,top,right value=2
label label at=0,40 size=420,0 text=MeGUI style=title anchor=left,top,right
label label2 at=0,77 size=420,0 text="Changed 5 minutes ago" style=dim anchor=left,top,right
)megui"},
{"Menu list", "Navigation", "menu", "Pages below each other", false, R"megui(megui form 1
form title="Menu list" size=220,160
list list at=0,0 size=220,160 items="Overview\nProjects\nPeople\nSettings" icon=chevron-right anchor=left,top,right value=0
)megui"},
{"Icon menu", "Navigation", "home", "Buttons with a picture", false, R"megui(megui form 1
form title="Icon menu" size=200,172
button home at=0,0 size=200,34 text=Home icon=home style=accent anchor=left,top,right
button search at=0,46 size=200,34 text=Search icon=search style=ghost anchor=left,top,right
button messages at=0,92 size=200,34 text=Messages icon=chat style=ghost anchor=left,top,right
button settings at=0,138 size=200,34 text=Settings icon=settings style=ghost anchor=left,top,right
)megui"},
{"Three tabs", "Navigation", "folder", "A frame for three pages", false, R"megui(megui form 1
form title="Three tabs" size=440,134
tabs tabs at=0,0 size=440,134 items="Overview\nDetails\nMore" anchor=left,top,right
  markdown markdown at=0,0 size=440,0 text="Put the **most important** things here." anchor=left,top,right
  table table at=0,0 size=440,90 page=1 items="Name | Value\nSize | 12 MB" anchor=left,top,right
  toggle something_else at=0,0 size=440,0 page=2 text="Something else" anchor=left,top,right
)megui"},
{"Steps with buttons", "Navigation", "list-check", "Where somebody is in a process", false, R"megui(megui form 1
form title="Steps with buttons" size=440,100
steps steps at=0,0 size=440,0 items="Cart\nAddress\nPay\nDone" anchor=left,top,right value=1
button back at=0,66 size=214,34 text=Back icon=arrow-left
button next at=226,66 size=214,34 text=Next icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Keyboard help", "Navigation", "keyboard", "Which keys do what", false, R"megui(megui form 1
form title="Keyboard help" size=300,166
card keys at=0,0 size=300,166 text=Keys icon=keyboard anchor=left,top,right
  keys find_anything at=0,0 size=272,0 text="Find anything" hint=Ctrl+K anchor=left,top,right
  keys save at=0,40 size=272,0 text=Save hint=Ctrl+S anchor=left,top,right
  keys undo at=0,80 size=272,0 text=Undo hint=Ctrl+Z anchor=left,top,right
)megui"},
{"Page numbers", "Navigation", "layers", "Through a long list", false, R"megui(megui form 1
form title="Page numbers" size=340,60
pages pages at=0,0 size=340,0 max=24 anchor=left,top,right value=3
)megui"},
{"Stick for touch", "Navigation", "gamepad", "Moves something with a finger", false, R"megui(megui form 1
form title="Stick for touch" size=170,170
joystick move at=0,0 size=170,170 text=Move anchor=left,top,right
)megui"},
{"Hero", "Pictures", "image", "A moving picture, large words and a button", false, R"megui(megui form 1
form title=Hero size=560,318
effect effect at=0,0 size=560,180 anchor=left,top,right value=aurora
label label at=0,192 size=560,0 text="Make something great" style=gradient font=32 align=center anchor=left,top,right
label label2 at=0,254 size=560,0 text="A window that looks finished from the start." style=dim anchor=left,top,right
button see_how at=0,284 size=274,34 text="See how" icon=play
button start at=286,284 size=274,34 text=Start icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Space banner", "Pictures", "planet", "A galaxy with words below", false, R"megui(megui form 1
form title="Space banner" size=480,206
effect effect at=0,0 size=480,150 anchor=left,top,right value=galaxy
label label at=0,162 size=480,0 text="Out there" style=shimmer font=28 align=center anchor=left,top,right
)megui"},
{"Picture row", "Pictures", "gallery", "Three moving pictures", false, R"megui(megui form 1
form title="Picture row" size=480,110
effect effect at=0,0 size=152,110 value=ocean
effect effect2 at=164,0 size=152,110 value=sunset
effect effect3 at=328,0 size=152,110 anchor=left,top,right value=mountains
)megui"},
{"Logo and name", "Pictures", "sparkles", "For the top of a window", false, R"megui(megui form 1
form title="Logo and name" size=300,109
icon sparkles at=0,0 size=300,56 icon=sparkles style=accent anchor=left,top,right
label label at=0,68 size=300,0 text="Your app" style=gradient font=26 align=center anchor=left,top,right
)megui"},
{"Team", "Pictures", "users", "Four people with what they do", false, R"megui(megui form 1
form title=Team size=460,100
avatar ada at=0,0 size=224,0 text=Ada hint=Idea style=online
avatar linus at=236,0 size=224,0 text=Linus hint=Code style=online anchor=left,top,right
avatar grace at=0,56 size=224,0 text=Grace hint=Design style=away
avatar alan at=236,56 size=224,0 text=Alan hint=Tests style=busy anchor=left,top,right
)megui"},
{"Questions and answers", "Pictures", "help", "Click a question to see its answer", false, R"megui(megui form 1
form title="Questions and answers" size=440,209
label label at=0,0 size=440,0 text=Questions style=title anchor=left,top,right
faq faq at=0,37 size=440,0 items="Is it free? | Yes, for as long as you like.\nCan I use it at work? | Yes, you can.\nWhere are my files? | On your computer." anchor=left,top,right value=0
)megui"},
{"Sign in with a picture", "Account", "log-in", "A picture on top, then name and password", true, R"megui(megui form 1
form title="Sign in with a picture" size=360,411
effect effect at=0,0 size=360,110 anchor=left,top,right value=aurora
label label at=0,122 size=360,0 text="Welcome back" style=title anchor=left,top,right
label label2 at=0,159 size=360,0 text="Sign in to go on where you stopped." style=dim anchor=left,top,right
input email at=0,189 size=360,0 text=Email hint="you@example.com" anchor=left,top,right
input password at=0,255 size=360,0 text=Password style=password anchor=left,top,right
checkbox keep_me_signed_in at=0,321 size=208,0 text="Keep me signed in" value=true
button forgot_it at=220,321 size=140,34 text="Forgot it?" style=ghost anchor=left,top,right
button sign_in at=0,367 size=360,44 text="Sign in" icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Create an account", "Account", "user-plus", "Name, email, password and the terms", true, R"megui(megui form 1
form title="Create an account" size=380,369
label label at=0,0 size=380,0 text="Create your account" style=title anchor=left,top,right
label label2 at=0,37 size=380,0 text="It takes a minute." style=dim anchor=left,top,right
input first_name at=0,67 size=184,0 text="First name" hint=Ada
input last_name at=196,67 size=184,0 text="Last name" hint=Lovelace anchor=left,top,right
input email at=0,133 size=380,0 text=Email hint="you@example.com" anchor=left,top,right
password password at=0,199 size=380,0 text=Password hint="10 characters or more" anchor=left,top,right
checkbox i_accept_the_terms at=0,285 size=380,0 text="I accept the terms" anchor=left,top,right
button create_account at=0,325 size=380,44 text="Create account" icon=user-plus style=accent anchor=left,top,right
)megui"},
{"Forgot password", "Account", "key", "Sends a link to an email address", true, R"megui(megui form 1
form title="Forgot password" size=340,301
icon key at=0,0 size=340,48 icon=key style=accent anchor=left,top,right
label label at=0,60 size=340,0 text="Forgot your password?" style=title anchor=left,top,right
label label2 at=0,97 size=340,0 text="Tell us your email. You get a link to choose a new one." style=dim anchor=left,top,right
input email at=0,145 size=340,0 text=Email hint="you@example.com" anchor=left,top,right
button send_the_link at=0,211 size=340,44 text="Send the link" icon=send style=accent anchor=left,top,right
button back_to_sign_in at=0,267 size=340,34 text="Back to sign in" icon=arrow-left style=ghost anchor=left,top,right
)megui"},
{"New password", "Account", "lock", "Two password fields with the rules", true, R"megui(megui form 1
form title="New password" size=360,411
label label at=0,0 size=360,0 text="Choose a new password" style=title anchor=left,top,right
password new_password at=0,37 size=360,0 text="New password" hint="10 characters or more" anchor=left,top,right
input once_more at=0,123 size=360,0 text="Once more" style=password anchor=left,top,right
card it_needs at=0,189 size=360,166 text="It needs" icon=shield anchor=left,top,right
  checkbox at_least_12_characters at=0,0 size=332,0 text="At least 12 characters" anchor=left,top,right value=true
  checkbox a_number at=0,40 size=332,0 text="A number" anchor=left,top,right value=true
  checkbox a_capital_letter at=0,80 size=332,0 text="A capital letter" anchor=left,top,right
button save_password at=0,367 size=360,44 text="Save password" icon=check style=accent anchor=left,top,right
)megui"},
{"Two-step code", "Account", "shield", "Six digits from a phone", true, R"megui(megui form 1
form title="Two-step code" size=340,317
icon smartphone at=0,0 size=340,48 icon=smartphone style=accent anchor=left,top,right
label label at=0,60 size=340,0 text="Check your phone" style=title anchor=left,top,right
label label2 at=0,97 size=340,0 text="Enter the 6 digits from your app." style=dim anchor=left,top,right
pin pin at=0,127 size=340,0 max=6 anchor=left,top,right
checkbox trust_this_computer_fo at=0,187 size=340,0 text="Trust this computer for 30 days" anchor=left,top,right
button continue at=0,227 size=340,44 text=Continue icon=arrow-right style=accent anchor=left,top,right
button use_a_backup_code at=0,283 size=340,34 text="Use a backup code" style=ghost anchor=left,top,right
)megui"},
{"Choose a profile", "Account", "users", "Who uses the program right now", true, R"megui(megui form 1
form title="Choose a profile" size=380,260
label label at=0,0 size=380,0 text="Who is it?" style=title anchor=left,top,right
avatar ada at=0,37 size=380,0 text=Ada hint="Last here today" style=online anchor=left,top,right
avatar linus at=0,93 size=380,0 text=Linus hint="Last here yesterday" style=away anchor=left,top,right
avatar grace at=0,149 size=380,0 text=Grace hint="Last here in May" anchor=left,top,right
separator separator at=0,205 size=380,0 anchor=left,top,right
button add_somebody at=0,226 size=184,34 text="Add somebody" icon=user-plus
button continue at=196,226 size=184,34 text=Continue icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Edit profile", "Account", "user", "Picture, name, about and links", true, R"megui(megui form 1
form title="Edit profile" size=460,412
avatar ada_lovelace at=0,0 size=460,0 text="Ada Lovelace" hint="ada@example.com" style=online anchor=left,top,right
separator separator at=0,56 size=460,0 anchor=left,top,right
input name at=0,77 size=224,0 text=Name hint="Your name" value="Ada Lovelace"
input user_name at=236,77 size=224,0 text="User name" hint="@name" anchor=left,top,right value="@ada"
label label at=0,143 size=460,0 text="About you" anchor=left,top,right
textarea textarea at=0,174 size=460,80 anchor=left,top,right value="I like numbers."
input website at=0,266 size=460,0 text=Website hint="https://" anchor=left,top,right
combo language at=0,332 size=460,0 text=Language items="English\nDeutsch\nEspañol" anchor=left,top,right value=0
button cancel at=0,378 size=224,34 text=Cancel
button save at=236,378 size=224,34 text=Save icon=check style=accent anchor=left,top,right
)megui"},
{"Security", "Account", "shield", "Password, two steps and devices", true, R"megui(megui form 1
form title=Security size=500,502
card password at=0,0 size=500,92 text=Password icon=lock anchor=left,top,right
  label label at=0,0 size=345,0 text="Changed 3 months ago"
  button change at=357,0 size=115,34 text=Change anchor=left,top,right
card two_steps at=0,104 size=500,132 text="Two steps" icon=shield anchor=left,top,right
  toggle ask_for_a_code at=0,0 size=472,0 text="Ask for a code" anchor=left,top,right value=true
  combo get_it_by at=0,40 size=472,0 text="Get it by" items="App\nText message\nEmail" anchor=left,top,right value=0
card signed_in_on at=0,248 size=500,208 text="Signed in on" icon=monitor anchor=left,top,right
  table table at=0,0 size=472,150 items="Device | Place | Last used\nThis computer | Berlin | now\nPhone | Berlin | 1 h ago\nLaptop | Paris | 4 May" anchor=left,top,right
button sign_out_everywhere at=0,468 size=500,34 text="Sign out everywhere" icon=log-out style=danger anchor=left,top,right
)megui"},
{"Invite people", "Account", "mail", "Email addresses and what they may do", true, R"megui(megui form 1
form title="Invite people" size=440,366
label label at=0,0 size=440,0 text="Invite your team" style=title anchor=left,top,right
input email at=0,37 size=440,0 text=Email hint="name@example.com" anchor=left,top,right
combo they_can at=0,103 size=440,0 text="They can" items="Look\nEdit\nEverything" anchor=left,top,right value=1
button send_the_invitation at=0,149 size=440,34 text="Send the invitation" icon=send style=accent anchor=left,top,right
separator separator at=0,195 size=440,0 anchor=left,top,right
label label2 at=0,216 size=440,0 text="Waiting for an answer" style=dim anchor=left,top,right
table table at=0,246 size=440,120 items="Email | Role\nlinus@example.com | Edit\ngrace@example.com | Look" anchor=left,top,right
)megui"},
{"Delete account", "Account", "trash", "Asks twice before something is gone", true, R"megui(megui form 1
form title="Delete account" size=400,286
alert this_cannot_be_undone at=0,0 size=400,0 text="This cannot be undone" hint="Your projects, files and messages will be deleted." style=error anchor=left,top,right
input type_delete_to_go_on at=0,72 size=400,0 text="Type DELETE to go on" hint=DELETE anchor=left,top,right
input password at=0,138 size=400,0 text=Password style=password anchor=left,top,right
hold hold_to_delete_it at=0,204 size=400,0 text="Hold to delete it" icon=trash style=danger anchor=left,top,right
button keep_my_account at=0,252 size=400,34 text="Keep my account" anchor=left,top,right
)megui"},
{"Enter the PIN", "Account", "lock", "Four hidden digits, as on a phone", true, R"megui(megui form 1
form title="Enter the PIN" size=320,224
icon lock at=0,0 size=320,48 icon=lock style=accent anchor=left,top,right
label label at=0,60 size=320,0 text="Hello, Ada" style=gradient font=24 align=center anchor=left,top,right
pin your_pin at=0,110 size=320,0 text="Your PIN" max=4 style=hidden anchor=left,top,right
button forgot_it at=0,190 size=320,34 text="Forgot it?" style=ghost anchor=left,top,right
)megui"},
{"Sign in with a phone", "Account", "smartphone", "A code to scan, or a name and a password", true, R"megui(megui form 1
form title="Sign in with a phone" size=560,276
card scan_it at=0,0 size=219,276 text="Scan it" icon=smartphone
  qr qr at=0,0 size=191,170 anchor=left,top,right value="https://example.com/sign-in"
  label label at=0,182 size=191,0 text="With the camera of your phone." style=dim anchor=left,top,right
card or_type_it at=231,0 size=329,276 text="Or type it" icon=keyboard anchor=left,top,right
  input email at=0,0 size=301,0 text=Email hint="you@example.com" anchor=left,top,right
  input password at=0,66 size=301,0 text=Password style=password anchor=left,top,right
  checkbox keep_me_signed_in at=0,132 size=301,0 text="Keep me signed in" anchor=left,top,right value=true
  button sign_in at=0,172 size=301,34 text="Sign in" icon=log-in style=accent anchor=left,top,right
)megui"},
{"Preferences", "Settings", "settings", "Four tabs with the usual settings", true, R"megui(megui form 1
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
)megui"},
{"Appearance", "Settings", "palette", "Theme, colors and size", true, R"megui(megui form 1
form title=Appearance size=460,351
label label at=0,0 size=460,0 text=Appearance style=title anchor=left,top,right
segmented segmented at=0,37 size=460,0 items="Dark\nLight\nAs the system" anchor=left,top,right value=0
color accent at=0,85 size=460,0 text=Accent anchor=left,top,right value=#7C6CF0
slider size at=0,127 size=460,0 text=Size min=75 max=200 format="%.0f%%" anchor=left,top,right value=100
slider corners at=0,177 size=460,0 text=Corners min=0 max=24 format="%.0f px" anchor=left,top,right value=10
slider glass at=0,227 size=460,0 text=Glass min=0 max=100 format="%.0f%%" anchor=left,top,right value=40
toggle less_movement at=0,277 size=460,0 text="Less movement" anchor=left,top,right
button back_to_normal at=0,317 size=460,34 text="Back to normal" icon=rotate-left anchor=left,top,right
)megui"},
{"Sound settings", "Settings", "volume", "Devices, volumes and an equalizer", true, R"megui(megui form 1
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
)megui"},
{"Key bindings", "Settings", "keyboard", "Which key does what", true, R"megui(megui form 1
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
)megui"},
{"Network settings", "Settings", "wifi", "Address, proxy and speed", true, R"megui(megui form 1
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
)megui"},
{"Notifications", "Settings", "bell", "What may bother you, and when", true, R"megui(megui form 1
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
)megui"},
{"Accessibility", "Settings", "accessibility", "Larger, calmer, easier to read", true, R"megui(megui form 1
form title=Accessibility size=440,326
slider text_size at=0,0 size=440,0 text="Text size" min=10 max=32 format="%.0f px" anchor=left,top,right value=16
toggle strong_contrast at=0,50 size=440,0 text="Strong contrast" anchor=left,top,right
toggle less_movement at=0,90 size=440,0 text="Less movement" anchor=left,top,right
toggle read_aloud at=0,130 size=440,0 text="Read aloud" anchor=left,top,right
slider reading_speed at=0,170 size=440,0 text="Reading speed" min=50 max=200 format="%.0f%%" anchor=left,top,right value=100
combo color_help at=0,220 size=440,0 text="Color help" items="None\nRed and green\nBlue and yellow" anchor=left,top,right value=0
alert preview at=0,266 size=440,0 text=Preview hint="This is how text looks now." style=info anchor=left,top,right
)megui"},
{"Backup settings", "Settings", "cloud-up", "Where to, how often, what", true, R"megui(megui form 1
form title="Backup settings" size=460,342
alert last_backup at=0,0 size=460,0 text="Last backup" hint="Today at 08:12, 2.4 GB" style=success anchor=left,top,right
combo save_to at=0,72 size=460,0 text="Save to" items="This computer\nA drive\nThe cloud" anchor=left,top,right value=2
radio radio at=0,118 size=460,0 items="Every hour\nEvery day\nEvery week" anchor=left,top,right value=1
multi what at=0,216 size=460,0 text=What items="Documents\nPictures\nSettings" anchor=left,top,right value=0,1,2
progress space_used at=0,262 size=460,0 text="Space used" anchor=left,top,right value=42
button restore at=0,308 size=224,34 text=Restore icon=history
button back_up_now at=236,308 size=224,34 text="Back up now" icon=cloud-up style=accent anchor=left,top,right
)megui"},
{"Plugin manager", "Settings", "puzzle", "A list, details and switches", true, R"megui(megui form 1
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
)megui"},
{"Language and region", "Settings", "globe", "Words, dates and numbers", true, R"megui(megui form 1
form title="Language and region" size=420,286
combo language at=0,0 size=420,0 text=Language items="English\nDeutsch\nFrançais\n日本語" anchor=left,top,right value=0
combo region at=0,46 size=420,0 text=Region items="United States\nGermany\nJapan" anchor=left,top,right value=0
combo first_day at=0,92 size=420,0 text="First day" items="Monday\nSunday" anchor=left,top,right value=0
radio radio at=0,138 size=420,0 items="24 hours\n12 hours" anchor=left,top,right value=0
combo numbers at=0,206 size=420,0 text=Numbers items="1,234.56\n1.234,56" anchor=left,top,right value=0
button save at=0,252 size=420,34 text=Save icon=check style=accent anchor=left,top,right
)megui"},
{"Remove everything", "Settings", "trash", "A button that has to be held", true, R"megui(megui form 1
form title="Remove everything" size=400,212
alert back_to_the_first_day at=0,0 size=400,0 text="Back to the first day" hint="All settings, forms and pictures on this computer are deleted." style=warning anchor=left,top,right
checkbox keep_my_account at=0,90 size=400,0 text="Keep my account" anchor=left,top,right value=true
hold hold_for_two_seconds at=0,130 size=400,0 text="Hold for two seconds" icon=trash style=danger anchor=left,top,right
button cancel at=0,178 size=400,34 text=Cancel anchor=left,top,right
)megui"},
{"Sales overview", "Dashboard", "trending-up", "Four numbers, a chart and the best products", true, R"megui(megui form 1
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
)megui"},
{"Server monitor", "Dashboard", "server", "Processor, memory, disk and a log", true, R"megui(megui form 1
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
)megui"},
{"Website statistics", "Dashboard", "eye", "Visitors, pages and where they come from", true, R"megui(megui form 1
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
)megui"},
{"Fitness", "Dashboard", "heart-pulse", "Steps, pulse and goals of the day", true, R"megui(megui form 1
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
)megui"},
{"Smart home", "Dashboard", "home", "Lights, warmth and doors", true, R"megui(megui form 1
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
)megui"},
{"Stocks", "Dashboard", "chart-candles", "Prices, a chart and a watch list", true, R"megui(megui form 1
form title=Stocks size=680,412
stat portfolio at=0,0 size=218,0 text=Portfolio hint="+1.8%" style=success value="$124,300"
stat today at=230,0 size=218,0 text=Today hint="+1.8%" style=success value="+$2,210"
stat cash at=460,0 size=220,0 text=Cash hint="0%" style=info anchor=left,top,right value="$8,400"
card one_year at=0,104 size=400,278 text="One year" icon=chart-line
  chart value at=0,0 size=372,220 text=Value items="82\n88\n85\n93\n97\n91\n104\n112\n108\n118\n124" style=line anchor=left,top,right
card watching at=412,104 size=268,278 text=Watching icon=eye anchor=left,top,right
  table table at=0,0 size=240,220 items="Name | Price | Day\nACME | 212.40 | +2.1\nGLOBEX | 98.15 | -0.6\nINITECH | 41.02 | +0.3" anchor=left,top,right
label label at=0,394 size=680,0 text="Example data. This form does not place orders." style=dim anchor=left,top,right
)megui"},
{"Game server", "Dashboard", "gamepad", "Players, ping and a console", true, R"megui(megui form 1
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
)megui"},
{"Weather", "Dashboard", "cloud-sun", "Now, the next hours and the week", true, R"megui(megui form 1
form title=Weather size=460,472 background=clouds backdrop=40
icon cloud_sun at=0,0 size=224,72 icon=cloud-sun style=accent
label label at=236,0 size=224,0 text="21°" style=gradient font=44 align=center anchor=left,top,right
label label2 at=0,84 size=460,0 text="Berlin, a few clouds" style=dim anchor=left,top,right
card next_hours at=0,114 size=460,178 text="Next hours" icon=clock anchor=left,top,right
  chart degrees at=0,0 size=432,120 text=Degrees items="18\n20\n21\n23\n22\n19\n17" style=area anchor=left,top,right
table table at=0,304 size=460,130 items="Day | Low | High\nMonday | 14 | 23\nTuesday | 13 | 19\nWednesday | 11 | 17" anchor=left,top,right
badge rain at=0,446 size=224,0 text=Rain hint="20%" style=info
badge wind at=236,446 size=224,0 text=Wind hint="12 km/h" style=success anchor=left,top,right
)megui"},
{"Task board", "Work", "kanban", "Three columns with work", true, R"megui(megui form 1
form title="Task board" size=760,354
input input at=0,0 size=598,0 hint="Find a task" style=search
button new_task at=610,0 size=150,34 text="New task" icon=plus style=accent anchor=left,top,right
card to_do at=0,46 size=245,308 text="To do" icon=circle
  list list at=0,0 size=217,250 items="Write the guide\nFix the login\nDraw icons" icon=circle anchor=left,top,right value=0
card doing at=257,46 size=245,308 text=Doing icon=circle-dot
  list list2 at=0,0 size=217,250 items="New editor\nFaster start" icon=circle-dot anchor=left,top,right value=0
card done at=514,46 size=246,308 text=Done icon=check-circle anchor=left,top,right
  list list3 at=0,0 size=218,250 items="Release 1.2\nTests\nWebsite" icon=check anchor=left,top,right value=0
)megui"},
{"Task details", "Work", "check-square", "One task with everything about it", true, R"megui(megui form 1
form title="Task details" size=560,543
crumbs crumbs at=0,0 size=560,0 items="Project\nTasks\nFix the login" anchor=left,top,right value=2
input title at=0,40 size=560,0 text=Title hint="What has to be done" anchor=left,top,right value="Fix the login"
combo state at=0,106 size=274,0 text=State items="To do\nDoing\nDone" value=1
combo priority at=286,106 size=274,0 text=Priority items="Low\nNormal\nHigh" anchor=left,top,right value=2
combo who at=0,152 size=274,0 text=Who items="Ada\nLinus\nGrace" value=0
date until at=286,152 size=274,0 text=Until anchor=left,top,right value=2027-01-15
label label at=0,198 size=560,0 text="What it is about" anchor=left,top,right
textarea textarea at=0,229 size=560,90 anchor=left,top,right value="Some people see an empty page."
card steps at=0,331 size=560,166 text=Steps icon=list-check anchor=left,top,right
  checkbox find_out_when_it_happe at=0,0 size=532,0 text="Find out when it happens" anchor=left,top,right value=true
  checkbox fix_it at=0,40 size=532,0 text="Fix it" anchor=left,top,right
  checkbox write_a_test at=0,80 size=532,0 text="Write a test" anchor=left,top,right
button delete at=0,509 size=274,34 text=Delete icon=trash style=danger
button save at=286,509 size=274,34 text=Save icon=check style=accent anchor=left,top,right
)megui"},
{"New project", "Work", "folder-plus", "Three steps to a project", true, R"megui(megui form 1
form title="New project" size=480,407
steps steps at=0,0 size=480,0 items="Name\nPeople\nDone" anchor=left,top,right value=0
input project_name at=0,66 size=480,0 text="Project name" hint="My project" anchor=left,top,right
label label at=0,132 size=480,0 text="What it is" anchor=left,top,right
textarea textarea at=0,163 size=480,70 anchor=left,top,right
combo template at=0,245 size=480,0 text=Template items="Empty\nWebsite\nGame\nApp" anchor=left,top,right value=0
color color at=0,291 size=480,0 text=Color anchor=left,top,right value=#4C8DFF
toggle only_i_can_see_it at=0,333 size=480,0 text="Only I can see it" anchor=left,top,right value=true
button cancel at=0,373 size=234,34 text=Cancel
button next at=246,373 size=234,34 text=Next icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Calendar event", "Work", "calendar", "When, where and with whom", true, R"megui(megui form 1
form title="Calendar event" size=440,386
input what at=0,0 size=440,0 text=What hint="Lunch with Ada" anchor=left,top,right
date from at=0,66 size=214,0 text=From value=2027-01-15
date to at=226,66 size=214,0 text=To anchor=left,top,right value=2027-01-15
toggle all_day at=0,112 size=440,0 text="All day" anchor=left,top,right
input where at=0,152 size=440,0 text=Where hint="A place or a link" anchor=left,top,right
multi who_comes at=0,218 size=440,0 text="Who comes" items="Ada\nLinus\nGrace\nAlan" anchor=left,top,right value=0,1
combo remind_me at=0,264 size=440,0 text="Remind me" items="Never\n10 minutes before\n1 hour before" anchor=left,top,right value=1
color color at=0,310 size=440,0 text=Color anchor=left,top,right value=#33B679
button cancel at=0,352 size=214,34 text=Cancel
button save at=226,352 size=214,34 text=Save icon=check style=accent anchor=left,top,right
)megui"},
{"Time tracker", "Work", "clock", "Start, stop and what the week was", true, R"megui(megui form 1
form title="Time tracker" size=520,497
label label at=0,0 size=520,0 text="01:24:36" style=gradient font=40 align=center anchor=left,top,right
input input at=0,75 size=520,0 hint="What are you working on?" anchor=left,top,right
button pause at=0,121 size=254,34 text=Pause icon=pause
button stop at=266,121 size=254,34 text=Stop icon=square style=danger anchor=left,top,right
card this_week at=0,167 size=520,188 text="This week" icon=chart anchor=left,top,right
  chart hours at=0,0 size=492,130 text=Hours items="6.5\n7.2\n8\n5.4\n3" style=bars anchor=left,top,right
table table at=0,367 size=520,130 items="Project | Hours\nWebsite | 14.2\nApp | 9.1\nMeetings | 6.8" anchor=left,top,right
)megui"},
{"Invoice", "Work", "file-text", "Customer, lines and the total", true, R"megui(megui form 1
form title=Invoice size=600,468
input invoice at=0,0 size=294,0 text=Invoice hint=2027-001 value=2027-001
date date at=306,0 size=294,0 text=Date anchor=left,top,right value=2027-01-04
input customer at=0,66 size=294,0 text=Customer hint=Company
input email at=306,66 size=294,0 text=Email hint="office@example.com" anchor=left,top,right
table table at=0,132 size=600,140 items="What | Count | Price | Total\nDesign | 12 | $80 | $960\nHosting | 1 | $120 | $120" anchor=left,top,right
button add_a_line at=0,284 size=294,34 text="Add a line" icon=plus
number tax at=306,284 size=294,0 text=Tax min=0 max=50 format="%.0f%%" anchor=left,top,right value=19
stat to_pay at=0,330 size=600,0 text="To pay" hint="Until 18 January" style=info anchor=left,top,right value="$1,285.20"
button print at=0,434 size=294,34 text=Print icon=printer
button send at=306,434 size=294,34 text=Send icon=send style=accent anchor=left,top,right
)megui"},
{"Employee", "Work", "id-card", "A person in a company", true, R"megui(megui form 1
form title=Employee size=520,312
avatar grace_hopper at=0,0 size=520,0 text="Grace Hopper" hint="Head of software" style=online anchor=left,top,right
tabs tabs at=0,56 size=520,210 items="Person\nWork\nHolidays" anchor=left,top,right
  input first_name at=0,0 size=254,0 text="First name" value=Grace
  input last_name at=266,0 size=254,0 text="Last name" anchor=left,top,right value=Hopper
  date birthday at=0,66 size=520,0 text=Birthday anchor=left,top,right value=1986-12-09
  input phone at=0,112 size=520,0 text=Phone hint="+1 555 0100" anchor=left,top,right
  combo team at=0,0 size=520,0 page=1 text=Team items="Software\nDesign\nOffice" anchor=left,top,right value=0
  date since at=0,46 size=520,0 page=1 text=Since anchor=left,top,right value=2019-03-01
  slider hours_a_week at=0,92 size=520,0 page=1 text="Hours a week" min=0 max=48 anchor=left,top,right value=40
  progress days_taken at=0,0 size=520,0 page=2 text="Days taken" anchor=left,top,right value=40
  table table at=0,46 size=520,90 page=2 items="From | To | Days\n2 May | 9 May | 6" anchor=left,top,right
button archive at=0,278 size=254,34 text=Archive icon=box
button save at=266,278 size=254,34 text=Save icon=check style=accent anchor=left,top,right
)megui"},
{"Meeting notes", "Work", "note", "Who was there, what was said, what follows", true, R"megui(megui form 1
form title="Meeting notes" size=560,471
input meeting at=0,0 size=560,0 text=Meeting hint=Weekly anchor=left,top,right value="Weekly, 4 January"
chips chips at=0,66 size=560,0 items="Ada\nLinus\nGrace\nAlan" anchor=left,top,right value=0,1,2
label label at=0,106 size=560,0 text=Notes anchor=left,top,right
textarea textarea at=0,137 size=560,150 anchor=left,top,right value="- The release is on Friday\n- We need new pictures"
card what_follows at=0,299 size=560,126 text="What follows" icon=list-check anchor=left,top,right
  checkbox ada_writes_the_text at=0,0 size=532,0 text="Ada writes the text" anchor=left,top,right
  checkbox linus_builds_it at=0,40 size=532,0 text="Linus builds it" anchor=left,top,right
button copy at=0,437 size=274,34 text=Copy icon=copy
button send_to_all at=286,437 size=274,34 text="Send to all" icon=send style=accent anchor=left,top,right
)megui"},
{"Bug report", "Work", "bug", "What happened and how to see it", true, R"megui(megui form 1
form title="Bug report" size=500,416
label label at=0,0 size=500,0 text="Something went wrong?" style=title anchor=left,top,right
input in_one_line at=0,37 size=500,0 text="In one line" hint="The window stays empty" anchor=left,top,right
combo how_bad at=0,103 size=500,0 text="How bad" items="A detail\nAnnoying\nI cannot work" anchor=left,top,right value=1
label label2 at=0,149 size=500,0 text="What did you do before?" anchor=left,top,right
textarea textarea at=0,180 size=500,100 anchor=left,top,right value="1. \n2. \n3. "
checkbox send_the_log_file at=0,292 size=500,0 text="Send the log file" anchor=left,top,right value=true
checkbox tell_me_when_it_is_fix at=0,332 size=500,0 text="Tell me when it is fixed" anchor=left,top,right value=true
button send_the_report at=0,372 size=500,44 text="Send the report" icon=send style=accent anchor=left,top,right
)megui"},
{"Approval", "Work", "check-circle", "Somebody asks, you decide", true, R"megui(megui form 1
form title=Approval size=440,275
avatar linus_asks_for_5_days at=0,0 size=440,0 text="Linus asks for 5 days off" hint="10 to 14 February" style=online anchor=left,top,right
alert nobody_else_is_away at=0,56 size=440,0 text="Nobody else is away" hint="The team has enough people that week." style=success anchor=left,top,right
label label at=0,128 size=440,0 text="Your answer" anchor=left,top,right
textarea textarea at=0,159 size=440,70 anchor=left,top,right
button say_no at=0,241 size=214,34 text="Say no" icon=x style=danger
button say_yes at=226,241 size=214,34 text="Say yes" icon=check style=accent anchor=left,top,right
)megui"},
{"Job application", "Work", "suitcase", "For people who want to work with you", true, R"megui(megui form 1
form title="Job application" size=500,441
steps steps at=0,0 size=500,0 items="You\nWork\nLetter" anchor=left,top,right value=0
input name at=0,66 size=244,0 text=Name hint="Your name"
input email at=256,66 size=244,0 text=Email hint="you@example.com" anchor=left,top,right
combo which_job at=0,132 size=500,0 text="Which job" items="Developer\nDesigner\nSupport" anchor=left,top,right value=0
date from_when at=0,178 size=500,0 text="From when" anchor=left,top,right value=2027-03-01
range pay_per_year at=0,224 size=500,0 text="Pay per year" min=20 max=120 format="%.0f k" anchor=left,top,right value=40,60
label label at=0,274 size=500,0 text="Why you?" anchor=left,top,right
textarea textarea at=0,305 size=500,90 anchor=left,top,right
button add_a_file at=0,407 size=244,34 text="Add a file" icon=paperclip
button send at=256,407 size=244,34 text=Send icon=send style=accent anchor=left,top,right
)megui"},
{"Team this week", "Work", "users", "What people did, and how far you are", true, R"megui(megui form 1
form title="Team this week" size=640,342
stat done at=0,0 size=205,0 text=Done hint=+8 style=success value=34
stat open at=217,0 size=205,0 text=Open hint=-3 style=success value=12
stat late at=434,0 size=206,0 text=Late hint=+1 style=warning anchor=left,top,right value=2
card lately at=0,104 size=376,238 text=Lately icon=clock
  activity activity at=0,0 size=348,0 items="Ada finished Sign in | 4 files changed | 12 min\nLinus wrote a note | About the colors | 1 h\nGrace started Export | Until Friday | 3 h" anchor=left,top,right value=0
card good_at at=388,104 size=252,238 text="Good at" icon=target anchor=left,top,right
  radar radar at=0,0 size=224,180 items="Speed = 70\nQuality = 88\nTests = 64\nDesign = 90\nDocs = 52" max=100 anchor=left,top,right
)megui"},
{"Help and questions", "Work", "help", "Search, questions and somebody to ask", true, R"megui(megui form 1
form title="Help and questions" size=520,349
label label at=0,0 size=520,0 text="How can we help?" style=title anchor=left,top,right
input input at=0,37 size=520,0 hint="Type what you look for" style=search anchor=left,top,right
faq faq at=0,83 size=520,0 items="How do I add a person? | Open Team and press Invite. They get an email.\nWhere is my invoice? | Under Settings, Payments. There is one for each month.\nCan I get my data? | Yes. Settings, Export makes one file with everything.\nHow do I leave? | Settings, Account, at the very bottom." anchor=left,top,right value=0
button write_to_us at=0,315 size=254,34 text="Write to us" icon=mail
button chat at=266,315 size=254,34 text=Chat icon=chat style=accent anchor=left,top,right
)megui"},
{"Product page", "Shop", "shopping-cart", "Picture, price and into the cart", true, R"megui(megui form 1
form title="Product page" size=620,360
effect effect at=0,0 size=304,250 value=lights
card desk_lamp at=316,0 size=304,282 text="Desk lamp" icon=bulb anchor=left,top,right
  stat price at=0,0 size=276,0 text=Price hint="Free delivery" style=info anchor=left,top,right value="$49"
  rating n124_reviews at=0,104 size=276,0 text="124 reviews" anchor=left,top,right value=4
  combo color at=0,146 size=276,0 text=Color items="Black\nWhite\nBrass" anchor=left,top,right value=0
  number how_many at=0,192 size=276,0 text="How many" min=1 max=20 anchor=left,top,right value=1
markdown markdown at=0,294 size=620,0 text="Warm light, **three steps**, and it remembers the last one." anchor=left,top,right
button remember_it at=0,326 size=304,34 text="Remember it" icon=heart
button into_the_cart at=316,326 size=304,34 text="Into the cart" icon=shopping-cart style=accent anchor=left,top,right
)megui"},
{"Shopping cart", "Shop", "bag", "What is in it and what it costs", true, R"megui(megui form 1
form title="Shopping cart" size=540,414
table table at=0,0 size=540,140 items="Thing | Count | Price\nDesk lamp | 1 | $49\nChair | 2 | $238" anchor=left,top,right
input input at=0,152 size=396,0 hint="Code for a discount"
button use_it at=408,152 size=132,34 text="Use it" anchor=left,top,right
card together at=0,198 size=540,160 text=Together icon=credit-card anchor=left,top,right
  badge things at=0,0 size=512,0 text=Things hint="$287.00" style=info anchor=left,top,right
  badge delivery at=0,38 size=512,0 text=Delivery hint="$0.00" style=success anchor=left,top,right
  badge to_pay at=0,76 size=512,0 text="To pay" hint="$287.00" style=warning anchor=left,top,right
button go_to_checkout at=0,370 size=540,44 text="Go to checkout" icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Delivery address", "Shop", "truck", "Where it goes and how fast", true, R"megui(megui form 1
form title="Delivery address" size=460,366
steps steps at=0,0 size=460,0 items="Cart\nAddress\nPayment\nDone" anchor=left,top,right value=1
input first_name at=0,66 size=224,0 text="First name" hint=Ada
input last_name at=236,66 size=224,0 text="Last name" hint=Lovelace anchor=left,top,right
input street at=0,132 size=460,0 text=Street hint="Street and number" anchor=left,top,right
input code at=0,198 size=149,0 text=Code hint=10115
input city at=161,198 size=299,0 text=City hint=Berlin anchor=left,top,right
radio radio at=0,264 size=460,0 items="Free, 3 to 5 days\nFast, tomorrow, $9" anchor=left,top,right value=0
button back at=0,332 size=224,34 text=Back icon=arrow-left
button go_on at=236,332 size=224,34 text="Go on" icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Order status", "Shop", "package-open", "Where the parcel is", true, R"megui(megui form 1
form title="Order status" size=480,341
label label at=0,0 size=480,0 text="Your parcel is on its way" style=title anchor=left,top,right
steps steps at=0,37 size=480,0 items="Ordered\nPacked\nOn its way\nHere" anchor=left,top,right value=2
alert tomorrow_9_to_12 at=0,103 size=480,0 text="Tomorrow, 9 to 12" hint="The driver has 14 stops before you." style=info anchor=left,top,right
table table at=0,175 size=480,120 items="When | What\nToday 08:10 | Left Leipzig\nYesterday | Packed" anchor=left,top,right
button change_the_day at=0,307 size=234,34 text="Change the day" icon=calendar
button follow at=246,307 size=234,34 text=Follow icon=map-pin style=accent anchor=left,top,right
)megui"},
{"Choose a plan", "Shop", "gem", "Three plans next to each other", true, R"megui(megui form 1
form title="Choose a plan" size=700,343
label label at=0,0 size=700,0 text="Choose your plan" style=title anchor=left,top,right
label label2 at=0,37 size=700,0 text="You can change it at any time." style=dim anchor=left,top,right
card free at=0,67 size=225,276 text=Free icon=user
  stat a_month at=0,0 size=197,0 text="A month" hint="For ever" style=info anchor=left,top,right value="$0"
  checkbox n3_projects at=0,104 size=197,0 text="3 projects" anchor=left,top,right value=true
  checkbox n1_person at=0,144 size=197,0 text="1 person" anchor=left,top,right value=true
  button stay_free at=0,184 size=197,34 text="Stay free" anchor=left,top,right
card pro at=237,67 size=225,276 text=Pro icon=star
  stat a_month2 at=0,0 size=197,0 text="A month" hint="Most chosen" style=success anchor=left,top,right value="$20"
  checkbox everything at=0,104 size=197,0 text=Everything anchor=left,top,right value=true
  checkbox n5_people at=0,144 size=197,0 text="5 people" anchor=left,top,right value=true
  button take_pro at=0,184 size=197,34 text="Take Pro" icon=star style=accent anchor=left,top,right
card team at=474,67 size=226,276 text=Team icon=users anchor=left,top,right
  stat a_month3 at=0,0 size=198,0 text="A month" hint="For companies" style=info anchor=left,top,right value="$60"
  checkbox everything2 at=0,104 size=198,0 text=Everything anchor=left,top,right value=true
  checkbox no_limit at=0,144 size=198,0 text="No limit" anchor=left,top,right value=true
  button talk_to_us at=0,184 size=198,34 text="Talk to us" anchor=left,top,right
)megui"},
{"Budget", "Shop", "piggy-bank", "What came in, what went out", true, R"megui(megui form 1
form title=Budget size=560,378
stat came_in at=0,0 size=178,0 text="Came in" hint="+$200" style=success value="$3,200"
stat went_out at=190,0 size=178,0 text="Went out" hint="-$90" style=success value="$2,140"
stat left at=380,0 size=180,0 text=Left hint="+$290" style=success anchor=left,top,right value="$1,060"
card where_it_went at=0,104 size=274,228 text="Where it went" icon=pie-chart
  donut donut at=0,0 size=246,170 items="Home = 900\nFood = 520\nFun = 310\nOther = 410" anchor=left,top,right
card limits at=286,104 size=274,228 text=Limits icon=target anchor=left,top,right
  progress food at=0,0 size=246,0 text=Food anchor=left,top,right value=65
  progress fun at=0,46 size=246,0 text=Fun anchor=left,top,right value=88
  progress travel at=0,92 size=246,0 text=Travel anchor=left,top,right value=30
button new_income at=0,344 size=274,34 text="New income" icon=plus
button new_expense at=286,344 size=274,34 text="New expense" icon=minus style=accent anchor=left,top,right
)megui"},
{"Stock list", "Shop", "warehouse", "What is there and what is missing", true, R"megui(megui form 1
form title="Stock list" size=640,340
input input at=0,0 size=369,0 hint="Find something" style=search
button export at=381,0 size=123,34 text=Export icon=download
button add at=516,0 size=124,34 text=Add icon=plus style=accent anchor=left,top,right
alert n4_things_are_running at=0,46 size=640,0 text="4 things are running out" hint="Order them before Friday." style=warning anchor=left,top,right
table table at=0,118 size=640,180 items="Thing | Number | Place | Left\nLamp | L-100 | A1 | 42\nChair | C-220 | B4 | 3\nDesk | D-310 | B5 | 0\nShelf | S-120 | C2 | 18" anchor=left,top,right
pages pages at=0,310 size=640,0 max=12 anchor=left,top,right value=1
)megui"},
{"Book a room", "Shop", "bed", "Dates, guests and a room", true, R"megui(megui form 1
form title="Book a room" size=480,261
label label at=0,0 size=480,0 text="Where do you want to sleep?" style=title anchor=left,top,right
date from at=0,37 size=234,0 text=From value=2027-05-10
date to at=246,37 size=234,0 text=To anchor=left,top,right value=2027-05-14
number adults at=0,83 size=234,0 text=Adults min=1 max=8 value=2
number children at=246,83 size=234,0 text=Children min=0 max=6 anchor=left,top,right value=0
range price_a_night at=0,127 size=480,0 text="Price a night" min=20 max=400 format="$%.0f" anchor=left,top,right value=60,160
chips chips at=0,177 size=480,0 items="Breakfast\nParking\nPool\nDogs" anchor=left,top,right value=0
button show_rooms at=0,217 size=480,44 text="Show rooms" icon=search style=accent anchor=left,top,right
)megui"},
{"Restaurant order", "Shop", "utensils", "A menu and what was chosen", true, R"megui(megui form 1
form title="Restaurant order" size=560,336
tabs tabs at=0,0 size=560,176 items="Starters\nMain\nDrinks" anchor=left,top,right
  checkbox tomato_soup_6 at=0,0 size=560,0 text="Tomato soup, $6" anchor=left,top,right
  checkbox salad_7 at=0,40 size=560,0 text="Salad, $7" anchor=left,top,right value=true
  radio radio at=0,0 size=560,0 page=1 items="Pasta, $12\nFish, $19\nCurry, $14" anchor=left,top,right value=2
  combo how_hot at=0,98 size=560,0 page=1 text="How hot" items="Mild\nMedium\nHot" anchor=left,top,right value=1
  number water at=0,0 size=560,0 page=2 text=Water min=0 max=9 anchor=left,top,right value=1
  number lemonade at=0,44 size=560,0 page=2 text=Lemonade min=0 max=9 anchor=left,top,right value=0
input wishes at=0,188 size=560,0 text=Wishes hint="No onions" anchor=left,top,right
badge table at=0,254 size=560,0 text=Table hint=12 style=info anchor=left,top,right
button order_for_21 at=0,292 size=560,44 text="Order for $21" icon=chef-hat style=accent anchor=left,top,right
)megui"},
{"Three plans", "Shop", "gem", "What each one costs, side by side", true, R"megui(megui form 1
form title="Three plans" size=760,454
label label at=0,0 size=760,0 text="Choose your plan" style=gradient font=28 align=center anchor=left,top,right
segmented segmented at=0,56 size=760,0 items="Each month\nEach year" anchor=left,top,right value=0
price free at=0,104 size=245,0 text=Free hint="$0 | for ever" items="3 projects\n1 person\nHelp by email" value=Start
price pro at=257,104 size=245,0 text=Pro hint="$20 | a month" icon="Most chosen" items="Every project\n5 people\nHelp in a day" value="Take Pro"
price team at=514,104 size=246,0 text=Team hint="$60 | a month" items="Every project\n25 people\nHelp in an hour" anchor=left,top,right value="Take Team"
faq faq at=0,330 size=760,0 items="Can I stop at any time? | Yes, and you keep it until the end of the month.\nDo I need a card for Free? | No." anchor=left,top,right value=-1
)megui"},
{"Sale with a countdown", "Shop", "percent", "Runs out while people look", true, R"megui(megui form 1
form title="Sale with a countdown" size=460,378
ticker free_shipping_today_ev at=0,0 size=460,0 text="Free shipping today   *   Everything 30% off   *   Only until midnight" step=60 anchor=left,top,right
effect effect at=0,42 size=460,120 anchor=left,top,right value=sunset
label label at=0,174 size=460,0 text="Winter sale" style=shimmer font=32 align=center anchor=left,top,right
countdown it_ends_in at=0,236 size=460,0 text="It ends in" anchor=left,top,right value=43200
button show_me_everything at=0,334 size=460,44 text="Show me everything" icon=shopping-cart style=accent effect=shine anchor=left,top,right
)megui"},
{"Ticket", "Shop", "ticket", "A code to scan at the door", true, R"megui(megui form 1
form title=Ticket size=360,453
effect effect at=0,0 size=360,100 anchor=left,top,right value=lights
label label at=0,112 size=360,0 text="Night of the synths" style=title anchor=left,top,right
label label2 at=0,149 size=360,0 text="Friday, 21:00, hall 2" style=dim anchor=left,top,right
qr qr at=0,179 size=360,190 anchor=left,top,right value=TICKET-2027-0815
badge row at=0,381 size=174,0 text=Row hint=7 style=info
badge seat at=186,381 size=174,0 text=Seat hint=12 style=info anchor=left,top,right
button send_it_to_a_friend at=0,419 size=360,34 text="Send it to a friend" icon=send anchor=left,top,right
)megui"},
{"Where is my parcel", "Shop", "truck", "What happened to it, step by step", true, R"megui(megui form 1
form title="Where is my parcel" size=440,341
label label at=0,0 size=440,0 text="On its way to you" style=title anchor=left,top,right
steps steps at=0,37 size=440,0 items="Packed\nSent\nAt the door" anchor=left,top,right value=1
activity activity at=0,103 size=440,0 items="In the car | It comes between 14:00 and 16:00 | 08:12\nIn your city | Sorted for the last way | 04:40\nSent | It left the warehouse | Yesterday\nPacked | 2 things in one box | Yesterday" anchor=left,top,right value=0
button ask_about_it at=0,307 size=440,34 text="Ask about it" icon=chat anchor=left,top,right
)megui"},
{"Chat", "Social", "chat", "People on the left, words on the right", true, R"megui(megui form 1
form title=Chat size=680,374
card chats at=0,0 size=222,374 text=Chats icon=users
  input input at=0,0 size=194,0 hint=Find style=search anchor=left,top,right
  list list at=0,46 size=194,270 items="Ada\nLinus\nTeam\nGrace" icon=user anchor=left,top,right value=0
card ada at=234,0 size=446,374 text=Ada icon=chat anchor=left,top,right
  textarea textarea at=0,0 size=418,264 style="read only" anchor=left,top,right value="Ada: Did you see the new version?\nYou: Yes! The colors are great.\nAda: Shall we send it?"
  input input2 at=0,276 size=338,0 hint="Write something"
  button send at=350,276 size=68,34 icon=send style=accent anchor=left,top,right
)megui"},
{"Profile page", "Social", "user-circle", "Who somebody is, with numbers", true, R"megui(megui form 1
form title="Profile page" size=440,368 background=mesh backdrop=35
effect effect at=0,0 size=440,90 anchor=left,top,right value=ribbons
avatar ada_lovelace at=0,102 size=440,0 text="Ada Lovelace" hint="@ada, London" style=online anchor=left,top,right
markdown markdown at=0,158 size=440,0 text="Numbers, machines and **poetry**." anchor=left,top,right
stat posts at=0,190 size=214,0 text=Posts style=info value=128
stat followers at=226,190 size=214,0 text=Followers hint=+31 style=success anchor=left,top,right value=2,410
chips chips at=0,294 size=440,0 items="Math\nMusic\nBooks" anchor=left,top,right value=0,1,2
button message at=0,334 size=214,34 text=Message icon=send
button follow at=226,334 size=214,34 text=Follow icon=user-plus style=accent anchor=left,top,right
)megui"},
{"New post", "Social", "edit", "Text, a picture and who sees it", true, R"megui(megui form 1
form title="New post" size=440,364
avatar ada_lovelace at=0,0 size=440,0 text="Ada Lovelace" hint="Posts to everybody" style=online anchor=left,top,right
textarea textarea at=0,56 size=440,120 anchor=left,top,right
button picture at=0,188 size=138,34 text=Picture icon=image style=ghost
button place at=150,188 size=138,34 text=Place icon=map-pin style=ghost
button feeling at=300,188 size=140,34 text=Feeling icon=smile style=ghost anchor=left,top,right
combo who_sees_it at=0,234 size=440,0 text="Who sees it" items="Everybody\nFriends\nOnly me" anchor=left,top,right value=1
toggle allow_answers at=0,280 size=440,0 text="Allow answers" anchor=left,top,right value=true
button post_it at=0,320 size=440,44 text="Post it" icon=send style=accent anchor=left,top,right
)megui"},
{"Send feedback", "Social", "heart", "Stars and a few words", true, R"megui(megui form 1
form title="Send feedback" size=380,336
label label at=0,0 size=380,0 text="How do you like it?" style=title anchor=left,top,right
rating your_rating at=0,37 size=380,0 text="Your rating" anchor=left,top,right value=4
chips chips at=0,79 size=380,0 items="Fast\nPretty\nEasy\nUseful" anchor=left,top,right value=1
label label2 at=0,119 size=380,0 text="What could be better?" anchor=left,top,right
textarea textarea at=0,150 size=380,90 anchor=left,top,right
checkbox you_may_ask_me_about_i at=0,252 size=380,0 text="You may ask me about it" anchor=left,top,right
button send at=0,292 size=380,44 text=Send icon=send style=accent anchor=left,top,right
)megui"},
{"Survey", "Social", "list-check", "One question at a time", true, R"megui(megui form 1
form title=Survey size=460,295
progress question_3_of_8 at=0,0 size=460,0 text="Question 3 of 8" anchor=left,top,right value=37
label label at=0,46 size=460,0 text="How often do you use it?" style=title anchor=left,top,right
radio radio at=0,83 size=460,0 items="Every day\nEvery week\nSometimes\nThis is the first time" anchor=left,top,right value=0
slider how_easy_is_it at=0,211 size=460,0 text="How easy is it?" min=0 max=10 anchor=left,top,right value=8
button back at=0,261 size=224,34 text=Back icon=arrow-left
button next at=236,261 size=224,34 text=Next icon=arrow-right style=accent anchor=left,top,right
)megui"},
{"Video call", "Social", "video", "A big picture and the buttons below", true, R"megui(megui form 1
form title="Video call" size=640,382
effect effect at=0,0 size=640,280 anchor=left,top,right value=bokeh
avatar ada at=0,292 size=314,0 text=Ada hint=Talking style=online
avatar linus at=326,292 size=314,0 text=Linus hint=Muted style=busy anchor=left,top,right
button mute at=0,348 size=151,34 text=Mute icon=mic
button camera at=163,348 size=151,34 text=Camera icon=video
button share at=326,348 size=151,34 text=Share icon=monitor
button leave at=489,348 size=151,34 text=Leave icon=phone style=danger anchor=left,top,right
)megui"},
{"Mailbox", "Social", "inbox", "Folders, messages and the text", true, R"megui(megui form 1
form title=Mailbox size=760,340
list list at=0,0 size=147,340 items="Inbox\nStarred\nSent\nDrafts\nTrash" icon=inbox value=0
list list2 at=159,0 size=220,340 items="Ada: The new version\nLinus: Tests\nGrace: Lunch?" icon=mail value=0
card the_new_version at=391,0 size=369,340 text="The new version" icon=mail anchor=left,top,right
  avatar ada_lovelace at=0,0 size=341,0 text="Ada Lovelace" hint="to you, 09:14" style=online anchor=left,top,right
  markdown markdown at=0,56 size=341,0 text="Hello,\n\nthe **new version** is ready. Have a look when you have time." anchor=left,top,right
  button reply at=0,188 size=105,34 text=Reply icon=reply style=accent
  button forward at=117,188 size=105,34 text=Forward icon=forward
  button trash at=234,188 size=107,34 icon=trash style=danger anchor=left,top,right
)megui"},
{"Friends list", "Social", "users", "Who is there right now", true, R"megui(megui form 1
form title="Friends list" size=320,364
input input at=0,0 size=320,0 hint="Find a friend" style=search anchor=left,top,right
label label at=0,46 size=320,0 text="Here now" style=dim anchor=left,top,right
avatar ada at=0,76 size=320,0 text=Ada hint="Plays Harbor" style=online anchor=left,top,right
avatar linus at=0,132 size=320,0 text=Linus hint="In the menu" style=online anchor=left,top,right
label label2 at=0,188 size=320,0 text=Away style=dim anchor=left,top,right
avatar grace at=0,218 size=320,0 text=Grace hint="Back at 8" style=away anchor=left,top,right
avatar alan at=0,274 size=320,0 text=Alan hint="Do not disturb" style=busy anchor=left,top,right
button add_a_friend at=0,330 size=320,34 text="Add a friend" icon=user-plus style=accent anchor=left,top,right
)megui"},
{"Event page", "Social", "party", "What, when, and who comes", true, R"megui(megui form 1
form title="Event page" size=460,256 background=fireworks backdrop=45
label label at=0,0 size=460,0 text="New Year Party" style=rainbow font=28 align=center anchor=left,top,right
label label2 at=0,56 size=460,0 text="31 December, 20:00, at Ada's" style=dim anchor=left,top,right
markdown markdown at=0,86 size=460,0 text="Bring something to eat. There is **music** and a fire outside." anchor=left,top,right
stat come at=0,118 size=224,0 text=Come hint=+3 style=success value=18
stat maybe at=236,118 size=224,0 text=Maybe style=info anchor=left,top,right value=5
button i_cannot at=0,222 size=145,34 text="I cannot"
button maybe2 at=157,222 size=145,34 text=Maybe
button i_come at=314,222 size=146,34 text="I come" icon=check style=accent anchor=left,top,right
)megui"},
{"Group chat", "Social", "chat", "Bubbles, names and times", true, R"megui(megui form 1
form title="Group chat" size=460,300
bubble did_anybody_see_the_ne at=0,0 size=460,0 text="Did anybody see the new build?" hint="Ada | 10:24" anchor=left,top,right
bubble it_is_up_since_this_mo at=0,77 size=460,0 text="It is up since this morning." style=mine anchor=left,top,right
bubble the_glass_looks_great at=0,124 size=460,0 text="The glass looks great. Can we make the corners a bit rounder?" hint="Linus | 10:31" anchor=left,top,right
bubble on_it at=0,219 size=460,0 text="On it." style=mine anchor=left,top,right
input input at=0,266 size=373,0 hint="Write something"
button send at=385,266 size=75,34 icon=send style=accent anchor=left,top,right
)megui"},
{"What happened", "Social", "bell", "Everything new since yesterday", true, R"megui(megui form 1
form title="What happened" size=440,286
segmented segmented at=0,0 size=440,0 items="Everything\nAbout me" anchor=left,top,right value=0
activity activity at=0,48 size=440,0 items="Ada liked your form | Night drive | 5 min\nLinus wrote to you | See you at eight? | 1 h\nGrace follows you | She has 12 forms | 3 h\nNew version | 1.13 is here | Yesterday" anchor=left,top,right value=0
button i_have_seen_it_all at=0,252 size=440,34 text="I have seen it all" icon=check style=accent anchor=left,top,right
)megui"},
{"Business card", "Social", "user", "Who you are, and a code that opens it", true, R"megui(megui form 1
form title="Business card" size=420,208
card card at=0,0 size=244,162
  avatar ada_lovelace at=0,0 size=216,0 text="Ada Lovelace" hint=Mathematician style=online anchor=left,top,right
  label label at=0,56 size=216,0 text="ada@example.com" style=dim anchor=left,top,right
  label label2 at=0,86 size=216,0 text=London style=dim anchor=left,top,right
qr qr at=256,0 size=164,140 anchor=left,top,right value="https://example.com/ada"
button send_it at=0,174 size=204,34 text="Send it" icon=send style=accent
button copy_the_link at=216,174 size=204,34 text="Copy the link" icon=copy anchor=left,top,right
)megui"},
{"Music player", "Media", "music", "Cover, title and the buttons", true, R"megui(megui form 1
form title="Music player" size=360,413 background=waveform backdrop=45
effect effect at=0,0 size=360,190 anchor=left,top,right value=orbs
label label at=0,202 size=360,0 text="Northern Lights" style=shimmer font=22 align=center anchor=left,top,right
label label2 at=0,249 size=360,0 text="The Demo Band" style=dim anchor=left,top,right
slider position at=0,279 size=360,0 text=Position min=0 max=100 format="%.0f%%" anchor=left,top,right value=35
button skip_back at=0,329 size=112,34 icon=skip-back style=glass
button play at=124,329 size=112,34 icon=play style=accent
button skip_forward at=248,329 size=112,34 icon=skip-forward style=glass anchor=left,top,right
slider volume at=0,375 size=360,0 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
)megui"},
{"Video player", "Media", "film", "A picture with everything below it", true, R"megui(megui form 1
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
)megui"},
{"Mixer", "Media", "sliders", "Four channels with knobs", true, R"megui(megui form 1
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
)megui"},
{"Photo editor", "Media", "image", "A picture and its sliders", true, R"megui(megui form 1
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
)megui"},
{"Podcast", "Media", "mic", "Episodes and what plays now", true, R"megui(megui form 1
form title=Podcast size=520,370
avatar the_machine_hour at=0,0 size=520,0 text="The Machine Hour" hint="42 episodes" style=online anchor=left,top,right
list list at=0,56 size=520,160 items="42: How to draw glass\n41: Colors\n40: A talk with Grace\n39: Sound" icon=headphones anchor=left,top,right value=0
card n42_how_to_draw_glass at=0,228 size=520,142 text="42: How to draw glass" icon=headphones anchor=left,top,right
  slider position at=0,0 size=492,0 text=Position min=0 max=54 format="%.0f min" anchor=left,top,right value=12
  button n15_s at=0,50 size=156,34 text="-15 s" icon=rotate-left
  button play at=168,50 size=156,34 text=Play icon=play style=accent
  button n30_s at=336,50 size=156,34 text="+30 s" icon=rotate-right anchor=left,top,right
)megui"},
{"Gallery", "Media", "gallery", "Pictures in rows", true, R"megui(megui form 1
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
)megui"},
{"Recorder", "Media", "circle", "A big button and the level", true, R"megui(megui form 1
form title=Recorder size=360,333
label label at=0,0 size=360,0 text="00:12" style=gradient font=44 align=center anchor=left,top,right
effect effect at=0,81 size=360,110 anchor=left,top,right value=equalizer
combo microphone at=0,203 size=360,0 text=Microphone items="Built in\nHeadset" anchor=left,top,right value=0
slider level at=0,249 size=360,0 text=Level min=0 max=100 format="%.0f%%" anchor=left,top,right value=65
button pause at=0,299 size=174,34 text=Pause icon=pause
button stop at=186,299 size=174,34 text=Stop icon=square style=danger anchor=left,top,right
)megui"},
{"Equalizer", "Media", "sliders", "Six bands and what they do", true, R"megui(megui form 1
form title=Equalizer size=460,386
visualizer visualizer at=0,0 size=460,90 style=mirror anchor=left,top,right
segmented segmented at=0,102 size=460,0 items="Flat\nRock\nVoice\nNight" anchor=left,top,right value=1
equalizer equalizer at=0,150 size=460,190 items="60\n150\n400\n1k\n2.4k\n15k" min=-12 max=12 anchor=left,top,right value=4,2,-1,1,3,5
button reset at=0,352 size=224,34 text=Reset icon=rotate-left
button keep_it at=236,352 size=224,34 text="Keep it" icon=check style=accent anchor=left,top,right
)megui"},
{"Radio", "Media", "radio", "What plays now, with moving bars", true, R"megui(megui form 1
form title=Radio size=400,441
ticker now_northern_lights_by at=0,0 size=400,0 text="Now: Northern Lights by The Demo Band   *   Next: Harbor at Night" step=45 anchor=left,top,right
visualizer visualizer at=0,42 size=400,110 style=bars anchor=left,top,right
label label at=0,164 size=400,0 text="Night radio" style=title anchor=left,top,right
slider volume at=0,201 size=400,0 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=70
button skip_back at=0,251 size=125,34 icon=skip-back style=glass
button play at=137,251 size=125,34 icon=play style=accent
button skip_forward at=274,251 size=126,34 icon=skip-forward style=glass anchor=left,top,right
activity activity at=0,297 size=400,0 items="Northern Lights | The Demo Band | now\nSlow Train | Ada and the Engines | 4 min\nPaper Boats | Grace | 9 min" anchor=left,top,right value=0
)megui"},
{"Main menu", "Games", "gamepad", "Title and five buttons", true, R"megui(megui form 1
form title="Main menu" size=380,356 background=synthwave
label label at=0,32 size=380,0 text="NIGHT DRIVE" style=rainbow font=34 align=center anchor=left,top,right
label label2 at=0,98 size=380,0 text="Version 1.0" style=dim anchor=left,top,right
button play at=0,128 size=380,44 text=Play icon=play style=accent effect=shine motion=up anchor=left,top,right
button garage at=0,184 size=380,34 text=Garage icon=wrench style=glass anchor=left,top,right
button friends at=0,230 size=380,34 text=Friends icon=users style=glass anchor=left,top,right
button options at=0,276 size=380,34 text=Options icon=settings style=glass anchor=left,top,right
button quit at=0,322 size=380,34 text=Quit icon=log-out style=ghost anchor=left,top,right
)megui"},
{"Pause menu", "Games", "pause", "What people need in the middle of a game", true, R"megui(megui form 1
form title="Pause menu" size=320,330 opacity=92
label label at=0,0 size=320,0 text=Paused style=gradient font=28 align=center anchor=left,top,right
button go_on at=0,56 size=320,44 text="Go on" icon=play style=accent anchor=left,top,right
button save at=0,112 size=320,34 text=Save icon=save anchor=left,top,right
button load at=0,158 size=320,34 text=Load icon=folder anchor=left,top,right
button options at=0,204 size=320,34 text=Options icon=settings anchor=left,top,right
button main_menu at=0,250 size=320,34 text="Main menu" icon=home anchor=left,top,right
button quit at=0,296 size=320,34 text=Quit icon=log-out style=danger anchor=left,top,right
)megui"},
{"Game options", "Games", "sliders", "Picture, sound and controls", true, R"megui(megui form 1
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
)megui"},
{"Inventory", "Games", "backpack", "What you carry, and one thing up close", true, R"megui(megui form 1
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
)megui"},
{"Character", "Games", "user", "Name, looks and points", true, R"megui(megui form 1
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
)megui"},
{"Skill tree", "Games", "tree", "Three ways to become better", true, R"megui(megui form 1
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
)megui"},
{"Leaderboard", "Games", "trophy", "Who is best this week", true, R"megui(megui form 1
form title=Leaderboard size=460,392
label label at=0,0 size=460,0 text="Best of the week" style=gradient font=24 align=center anchor=left,top,right
tabs tabs at=0,50 size=460,224 items="This week\nAll time" anchor=left,top,right
  table table at=0,0 size=460,180 items="Place | Name | Points\n1 | Ada | 12,400\n2 | Linus | 11,050\n3 | Grace | 9,870\n4 | You | 9,120" anchor=left,top,right
  table table2 at=0,0 size=460,180 page=1 items="Place | Name | Points\n1 | Grace | 98,200\n2 | Ada | 91,300" anchor=left,top,right
alert n750_points_to_place_3 at=0,286 size=460,0 text="750 points to place 3" hint="Two good rounds are enough." style=info anchor=left,top,right
button play_a_round at=0,358 size=460,34 text="Play a round" icon=play style=accent anchor=left,top,right
)megui"},
{"Mission", "Games", "target", "What to do and what one gets", true, R"megui(megui form 1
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
)megui"},
{"Shop keeper", "Games", "store", "Buy and sell", true, R"megui(megui form 1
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
)megui"},
{"Lobby", "Games", "users", "Before the round begins", true, R"megui(megui form 1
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
)megui"},
{"Game over", "Games", "skull", "The end, and once more", true, R"megui(megui form 1
form title="Game over" size=380,306 background=embers backdrop=60
label label at=0,0 size=380,0 text="Game over" style=wave font=34 align=center anchor=left,top,right
stat points at=0,66 size=184,0 text=Points hint="New best!" style=success value=8,240
stat time at=196,66 size=184,0 text=Time style=info anchor=left,top,right value="12:40"
progress level_7 at=0,170 size=380,0 text="Level 7" anchor=left,top,right value=72
button once_more at=0,216 size=380,44 text="Once more" icon=refresh style=accent anchor=left,top,right
button main_menu at=0,272 size=380,34 text="Main menu" icon=home style=ghost anchor=left,top,right
)megui"},
{"Bag with slots", "Games", "backpack", "24 places, health and what one costs", true, R"megui(megui form 1
form title="Bag with slots" size=520,310
health health at=0,0 size=254,0 text=Health icon=heart max=100 value=72
health energy at=266,0 size=254,0 text=Energy icon=zap max=100 style=energy anchor=left,top,right value=45
slots bag at=0,50 size=520,0 text=Bag items="sword\nshield\nheart = 5\nkey = 2\nstar = 12\ngem\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n" max=8 anchor=left,top,right value=0
button use_it at=0,274 size=165,34 text="Use it" icon=hand style=accent
button sort at=177,274 size=165,34 text=Sort icon=sliders
hold throw_it_away at=354,274 size=166,0 text="Throw it away" icon=trash style=danger anchor=left,top,right
)megui"},
{"Fight", "Games", "sword", "Two sides, their health and what you can do", true, R"megui(megui form 1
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
)megui"},
{"Compare fighters", "Games", "target", "What two of them are good at", true, R"megui(megui form 1
form title="Compare fighters" size=560,392
card ada_the_wizard at=0,0 size=274,268 text="Ada, the wizard" icon=sparkles
  radar radar at=0,0 size=246,210 items="Strength = 30\nMagic = 95\nSpeed = 55\nLuck = 70\nArmor = 25" max=100 anchor=left,top,right
card linus_the_knight at=286,0 size=274,268 text="Linus, the knight" icon=shield anchor=left,top,right
  radar radar2 at=0,0 size=246,210 items="Strength = 90\nMagic = 15\nSpeed = 40\nLuck = 45\nArmor = 95" max=100 anchor=left,top,right
segmented who_fights at=0,280 size=560,0 text="Who fights?" items="Ada\nLinus" anchor=left,top,right value=0
button fight at=0,348 size=560,44 text=Fight icon=sword style=accent anchor=left,top,right
)megui"},
{"Touch controls", "Games", "gamepad", "A stick and three buttons", true, R"megui(megui form 1
form title="Touch controls" size=520,184
joystick move at=0,0 size=198,170 text=Move
card card at=321,0 size=199,184 anchor=left,top,right
  button jump at=0,0 size=171,34 text=Jump icon=arrow-up style=accent anchor=left,top,right
  button hit at=0,46 size=171,34 text=Hit icon=sword anchor=left,top,right
  button use at=0,92 size=171,34 text=Use icon=hand anchor=left,top,right
)megui"},
{"Daily reward", "Games", "gift", "Come back tomorrow for more", true, R"megui(megui form 1
form title="Daily reward" size=440,268
label label at=0,0 size=440,0 text="Day 4 of 7" style=gradient font=28 align=center anchor=left,top,right
slots slots at=0,56 size=440,0 items="check\ncheck\ncheck\ngift\ngem\nstar\ntrophy" max=7 anchor=left,top,right value=3
countdown the_next_one_in at=0,126 size=440,0 text="The next one in" anchor=left,top,right value=40200
button take_it at=0,224 size=440,44 text="Take it" icon=gift style=accent effect=shine anchor=left,top,right
)megui"},
{"File manager", "Tools", "folder", "Folders, files and a path", true, R"megui(megui form 1
form title="File manager" size=720,366
crumbs crumbs at=0,0 size=720,0 items="Home\nDocuments\nWork" anchor=left,top,right value=2
list list at=0,40 size=177,280 items="Home\nDesktop\nDocuments\nPictures\nMusic" icon=folder value=0
table table at=189,40 size=531,280 items="Name | Size | Changed\nPlan.txt | 4 KB | Today\nBudget.csv | 12 KB | Monday\nPhoto.png | 2.1 MB | 3 May" anchor=left,top,right
button new_folder at=0,332 size=171,34 text="New folder" icon=folder-plus
button copy at=183,332 size=171,34 text=Copy icon=copy
button move at=366,332 size=171,34 text=Move icon=arrow-right
button delete at=549,332 size=171,34 text=Delete icon=trash style=danger anchor=left,top,right
)megui"},
{"Text editor", "Tools", "file-text", "Open, write and save", true, R"megui(megui form 1
form title="Text editor" size=640,414
button new at=0,0 size=151,34 text=New icon=file-plus
button open at=163,0 size=151,34 text=Open icon=folder
button save at=326,0 size=151,34 text=Save icon=save style=accent
button find at=489,0 size=151,34 text=Find icon=search anchor=left,top,right
textarea textarea at=0,46 size=640,330 anchor=left,top,right value="Write here."
badge lines at=0,388 size=205,0 text=Lines hint=1 style=info
badge words at=217,388 size=205,0 text=Words hint=2 style=info
badge saved at=434,388 size=206,0 text=Saved hint=yes style=success anchor=left,top,right
)megui"},
{"Code runner", "Tools", "terminal", "Code on top, what it says below", true, R"megui(megui form 1
form title="Code runner" size=680,419
combo language at=0,0 size=218,0 text=Language items="Python\nJavaScript\nLua" value=0
button run at=230,0 size=218,34 text=Run icon=play style=accent
button stop at=460,0 size=220,34 text=Stop icon=square anchor=left,top,right
textarea textarea at=0,46 size=680,220 style=code anchor=left,top,right value="for n in range(3):\n    print('Hello', n)"
label label at=0,278 size=680,0 text=Output anchor=left,top,right
textarea textarea2 at=0,309 size=680,110 style="read only" anchor=left,top,right value="Hello 0\nHello 1\nHello 2"
)megui"},
{"Database browser", "Tools", "database", "Tables, a question and the answer", true, R"megui(megui form 1
form title="Database browser" size=740,396
card tables at=0,0 size=182,396 text=Tables icon=table
  list list at=0,0 size=154,330 items="customers\norders\nproducts" icon=table anchor=left,top,right value=0
card question at=194,0 size=546,396 text=Question icon=code anchor=left,top,right
  textarea textarea at=0,0 size=518,100 style=code anchor=left,top,right value="SELECT name, city FROM customers"
  button ask at=0,112 size=518,34 text=Ask icon=play style=accent anchor=left,top,right
  table table at=0,158 size=518,180 items="name | city\nAda | London\nGrace | New York\nLinus | Helsinki" anchor=left,top,right
)megui"},
{"Request tester", "Tools", "send", "Sends something to an address and shows the answer", true, R"megui(megui form 1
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
)megui"},
{"Converter", "Tools", "refresh", "From one unit to another", true, R"megui(megui form 1
form title=Converter size=380,212
combo what at=0,0 size=380,0 text=What items="Length\nWeight\nWarmth\nSpeed" anchor=left,top,right value=0
number from at=0,46 size=184,0 text=From min=0 max=100000 format="%.2f" value=1
combo combo at=196,46 size=184,0 items="Meter\nFoot\nMile" anchor=left,top,right value=0
icon arrow_down at=0,92 size=380,28 icon=arrow-down style=accent anchor=left,top,right
number to at=0,132 size=184,0 text=To min=0 max=100000 format="%.2f" value=3.28
combo combo2 at=196,132 size=184,0 items="Meter\nFoot\nMile" anchor=left,top,right value=1
button swap at=0,178 size=380,34 text=Swap icon=arrow-up-down anchor=left,top,right
)megui"},
{"Calculator", "Tools", "calculator", "Digits and the four operations", true, R"megui(megui form 1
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
)megui"},
{"Color tool", "Tools", "palette", "A color, its values and friends", true, R"megui(megui form 1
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
)megui"},
{"Install wizard", "Tools", "package-open", "Next, next, done", true, R"megui(megui form 1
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
)megui"},
{"Downloads", "Tools", "download", "What comes and how far it is", true, R"megui(megui form 1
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
)megui"},
{"Update available", "Tools", "refresh", "What is new, and two buttons", true, R"megui(megui form 1
form title="Update available" size=440,234
icon sparkles at=0,0 size=214,56 icon=sparkles style=accent
label label at=226,0 size=214,0 text="Version 2.0 is here" style=title anchor=left,top,right
markdown markdown at=0,68 size=440,0 text="- Faster start\n- New colors\n- **Sounds** for buttons" anchor=left,top,right
toggle do_this_by_itself_next at=0,160 size=440,0 text="Do this by itself next time" anchor=left,top,right value=true
button later at=0,200 size=214,34 text=Later
button update_now at=226,200 size=214,34 text="Update now" icon=download style=accent anchor=left,top,right
)megui"},
{"Disk cleaner", "Tools", "trash", "What can go, and how much that is", true, R"megui(megui form 1
form title="Disk cleaner" size=480,404
donut donut at=0,0 size=480,170 items="Programs = 180\nPictures = 90\nRubbish = 24\nFree = 206" anchor=left,top,right
card can_go at=0,182 size=480,166 text="Can go" icon=trash anchor=left,top,right
  checkbox temporary_files_12_gb at=0,0 size=452,0 text="Temporary files, 12 GB" anchor=left,top,right value=true
  checkbox old_updates_9_gb at=0,40 size=452,0 text="Old updates, 9 GB" anchor=left,top,right value=true
  checkbox the_bin_3_gb at=0,80 size=452,0 text="The bin, 3 GB" anchor=left,top,right
button make_21_gb_free at=0,360 size=480,44 text="Make 21 GB free" icon=eraser style=accent anchor=left,top,right
)megui"},
{"Log viewer", "Tools", "file-text", "Lines, filters and a search", true, R"megui(megui form 1
form title="Log viewer" size=720,352
input input at=0,0 size=417,0 hint="Find in the log" style=search
combo combo at=429,0 size=139,0 items="Everything\nWarnings\nErrors" value=0
button clear at=580,0 size=140,34 text=Clear icon=eraser anchor=left,top,right
table table at=0,46 size=720,260 items="Time | Level | What\n12:01:04 | info | Started\n12:01:05 | info | Listening on 8080\n12:03:41 | warning | Slow answer, 1.2 s\n12:04:02 | error | Cannot reach the database" anchor=left,top,right
toggle follow_new_lines at=0,318 size=354,0 text="Follow new lines" value=true
button save_as_a_file at=366,318 size=354,34 text="Save as a file" icon=save anchor=left,top,right
)megui"},
{"Quiz", "Everyday", "help", "A question with four answers", true, R"megui(megui form 1
form title=Quiz size=460,293
progress question_4_of_10 at=0,0 size=460,0 text="Question 4 of 10" anchor=left,top,right value=40
label label at=0,46 size=460,0 text="Which planet is the largest?" style=title anchor=left,top,right
radio radio at=0,83 size=460,0 items="Mars\nJupiter\nVenus\nSaturn" anchor=left,top,right value=1
badge points at=0,211 size=224,0 text=Points hint=30 style=success
badge time at=236,211 size=224,0 text=Time hint="12 s" style=warning anchor=left,top,right
button check at=0,249 size=460,44 text=Check icon=check style=accent anchor=left,top,right
)megui"},
{"Flash cards", "Everyday", "book", "Learn words, one by one", true, R"megui(megui form 1
form title="Flash cards" size=400,315
progress n12_of_40 at=0,0 size=400,0 text="12 of 40" anchor=left,top,right value=30
card english at=0,46 size=400,177 text=English icon=book anchor=left,top,right
  label label at=0,0 size=372,0 text=lighthouse style=gradient font=30 align=center anchor=left,top,right
  icon lighthouse at=0,59 size=372,60 icon=lighthouse style=accent anchor=left,top,right
button show_the_answer at=0,235 size=400,34 text="Show the answer" icon=eye anchor=left,top,right
button again at=0,281 size=125,34 text=Again icon=rotate-left style=danger
button hard at=137,281 size=125,34 text=Hard
button easy at=274,281 size=126,34 text=Easy icon=check style=accent anchor=left,top,right
)megui"},
{"Course", "Everyday", "school", "Lessons and how far one is", true, R"megui(megui form 1
form title=Course size=560,319
label label at=0,0 size=560,0 text="Draw your first form" style=title anchor=left,top,right
progress n3_of_8_lessons at=0,37 size=560,0 text="3 of 8 lessons" anchor=left,top,right value=37
list list at=0,83 size=219,236 items="1. Hello\n2. Buttons\n3. Colors\n4. Sound" icon=circle-play value=2
card n3_colors at=231,83 size=329,236 text="3. Colors" icon=palette anchor=left,top,right
  effect effect at=0,0 size=301,80 anchor=left,top,right value=mesh
  markdown markdown at=0,92 size=301,0 text="Every form has a **theme**. You can change each color." anchor=left,top,right
  button go_on at=0,144 size=301,34 text="Go on" icon=play style=accent anchor=left,top,right
)megui"},
{"Appointment", "Everyday", "stethoscope", "A day, a time and why", true, R"megui(megui form 1
form title=Appointment size=440,360
combo doctor at=0,0 size=440,0 text=Doctor items="Dr. Hopper\nDr. Turing" anchor=left,top,right value=0
date day at=0,46 size=440,0 text=Day anchor=left,top,right value=2027-01-20
label label at=0,92 size=440,0 text="Free times" anchor=left,top,right
chips chips at=0,123 size=440,0 items="9:00\n9:30\n11:00\n14:00\n15:30" anchor=left,top,right value=2
label label2 at=0,163 size=440,0 text="What is it about?" anchor=left,top,right
textarea textarea at=0,194 size=440,70 anchor=left,top,right
checkbox it_is_my_first_visit at=0,276 size=440,0 text="It is my first visit" anchor=left,top,right
button book_it at=0,316 size=440,44 text="Book it" icon=calendar-check style=accent anchor=left,top,right
)megui"},
{"Recipe", "Everyday", "chef-hat", "What one needs and what to do", true, R"megui(megui form 1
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
)megui"},
{"Habit tracker", "Everyday", "calendar-check", "Small things, every day", true, R"megui(megui form 1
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
)megui"},
{"Travel plan", "Everyday", "plane", "Where, when and what to bring", true, R"megui(megui form 1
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
)megui"},
{"Train departures", "Everyday", "train", "Which train leaves when", true, R"megui(megui form 1
form title="Train departures" size=560,309 theme=contrast
label label at=0,0 size=560,0 text=Departures style=title anchor=left,top,right
table table at=0,37 size=560,200 items="Time | To | Track | Late\n14:02 | Hamburg | 4 | \n14:10 | Munich | 7 | 5 min\n14:21 | Cologne | 2 | \n14:35 | Dresden | 9 | 12 min" anchor=left,top,right
alert track_change at=0,249 size=560,0 text="Track change" hint="The 14:10 to Munich leaves from track 7." style=warning anchor=left,top,right
)megui"},
{"Alarm clock", "Everyday", "clock", "When to wake up, and how", true, R"megui(megui form 1
form title="Alarm clock" size=380,300
time wake_me_at at=0,0 size=380,0 text="Wake me at" anchor=left,top,right value="07:00"
chips chips at=0,46 size=380,0 items="Mo\nTu\nWe\nTh\nFr\nSa\nSu" anchor=left,top,right value=0,1,2,3,4
combo sound at=0,120 size=380,0 text=Sound items="Chime\nBirds\nRadio" anchor=left,top,right value=1
slider volume at=0,166 size=380,0 text=Volume min=0 max=100 format="%.0f%%" anchor=left,top,right value=60
toggle a_little_later_five_mi at=0,216 size=380,0 text="A little later, five minutes" anchor=left,top,right value=true
button good_night at=0,256 size=380,44 text="Good night" icon=moon style=accent anchor=left,top,right
)megui"},
{"Pick a day and a time", "Everyday", "calendar", "A month, and when on that day", true, R"megui(megui form 1
form title="Pick a day and a time" size=620,318
calendar calendar at=0,0 size=304,0 value=2027-01-15
card on_that_day at=316,0 size=304,272 text="On that day" icon=clock anchor=left,top,right
  time from at=0,0 size=276,0 text=From anchor=left,top,right value="14:30"
  time to at=0,46 size=276,0 text=To anchor=left,top,right value="15:30"
  combo where at=0,92 size=276,0 text=Where items="Room 1\nRoom 2\nOnline" anchor=left,top,right value=0
  toggle remind_me at=0,138 size=276,0 text="Remind me" anchor=left,top,right value=true
button cancel at=0,284 size=304,34 text=Cancel
button take_it at=316,284 size=304,34 text="Take it" icon=check style=accent anchor=left,top,right
)megui"},
{"New Year", "Everyday", "sparkles", "Counts down to midnight", true, R"megui(megui form 1
form title="New Year" size=480,208 background=fireworks
label label at=0,0 size=480,0 text="Happy New Year" style=rainbow font=34 align=center anchor=left,top,right
countdown midnight_in at=0,66 size=480,0 text="Midnight in" anchor=left,top,right value=3725
button celebrate at=0,164 size=480,44 text=Celebrate icon=sparkles style=accent effect=confetti anchor=left,top,right
)megui"},
{"Share the Wi-Fi", "Everyday", "wifi", "Guests scan it instead of typing", true, R"megui(megui form 1
form title="Share the Wi-Fi" size=340,369
icon wifi at=0,0 size=340,44 icon=wifi style=accent anchor=left,top,right
label label at=0,56 size=340,0 text="Guests welcome" style=title anchor=left,top,right
qr qr at=0,93 size=340,200 anchor=left,top,right value="WIFI:T:WPA;S:Our home;P:make your own;;"
label label2 at=0,305 size=340,0 text="Point the camera of your phone at it." style=dim anchor=left,top,right
button print_it at=0,335 size=340,34 text="Print it" icon=printer anchor=left,top,right
)megui"},
