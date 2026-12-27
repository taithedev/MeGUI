--!nonstrict
-- A window drawn with the MeGUI designer. Open form.megui there to change it, then paste the text here.
local MeGUI = require(game:GetService("ReplicatedStorage"):WaitForChild("MeGUI"))

local form = MeGUI.form([=[
megui form 1
form title=Settings size=520,396
tabs pages at=0,0 size=520,346 items="General\nSound\nLook" anchor=left,top,right,bottom
  card start at=0,0 size=254,186 text=Start icon=power
    toggle autostart at=0,0 size=226,0 text="Start with the computer" anchor=left,top,right
    toggle updates at=0,38 size=226,0 text="Install updates" value=true anchor=left,top,right
    combo language at=0,78 size=226,0 text=Language items="English\nDeutsch\nFrançais\nEspañol" anchor=left,top,right
  card you at=266,0 size=254,186 text=You icon=user anchor=left,top,right
    input name at=0,0 size=226,0 text=Name hint="Your name" anchor=left,top,right
    date birthday at=0,70 size=226,0 text=Birthday value=2000-05-17 anchor=left,top,right
  slider volume at=0,4 size=520,0 page=1 text=Volume value=70 format="%.0f%%" anchor=left,top,right
  toggle mute at=0,58 size=520,0 page=1 text="Silent at night" value=true anchor=left,top,right
  color accent at=0,4 size=520,0 page=2 text="Accent color" anchor=left,top,right
  chips extras at=0,48 size=520,0 page=2 items="Glow\nGlass\nAnimations" value=0,2 anchor=left,top,right
button cancel at=300,362 size=104,34 text=Cancel anchor=right,bottom
button save at=416,362 size=104,34 text=Save icon=check style=accent anchor=right,bottom
]=], { toggleKey = Enum.KeyCode.M })

form:on("volume", function(value)
	print("Volume", value)
end)
form:on("cancel", function()
	form:close()
end)
form:on("save", function()
	print("Saved", form:values())
	form.window:notify({ title = "Saved", text = `Hello {form:get("name")}`, level = "success" })
end)
