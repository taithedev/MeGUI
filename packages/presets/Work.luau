-- Made by tools/presets.mjs
return {
	{
		name = "Task board",
		icon = "kanban",
		hint = "Three columns with work",
		form = true,
		text = [=[
megui form 1
form title="Task board" size=760,354
input input at=0,0 size=598,0 hint="Find a task" style=search
button new_task at=610,0 size=150,34 text="New task" icon=plus style=accent anchor=left,top,right
card to_do at=0,46 size=245,308 text="To do" icon=circle
  list list at=0,0 size=217,250 items="Write the guide\nFix the login\nDraw icons" icon=circle anchor=left,top,right value=0
card doing at=257,46 size=245,308 text=Doing icon=circle-dot
  list list2 at=0,0 size=217,250 items="New editor\nFaster start" icon=circle-dot anchor=left,top,right value=0
card done at=514,46 size=246,308 text=Done icon=check-circle anchor=left,top,right
  list list3 at=0,0 size=218,250 items="Release 1.2\nTests\nWebsite" icon=check anchor=left,top,right value=0
]=],
	},
	{
		name = "Task details",
		icon = "check-square",
		hint = "One task with everything about it",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "New project",
		icon = "folder-plus",
		hint = "Three steps to a project",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Calendar event",
		icon = "calendar",
		hint = "When, where and with whom",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Time tracker",
		icon = "clock",
		hint = "Start, stop and what the week was",
		form = true,
		text = [=[
megui form 1
form title="Time tracker" size=520,497
label label at=0,0 size=520,0 text="01:24:36" style=gradient font=40 align=center anchor=left,top,right
input input at=0,75 size=520,0 hint="What are you working on?" anchor=left,top,right
button pause at=0,121 size=254,34 text=Pause icon=pause
button stop at=266,121 size=254,34 text=Stop icon=square style=danger anchor=left,top,right
card this_week at=0,167 size=520,188 text="This week" icon=chart anchor=left,top,right
  chart hours at=0,0 size=492,130 text=Hours items="6.5\n7.2\n8\n5.4\n3" style=bars anchor=left,top,right
table table at=0,367 size=520,130 items="Project | Hours\nWebsite | 14.2\nApp | 9.1\nMeetings | 6.8" anchor=left,top,right
]=],
	},
	{
		name = "Invoice",
		icon = "file-text",
		hint = "Customer, lines and the total",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Employee",
		icon = "id-card",
		hint = "A person in a company",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Meeting notes",
		icon = "note",
		hint = "Who was there, what was said, what follows",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Bug report",
		icon = "bug",
		hint = "What happened and how to see it",
		form = true,
		text = [=[
megui form 1
form title="Bug report" size=500,416
label label at=0,0 size=500,0 text="Something went wrong?" style=title anchor=left,top,right
input in_one_line at=0,37 size=500,0 text="In one line" hint="The window stays empty" anchor=left,top,right
combo how_bad at=0,103 size=500,0 text="How bad" items="A detail\nAnnoying\nI cannot work" anchor=left,top,right value=1
label label2 at=0,149 size=500,0 text="What did you do before?" anchor=left,top,right
textarea textarea at=0,180 size=500,100 anchor=left,top,right value="1. \n2. \n3. "
checkbox send_the_log_file at=0,292 size=500,0 text="Send the log file" anchor=left,top,right value=true
checkbox tell_me_when_it_is_fix at=0,332 size=500,0 text="Tell me when it is fixed" anchor=left,top,right value=true
button send_the_report at=0,372 size=500,44 text="Send the report" icon=send style=accent anchor=left,top,right
]=],
	},
	{
		name = "Approval",
		icon = "check-circle",
		hint = "Somebody asks, you decide",
		form = true,
		text = [=[
megui form 1
form title=Approval size=440,275
avatar linus_asks_for_5_days at=0,0 size=440,0 text="Linus asks for 5 days off" hint="10 to 14 February" style=online anchor=left,top,right
alert nobody_else_is_away at=0,56 size=440,0 text="Nobody else is away" hint="The team has enough people that week." style=success anchor=left,top,right
label label at=0,128 size=440,0 text="Your answer" anchor=left,top,right
textarea textarea at=0,159 size=440,70 anchor=left,top,right
button say_no at=0,241 size=214,34 text="Say no" icon=x style=danger
button say_yes at=226,241 size=214,34 text="Say yes" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Job application",
		icon = "suitcase",
		hint = "For people who want to work with you",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Team this week",
		icon = "users",
		hint = "What people did, and how far you are",
		form = true,
		text = [=[
megui form 1
form title="Team this week" size=640,342
stat done at=0,0 size=205,0 text=Done hint=+8 style=success value=34
stat open at=217,0 size=205,0 text=Open hint=-3 style=success value=12
stat late at=434,0 size=206,0 text=Late hint=+1 style=warning anchor=left,top,right value=2
card lately at=0,104 size=376,238 text=Lately icon=clock
  activity activity at=0,0 size=348,0 items="Ada finished Sign in | 4 files changed | 12 min\nLinus wrote a note | About the colors | 1 h\nGrace started Export | Until Friday | 3 h" anchor=left,top,right value=0
card good_at at=388,104 size=252,238 text="Good at" icon=target anchor=left,top,right
  radar radar at=0,0 size=224,180 items="Speed = 70\nQuality = 88\nTests = 64\nDesign = 90\nDocs = 52" max=100 anchor=left,top,right
]=],
	},
	{
		name = "Help and questions",
		icon = "help",
		hint = "Search, questions and somebody to ask",
		form = true,
		text = [=[
megui form 1
form title="Help and questions" size=520,349
label label at=0,0 size=520,0 text="How can we help?" style=title anchor=left,top,right
input input at=0,37 size=520,0 hint="Type what you look for" style=search anchor=left,top,right
faq faq at=0,83 size=520,0 items="How do I add a person? | Open Team and press Invite. They get an email.\nWhere is my invoice? | Under Settings, Payments. There is one for each month.\nCan I get my data? | Yes. Settings, Export makes one file with everything.\nHow do I leave? | Settings, Account, at the very bottom." anchor=left,top,right value=0
button write_to_us at=0,315 size=254,34 text="Write to us" icon=mail
button chat at=266,315 size=254,34 text=Chat icon=chat style=accent anchor=left,top,right
]=],
	},
}
