-- Made by tools/presets.mjs
return {
	{
		name = "Product page",
		icon = "shopping-cart",
		hint = "Picture, price and into the cart",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Shopping cart",
		icon = "bag",
		hint = "What is in it and what it costs",
		form = true,
		text = [=[
megui form 1
form title="Shopping cart" size=540,414
table table at=0,0 size=540,140 items="Thing | Count | Price\nDesk lamp | 1 | $49\nChair | 2 | $238" anchor=left,top,right
input input at=0,152 size=396,0 hint="Code for a discount"
button use_it at=408,152 size=132,34 text="Use it" anchor=left,top,right
card together at=0,198 size=540,160 text=Together icon=credit-card anchor=left,top,right
  badge things at=0,0 size=512,0 text=Things hint="$287.00" style=info anchor=left,top,right
  badge delivery at=0,38 size=512,0 text=Delivery hint="$0.00" style=success anchor=left,top,right
  badge to_pay at=0,76 size=512,0 text="To pay" hint="$287.00" style=warning anchor=left,top,right
button go_to_checkout at=0,370 size=540,44 text="Go to checkout" icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Delivery address",
		icon = "truck",
		hint = "Where it goes and how fast",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Order status",
		icon = "package-open",
		hint = "Where the parcel is",
		form = true,
		text = [=[
megui form 1
form title="Order status" size=480,341
label label at=0,0 size=480,0 text="Your parcel is on its way" style=title anchor=left,top,right
steps steps at=0,37 size=480,0 items="Ordered\nPacked\nOn its way\nHere" anchor=left,top,right value=2
alert tomorrow_9_to_12 at=0,103 size=480,0 text="Tomorrow, 9 to 12" hint="The driver has 14 stops before you." style=info anchor=left,top,right
table table at=0,175 size=480,120 items="When | What\nToday 08:10 | Left Leipzig\nYesterday | Packed" anchor=left,top,right
button change_the_day at=0,307 size=234,34 text="Change the day" icon=calendar
button follow at=246,307 size=234,34 text=Follow icon=map-pin style=accent anchor=left,top,right
]=],
	},
	{
		name = "Choose a plan",
		icon = "gem",
		hint = "Three plans next to each other",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Budget",
		icon = "piggy-bank",
		hint = "What came in, what went out",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Stock list",
		icon = "warehouse",
		hint = "What is there and what is missing",
		form = true,
		text = [=[
megui form 1
form title="Stock list" size=640,340
input input at=0,0 size=369,0 hint="Find something" style=search
button export at=381,0 size=123,34 text=Export icon=download
button add at=516,0 size=124,34 text=Add icon=plus style=accent anchor=left,top,right
alert n4_things_are_running at=0,46 size=640,0 text="4 things are running out" hint="Order them before Friday." style=warning anchor=left,top,right
table table at=0,118 size=640,180 items="Thing | Number | Place | Left\nLamp | L-100 | A1 | 42\nChair | C-220 | B4 | 3\nDesk | D-310 | B5 | 0\nShelf | S-120 | C2 | 18" anchor=left,top,right
pages pages at=0,310 size=640,0 max=12 anchor=left,top,right value=1
]=],
	},
	{
		name = "Book a room",
		icon = "bed",
		hint = "Dates, guests and a room",
		form = true,
		text = [=[
megui form 1
form title="Book a room" size=480,261
label label at=0,0 size=480,0 text="Where do you want to sleep?" style=title anchor=left,top,right
date from at=0,37 size=234,0 text=From value=2027-05-10
date to at=246,37 size=234,0 text=To anchor=left,top,right value=2027-05-14
number adults at=0,83 size=234,0 text=Adults min=1 max=8 value=2
number children at=246,83 size=234,0 text=Children min=0 max=6 anchor=left,top,right value=0
range price_a_night at=0,127 size=480,0 text="Price a night" min=20 max=400 format="$%.0f" anchor=left,top,right value=60,160
chips chips at=0,177 size=480,0 items="Breakfast\nParking\nPool\nDogs" anchor=left,top,right value=0
button show_rooms at=0,217 size=480,44 text="Show rooms" icon=search style=accent anchor=left,top,right
]=],
	},
	{
		name = "Restaurant order",
		icon = "utensils",
		hint = "A menu and what was chosen",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Three plans",
		icon = "gem",
		hint = "What each one costs, side by side",
		form = true,
		text = [=[
megui form 1
form title="Three plans" size=760,454
label label at=0,0 size=760,0 text="Choose your plan" style=gradient font=28 align=center anchor=left,top,right
segmented segmented at=0,56 size=760,0 items="Each month\nEach year" anchor=left,top,right value=0
price free at=0,104 size=245,0 text=Free hint="$0 | for ever" items="3 projects\n1 person\nHelp by email" value=Start
price pro at=257,104 size=245,0 text=Pro hint="$20 | a month" icon="Most chosen" items="Every project\n5 people\nHelp in a day" value="Take Pro"
price team at=514,104 size=246,0 text=Team hint="$60 | a month" items="Every project\n25 people\nHelp in an hour" anchor=left,top,right value="Take Team"
faq faq at=0,330 size=760,0 items="Can I stop at any time? | Yes, and you keep it until the end of the month.\nDo I need a card for Free? | No." anchor=left,top,right value=-1
]=],
	},
	{
		name = "Sale with a countdown",
		icon = "percent",
		hint = "Runs out while people look",
		form = true,
		text = [=[
megui form 1
form title="Sale with a countdown" size=460,378
ticker free_shipping_today_ev at=0,0 size=460,0 text="Free shipping today   *   Everything 30% off   *   Only until midnight" step=60 anchor=left,top,right
effect effect at=0,42 size=460,120 anchor=left,top,right value=sunset
label label at=0,174 size=460,0 text="Winter sale" style=shimmer font=32 align=center anchor=left,top,right
countdown it_ends_in at=0,236 size=460,0 text="It ends in" anchor=left,top,right value=43200
button show_me_everything at=0,334 size=460,44 text="Show me everything" icon=shopping-cart style=accent effect=shine anchor=left,top,right
]=],
	},
	{
		name = "Ticket",
		icon = "ticket",
		hint = "A code to scan at the door",
		form = true,
		text = [=[
megui form 1
form title=Ticket size=360,453
effect effect at=0,0 size=360,100 anchor=left,top,right value=lights
label label at=0,112 size=360,0 text="Night of the synths" style=title anchor=left,top,right
label label2 at=0,149 size=360,0 text="Friday, 21:00, hall 2" style=dim anchor=left,top,right
qr qr at=0,179 size=360,190 anchor=left,top,right value=TICKET-2027-0815
badge row at=0,381 size=174,0 text=Row hint=7 style=info
badge seat at=186,381 size=174,0 text=Seat hint=12 style=info anchor=left,top,right
button send_it_to_a_friend at=0,419 size=360,34 text="Send it to a friend" icon=send anchor=left,top,right
]=],
	},
	{
		name = "Where is my parcel",
		icon = "truck",
		hint = "What happened to it, step by step",
		form = true,
		text = [=[
megui form 1
form title="Where is my parcel" size=440,341
label label at=0,0 size=440,0 text="On its way to you" style=title anchor=left,top,right
steps steps at=0,37 size=440,0 items="Packed\nSent\nAt the door" anchor=left,top,right value=1
activity activity at=0,103 size=440,0 items="In the car | It comes between 14:00 and 16:00 | 08:12\nIn your city | Sorted for the last way | 04:40\nSent | It left the warehouse | Yesterday\nPacked | 2 things in one box | Yesterday" anchor=left,top,right value=0
button ask_about_it at=0,307 size=440,34 text="Ask about it" icon=chat anchor=left,top,right
]=],
	},
}
