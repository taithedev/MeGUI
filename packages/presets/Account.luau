-- Made by tools/presets.mjs
return {
	{
		name = "Sign in with a picture",
		icon = "log-in",
		hint = "A picture on top, then name and password",
		form = true,
		text = [=[
megui form 1
form title="Sign in with a picture" size=360,411
effect effect at=0,0 size=360,110 anchor=left,top,right value=aurora
label label at=0,122 size=360,0 text="Welcome back" style=title anchor=left,top,right
label label2 at=0,159 size=360,0 text="Sign in to go on where you stopped." style=dim anchor=left,top,right
input email at=0,189 size=360,0 text=Email hint="you@example.com" anchor=left,top,right
input password at=0,255 size=360,0 text=Password style=password anchor=left,top,right
checkbox keep_me_signed_in at=0,321 size=208,0 text="Keep me signed in" value=true
button forgot_it at=220,321 size=140,34 text="Forgot it?" style=ghost anchor=left,top,right
button sign_in at=0,367 size=360,44 text="Sign in" icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Create an account",
		icon = "user-plus",
		hint = "Name, email, password and the terms",
		form = true,
		text = [=[
megui form 1
form title="Create an account" size=380,369
label label at=0,0 size=380,0 text="Create your account" style=title anchor=left,top,right
label label2 at=0,37 size=380,0 text="It takes a minute." style=dim anchor=left,top,right
input first_name at=0,67 size=184,0 text="First name" hint=Ada
input last_name at=196,67 size=184,0 text="Last name" hint=Lovelace anchor=left,top,right
input email at=0,133 size=380,0 text=Email hint="you@example.com" anchor=left,top,right
password password at=0,199 size=380,0 text=Password hint="10 characters or more" anchor=left,top,right
checkbox i_accept_the_terms at=0,285 size=380,0 text="I accept the terms" anchor=left,top,right
button create_account at=0,325 size=380,44 text="Create account" icon=user-plus style=accent anchor=left,top,right
]=],
	},
	{
		name = "Forgot password",
		icon = "key",
		hint = "Sends a link to an email address",
		form = true,
		text = [=[
megui form 1
form title="Forgot password" size=340,301
icon key at=0,0 size=340,48 icon=key style=accent anchor=left,top,right
label label at=0,60 size=340,0 text="Forgot your password?" style=title anchor=left,top,right
label label2 at=0,97 size=340,0 text="Tell us your email. You get a link to choose a new one." style=dim anchor=left,top,right
input email at=0,145 size=340,0 text=Email hint="you@example.com" anchor=left,top,right
button send_the_link at=0,211 size=340,44 text="Send the link" icon=send style=accent anchor=left,top,right
button back_to_sign_in at=0,267 size=340,34 text="Back to sign in" icon=arrow-left style=ghost anchor=left,top,right
]=],
	},
	{
		name = "New password",
		icon = "lock",
		hint = "Two password fields with the rules",
		form = true,
		text = [=[
megui form 1
form title="New password" size=360,411
label label at=0,0 size=360,0 text="Choose a new password" style=title anchor=left,top,right
password new_password at=0,37 size=360,0 text="New password" hint="10 characters or more" anchor=left,top,right
input once_more at=0,123 size=360,0 text="Once more" style=password anchor=left,top,right
card it_needs at=0,189 size=360,166 text="It needs" icon=shield anchor=left,top,right
  checkbox at_least_12_characters at=0,0 size=332,0 text="At least 12 characters" anchor=left,top,right value=true
  checkbox a_number at=0,40 size=332,0 text="A number" anchor=left,top,right value=true
  checkbox a_capital_letter at=0,80 size=332,0 text="A capital letter" anchor=left,top,right
button save_password at=0,367 size=360,44 text="Save password" icon=check style=accent anchor=left,top,right
]=],
	},
	{
		name = "Two-step code",
		icon = "shield",
		hint = "Six digits from a phone",
		form = true,
		text = [=[
megui form 1
form title="Two-step code" size=340,317
icon smartphone at=0,0 size=340,48 icon=smartphone style=accent anchor=left,top,right
label label at=0,60 size=340,0 text="Check your phone" style=title anchor=left,top,right
label label2 at=0,97 size=340,0 text="Enter the 6 digits from your app." style=dim anchor=left,top,right
pin pin at=0,127 size=340,0 max=6 anchor=left,top,right
checkbox trust_this_computer_fo at=0,187 size=340,0 text="Trust this computer for 30 days" anchor=left,top,right
button continue at=0,227 size=340,44 text=Continue icon=arrow-right style=accent anchor=left,top,right
button use_a_backup_code at=0,283 size=340,34 text="Use a backup code" style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Choose a profile",
		icon = "users",
		hint = "Who uses the program right now",
		form = true,
		text = [=[
megui form 1
form title="Choose a profile" size=380,260
label label at=0,0 size=380,0 text="Who is it?" style=title anchor=left,top,right
avatar ada at=0,37 size=380,0 text=Ada hint="Last here today" style=online anchor=left,top,right
avatar linus at=0,93 size=380,0 text=Linus hint="Last here yesterday" style=away anchor=left,top,right
avatar grace at=0,149 size=380,0 text=Grace hint="Last here in May" anchor=left,top,right
separator separator at=0,205 size=380,0 anchor=left,top,right
button add_somebody at=0,226 size=184,34 text="Add somebody" icon=user-plus
button continue at=196,226 size=184,34 text=Continue icon=arrow-right style=accent anchor=left,top,right
]=],
	},
	{
		name = "Edit profile",
		icon = "user",
		hint = "Picture, name, about and links",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Security",
		icon = "shield",
		hint = "Password, two steps and devices",
		form = true,
		text = [=[
megui form 1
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
]=],
	},
	{
		name = "Invite people",
		icon = "mail",
		hint = "Email addresses and what they may do",
		form = true,
		text = [=[
megui form 1
form title="Invite people" size=440,366
label label at=0,0 size=440,0 text="Invite your team" style=title anchor=left,top,right
input email at=0,37 size=440,0 text=Email hint="name@example.com" anchor=left,top,right
combo they_can at=0,103 size=440,0 text="They can" items="Look\nEdit\nEverything" anchor=left,top,right value=1
button send_the_invitation at=0,149 size=440,34 text="Send the invitation" icon=send style=accent anchor=left,top,right
separator separator at=0,195 size=440,0 anchor=left,top,right
label label2 at=0,216 size=440,0 text="Waiting for an answer" style=dim anchor=left,top,right
table table at=0,246 size=440,120 items="Email | Role\nlinus@example.com | Edit\ngrace@example.com | Look" anchor=left,top,right
]=],
	},
	{
		name = "Delete account",
		icon = "trash",
		hint = "Asks twice before something is gone",
		form = true,
		text = [=[
megui form 1
form title="Delete account" size=400,286
alert this_cannot_be_undone at=0,0 size=400,0 text="This cannot be undone" hint="Your projects, files and messages will be deleted." style=error anchor=left,top,right
input type_delete_to_go_on at=0,72 size=400,0 text="Type DELETE to go on" hint=DELETE anchor=left,top,right
input password at=0,138 size=400,0 text=Password style=password anchor=left,top,right
hold hold_to_delete_it at=0,204 size=400,0 text="Hold to delete it" icon=trash style=danger anchor=left,top,right
button keep_my_account at=0,252 size=400,34 text="Keep my account" anchor=left,top,right
]=],
	},
	{
		name = "Enter the PIN",
		icon = "lock",
		hint = "Four hidden digits, as on a phone",
		form = true,
		text = [=[
megui form 1
form title="Enter the PIN" size=320,224
icon lock at=0,0 size=320,48 icon=lock style=accent anchor=left,top,right
label label at=0,60 size=320,0 text="Hello, Ada" style=gradient font=24 align=center anchor=left,top,right
pin your_pin at=0,110 size=320,0 text="Your PIN" max=4 style=hidden anchor=left,top,right
button forgot_it at=0,190 size=320,34 text="Forgot it?" style=ghost anchor=left,top,right
]=],
	},
	{
		name = "Sign in with a phone",
		icon = "smartphone",
		hint = "A code to scan, or a name and a password",
		form = true,
		text = [=[
megui form 1
form title="Sign in with a phone" size=560,276
card scan_it at=0,0 size=219,276 text="Scan it" icon=smartphone
  qr qr at=0,0 size=191,170 anchor=left,top,right value="https://example.com/sign-in"
  label label at=0,182 size=191,0 text="With the camera of your phone." style=dim anchor=left,top,right
card or_type_it at=231,0 size=329,276 text="Or type it" icon=keyboard anchor=left,top,right
  input email at=0,0 size=301,0 text=Email hint="you@example.com" anchor=left,top,right
  input password at=0,66 size=301,0 text=Password style=password anchor=left,top,right
  checkbox keep_me_signed_in at=0,132 size=301,0 text="Keep me signed in" anchor=left,top,right value=true
  button sign_in at=0,172 size=301,34 text="Sign in" icon=log-in style=accent anchor=left,top,right
]=],
	},
}
