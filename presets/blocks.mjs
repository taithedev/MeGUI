// Parts to put into a form of your own. The same words as in forms.mjs.
export default ({ block, title, dim, label, fancy, rich, icon, badge, line, alert, person, steps, crumbs, pages, keys, skeleton, empty, picture, button, big, toggle, check, tile, radio, combo, chips, stars, input, search, area, number, slider, range, knob, date, color, progress, gauge, spinner, stat, list, table, chart, donut, card, tabs, row, split, bubble, ticker, activity, faq, price, countdown, qr, segmented, hold, pin, newpass, time, calendar, joystick, slots, equalizer, health, radar, bars }) => {
    // ---- buttons and bars
    block("Buttons", "Save and cancel", "check", "Two buttons at the end of a form", 320, {}, row(button("Cancel"), button("Save", "check", "accent")));
    block("Buttons", "Yes, no, cancel", "help", "Three answers to a question", 380, {}, row(button("Cancel", "", "ghost"), button("No"), button("Yes", "check", "accent")));
    block("Buttons", "Delete with a warning", "trash", "Says what happens before it does", 380, {}, alert("Delete 3 files?", "You cannot get them back.", "error"), row(button("Keep them"), button("Delete", "trash", "danger")));
    block("Buttons", "Icon toolbar", "wrench", "Six small buttons in a row", 340, {}, row(...["file-plus", "folder", "save", "copy", "clipboard", "trash"].map((i) => button("", i, "ghost"))));
    block("Buttons", "Player buttons", "play", "Back, play and next", 260, {}, row(button("", "skip-back", "glass"), button("", "play", "accent"), button("", "skip-forward", "glass")));
    block("Buttons", "Back and next", "arrow-right", "For pages that follow each other", 340, {}, row(button("Back", "arrow-left"), button("Next", "arrow-right", "accent")));
    block("Buttons", "Shining call", "sparkles", "One large button that wants to be clicked", 280, {}, big("Get started", "arrow-right").with({ effect: "shine", radius: 22 }), dim("Free for 14 days."));
    block("Buttons", "Search bar", "search", "A search with a filter and a button", 520, {}, split([4, 2, 1], search("What are you looking for?"), combo("", ["Everything", "Files", "People"], 0), button("Go", "", "accent")));

    // ---- inputs
    block("Inputs", "Name and email", "user", "The two things every form asks for", 400, {}, row(input("Name", "Your name"), input("Email", "you@example.com")));
    block("Inputs", "Address", "map-pin", "Street, code and city", 400, {}, input("Street", "Street and number"), split([1, 2], input("Code", "10115"), input("City", "Berlin")), combo("Country", ["Germany", "France", "Japan", "USA"], 0));
    block("Inputs", "Password with strength", "lock", "Shows how good it is", 320, {}, newpass("Password", "At least 12 characters"));
    block("Inputs", "Date range", "calendar", "From one day to another", 420, {}, row(date("From", "2027-01-10"), date("To", "2027-01-17")));
    block("Inputs", "Price filter", "filter", "A range and a few choices", 320, {}, range("Price", "20,80", 0, 200, "$%.0f"), chips(["New", "Used", "On sale"], "0"), stars("At least", 3));
    block("Inputs", "Rating with words", "star", "Stars and room for a reason", 340, {}, stars("How was it?", 4), area(80), button("Send", "send", "accent"));
    block("Inputs", "Tag chooser", "tag", "Small switches that wrap", 340, {}, label("What do you like?"), chips(["Music", "Games", "Books", "Travel", "Food", "Sport", "Film"], "0,2"));
    block("Inputs", "Color pair", "palette", "Two colors that belong together", 300, {}, color("From", "#4C8DFF"), color("To", "#A855F7"));
    block("Inputs", "Quantity", "hash", "How many, and what that costs", 280, {}, number("How many", 1, 1, 99), badge("Costs", "$49.00", "info"));
    block("Inputs", "Upload area", "upload", "Where files are dropped", 360, {}, card("Files", "upload", empty("cloud-up", "Drop files here", "PNG, JPG or PDF, up to 20 MB", 120), button("Choose files", "folder", "accent")));
    block("Inputs", "Newsletter", "mail", "An email and one button", 380, {}, title("Stay up to date"), dim("One mail a month. Leave at any time."), split([3, 1], input("", "you@example.com"), button("Join", "", "accent")));
    block("Inputs", "Yes or no question", "help", "One question with two answers", 340, {}, label("Do you want to hear from us?"), radio(["Yes, gladly", "No, thank you"], 0));

    // ---- switches
    block("Switches", "Quick settings", "sliders", "Four tiles, as on a phone", 420, {}, row(tile("Wi-Fi", "Home", "wifi", true), tile("Bluetooth", "Off", "bluetooth")), row(tile("Quiet", "Until 7:00", "moon", true), tile("Plane mode", "Off", "plane")));
    block("Switches", "Switch list", "toggle-on", "Four settings below each other", 320, {}, toggle("Notifications", true), toggle("Sounds", true), toggle("Updates"), toggle("Dark mode", true));
    block("Switches", "Volume group", "volume", "Three sliders in a card", 320, {}, card("Sound", "volume", slider("Everything", 80, 0, 100, "%.0f%%"), slider("Music", 50, 0, 100, "%.0f%%"), slider("Effects", 70, 0, 100, "%.0f%%")));
    block("Switches", "Synth knobs", "disc", "Four knobs in a row", 440, {}, card("Filter", "wave-sine", row(knob("Cutoff", 64), knob("Peak", 20), knob("Attack", 8), knob("Release", 45))));
    block("Switches", "Permissions", "shield", "What an app may do", 340, {}, card("It may use", "shield", toggle("Camera"), toggle("Microphone", true), toggle("Place"), toggle("Contacts")));
    block("Switches", "Choose a size", "maximize", "Small, medium or large", 300, {}, label("Size"), chips(["S", "M", "L", "XL"], "1"));

    // ---- cards
    block("Cards", "Profile card", "user-circle", "A person with two buttons", 320, {}, card("Profile", "user", person("Ada Lovelace", "Mathematician", "online"), rich("Wrote the **first program**."), row(button("Message", "send"), button("Follow", "heart", "accent"))));
    block("Cards", "Product card", "bag", "A picture, a price, a button", 260, {}, card("Desk lamp", "lamp-desk", picture("lights", 110), stars("124", 4), badge("Price", "$49", "success"), button("Into the cart", "shopping-cart", "accent")));
    block("Cards", "Price card", "gem", "One plan with what is in it", 260, {}, price("Pro", "$20 | a month", ["Everything in Free", "5 people at once", "Extra icons and sounds"], "Take Pro", "Most chosen"));
    block("Cards", "Article card", "newspaper", "A picture, a headline, a few lines", 340, {}, card("News", "newspaper", picture("mesh", 110), title("Glass that flows"), dim("How two drops become one, in twelve lines."), button("Read", "book-open", "ghost")));
    block("Cards", "Song card", "music", "What plays right now", 340, {}, card("Now playing", "music", split([1, 2], picture("orbs", 70), person("Northern Lights", "The Demo Band")), slider("Position", 35, 0, 100, "%.0f%%")));
    block("Cards", "Weather card", "cloud-sun", "Degrees and the sky", 260, {}, card("Berlin", "cloud-sun", fancy("21°", "gradient", 38), badge("Rain", "20%", "info"), badge("Wind", "12 km/h", "info")));
    block("Cards", "Event card", "calendar", "A date and who comes", 320, {}, card("Friday, 19:00", "calendar", title("Summer party"), dim("In the garden behind the house."), row(button("No"), button("I come", "check", "accent"))));
    block("Cards", "Task card", "check-square", "One task with its steps", 320, {}, card("New website", "check-square", progress("2 of 3", 66), check("Text", true), check("Pictures", true), check("Publish")));
    block("Cards", "File card", "file", "A file and what to do with it", 320, {}, card("Report.pdf", "file-text", badge("Size", "2.4 MB", "info"), badge("Changed", "Today", "info"), row(button("Open", "folder"), button("Share", "share", "accent"))));
    block("Cards", "Quote", "quote-open", "Words somebody said", 380, {}, card("", "quote-open", rich("*It looks finished without any work.*"), person("Grace Hopper", "Captain")));

    // ---- numbers
    block("Data", "Three numbers", "trending-up", "Three big numbers in a row", 560, {}, row(stat("Visitors", "24,310", "+12%"), stat("Sales", "$8,120", "+4%"), stat("Errors", "17", "+3", "error")));
    block("Data", "Chart card", "chart", "A chart with a choice of days", 460, {}, card("Visitors", "chart", chart([12, 19, 15, 27, 24, 33, 29], "area", 160, "Visitors"), chips(["Day", "Week", "Month"], "1")));
    block("Data", "Donut card", "pie-chart", "Parts of a whole", 340, {}, card("Where it goes", "pie-chart", donut(["Home = 45", "Food = 30", "Fun = 25"], 170)));
    block("Data", "Two charts", "chart-line", "Bars next to a line", 620, {}, row(card("Sold", "chart", chart([4, 7, 5, 9, 12], "bars", 140, "Sold")), card("Earned", "trending-up", chart([40, 62, 58, 88, 120], "line", 140, "Earned"))));
    block("Data", "Table with search", "table", "Rows, a search and pages", 520, {}, search("Find a row"), table(["Name | City | Since", "Ada | London | 2019", "Grace | New York | 2020", "Linus | Helsinki | 2022"], 160), pages(9, 1));
    block("Data", "Goals", "target", "Three bars that fill up", 320, {}, card("Goals", "target", progress("Steps", 82), progress("Water", 50), progress("Sleep", 91)));
    block("Data", "Three gauges", "gauge", "Round displays for a system", 440, {}, row(gauge("Processor", 38), gauge("Memory", 71), gauge("Disk", 55)));
    block("Data", "Status badges", "tag", "What runs and what does not", 300, {}, badge("Website", "Works", "success"), badge("Mail", "Slow", "warning"), badge("Backup", "Failed", "error"));

    // ---- messages
    block("Messages", "Four messages", "info", "Info, success, warning and error", 400, {}, alert("Good to know", "A new version is ready.", "info"), alert("Saved", "Everything is in the cloud.", "success"), alert("Almost full", "Only 2 GB are left.", "warning"), alert("No connection", "Look at your network.", "error"));
    block("Messages", "Cookie question", "cookie", "Asks before it stores something", 420, {}, card("Cookies", "cookie", rich("We only store what is needed. You decide about the rest."), row(button("Only what is needed"), button("Allow all", "check", "accent"))));
    block("Messages", "Nothing here", "inbox", "For empty pages and lists", 320, {}, empty("inbox", "Nothing here yet", "What you add shows up here.", 160), button("Add something", "plus", "accent"));
    block("Messages", "No connection", "wifi-off", "And a button to try again", 320, {}, empty("wifi-off", "You are offline", "Your work is safe on this computer.", 150), button("Try again", "refresh"));
    block("Messages", "Loading", "hourglass", "Keeps the place of what comes", 340, {}, skeleton("round", 44), skeleton("text", 60), skeleton("block", 100));
    block("Messages", "Please wait", "refresh", "A bar and what happens right now", 340, {}, title("Getting things ready"), progress("Reading files", 45), dim("This takes about a minute."));
    block("Messages", "It worked", "check-circle", "After something is done", 320, {}, icon("check-circle", 64), fancy("All done", "gradient", 26), button("Continue", "arrow-right", "accent"));
    block("Messages", "Countdown", "hourglass", "Runs down to a moment, in days, hours, minutes and seconds", 380, {}, countdown(1066500, "It starts in"));

    // ---- ways around
    block("Navigation", "Path and title", "chevron-right", "Where somebody is", 420, {}, crumbs("Home", "Projects", "MeGUI"), title("MeGUI"), dim("Changed 5 minutes ago"));
    block("Navigation", "Menu list", "menu", "Pages below each other", 220, {}, list(["Overview", "Projects", "People", "Settings"], "chevron-right", 160));
    block("Navigation", "Icon menu", "home", "Buttons with a picture", 200, {}, button("Home", "home", "accent"), button("Search", "search", "ghost"), button("Messages", "chat", "ghost"), button("Settings", "settings", "ghost"));
    block("Navigation", "Three tabs", "folder", "A frame for three pages", 440, {}, tabs({ Overview: [rich("Put the **most important** things here.")], Details: [table(["Name | Value", "Size | 12 MB"], 90)], More: [toggle("Something else")] }));
    block("Navigation", "Steps with buttons", "list-check", "Where somebody is in a process", 440, {}, steps(["Cart", "Address", "Pay", "Done"], 1), row(button("Back", "arrow-left"), button("Next", "arrow-right", "accent")));
    block("Navigation", "Keyboard help", "keyboard", "Which keys do what", 300, {}, card("Keys", "keyboard", keys("Ctrl+K", "Find anything"), keys("Ctrl+S", "Save"), keys("Ctrl+Z", "Undo")));
    block("Navigation", "Page numbers", "layers", "Through a long list", 340, {}, pages(24, 3));

    // ---- pictures
    block("Pictures", "Hero", "image", "A moving picture, large words and a button", 560, {}, picture("aurora", 180), fancy("Make something great", "gradient", 32), dim("A window that looks finished from the start."), row(button("See how", "play"), button("Start", "arrow-right", "accent")));
    block("Pictures", "Space banner", "planet", "A galaxy with words below", 480, {}, picture("galaxy", 150), fancy("Out there", "shimmer", 28));
    block("Pictures", "Picture row", "gallery", "Three moving pictures", 480, {}, row(picture("ocean", 110), picture("sunset", 110), picture("mountains", 110)));
    block("Pictures", "Logo and name", "sparkles", "For the top of a window", 300, {}, icon("sparkles", 56), fancy("Your app", "gradient", 26));
    block("Pictures", "Team", "users", "Four people with what they do", 460, {}, row(person("Ada", "Idea", "online"), person("Linus", "Code", "online")), row(person("Grace", "Design", "away"), person("Alan", "Tests", "busy")));
    block("Pictures", "Questions and answers", "help", "Click a question to see its answer", 440, {}, title("Questions"), faq(["Is it free? | Yes, for as long as you like.", "Can I use it at work? | Yes, you can.", "Where are my files? | On your computer."]));

    // ---- with the controls of 1.13
    block("Buttons", "Segments", "sliders", "One of three, side by side", 320, {}, segmented(["Day", "Week", "Month"], 1));
    block("Buttons", "Hold to delete", "trash", "Nobody presses it by accident", 300, {}, hold("Hold to delete", "trash"), dim("Keep it pressed until the bar is full."));
    block("Inputs", "Code from a phone", "shield", "Six boxes for six digits", 340, {}, pin("The code we sent you", 6), button("Send it again", "refresh", "ghost"));
    block("Inputs", "Opening hours", "clock", "From when to when", 380, {}, row(time("Opens", "09:00"), time("Closes", "18:00")), chips(["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"], "0,1,2,3,4"));
    block("Inputs", "Month", "calendar", "A whole month to click in", 290, {}, calendar("2027-01-15"));
    block("Inputs", "Six bands", "sliders", "An equalizer", 380, {}, equalizer(["60", "150", "400", "1k", "2.4k", "15k"], "4,2,-1,1,3,5"));
    block("Cards", "Code to scan", "smartphone", "Opens a page on a phone", 240, {}, card("Scan me", "smartphone", qr("https://example.com", 170)));
    block("Cards", "Two plans", "tag", "Prices next to each other", 520, {}, row(price("Free", "$0 | for ever", ["One project", "Help by email"], "Start"), price("Pro", "$20 | a month", ["Every project", "Help in a day"], "Take Pro", "Best")));
    block("Data", "Health and energy", "heart", "Bars for a game", 300, {}, health("Health", 72, 100, "heart"), health("Energy", 45, 100, "zap", "energy"), health("Lives", 3, 5, "star", "parts"));
    block("Data", "What it is good at", "target", "Five numbers in one shape", 320, {}, radar(["Speed = 70", "Power = 88", "Range = 64", "Price = 40", "Looks = 90"]));
    block("Data", "Moving sound bars", "activity", "They follow what plays", 320, {}, bars("mirror", 90));
    block("Data", "Hotbar", "backpack", "Eight places for a game", 480, {}, slots(["sword", "shield", "heart = 5", "key", "", "", "", ""], 8));
    block("Messages", "Two chat bubbles", "chat", "A question and an answer", 360, {}, bubble("Are you coming?", "Ada | 10:24"), bubble("In five minutes.", "", "mine"));
    block("Messages", "Running news", "newspaper", "Words that move through a line", 480, {}, ticker("New today   *   Free shipping   *   Open until ten"));
    block("Messages", "Latest events", "history", "A list with times", 380, {}, activity(["Saved | 3 files | now", "Ada joined | From London | 5 min", "Started | Version 1.13 | 1 h"]).as("happened"));
    block("Navigation", "Stick for touch", "gamepad", "Moves something with a finger", 170, {}, joystick("Move", 170));
};
