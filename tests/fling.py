"""Execute com python tests/fling.py após instalar o Luau do projeto."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
server = (root / "studio/Fling.server.luau").read_text(encoding="utf-8")
fixture = """
local studio = false
local Enum = {CreatorType={User="User"}}
local override
local script = {GetAttribute=function() return override end, FindFirstChild=function() return nil end}
local warn = function() end
local game = {CreatorType="Group",CreatorId=42,IsStudio=function() return studio end}
function game:GetService() return self end
local function signal()
    local event={}
    function event:Connect(fn)
        self.fire=fn
        return {Disconnect=function() if self.fire==fn then self.fire=nil end end}
    end
    return event
end
game.PlayerRemoving = signal()
local remote = {OnServerEvent=signal()}
function remote:SetAttribute(name,value) self[name]=value end
local Instance = {new=function() return remote end}
local Vector3 = {new=vector.create}
local typeof = function(v) return type(v)=="table" and "Instance" or type(v) end
local now = 0
local os = {clock=function() return now end}
local task = {spawn=function(fn,p) fn(p) end}
local function run()
""" + server + """
end
run()
assert(not remote.Parent)
game.CreatorType = "User"
run()
assert(remote.Parent == game and remote.AdminUserId == 42)
assert(remote.ContactMode==true)
local hits=0
local function player(x)
    local p={Parent=game,CharacterAdded=signal(),CharacterRemoving=signal()}
    local part={Position=vector.create(x,0,0),AssemblyMass=2,CanTouch=true,Touched=signal()}
    function part:IsA(kind) return kind=="BasePart" end
    function part:ApplyImpulse(v) hits+=1; self.impulse=v end
    local char={owner=p,ChildAdded=signal(),ChildRemoved=signal(),hum={Health=100}}
    function char:IsA(kind) return kind=="Model" end
    function char:IsDescendantOf() return true end
    function char:FindFirstChildOfClass() return self.hum end
    function char:FindFirstChild() return part end
    function char:GetChildren() return {part} end
    part.Parent,p.Character=char,char
    return p,part
end
function game:GetPlayerFromCharacter(char) return char.owner end
local a,source=player(0)
local b,body=player(4)
local c,other=player(-4)
local toggle=remote.OnServerEvent.fire
a.UserId,b.UserId,c.UserId=42,22,11
toggle(c,true)
toggle(a,b)
assert(not other.Touched.fire and not source.Touched.fire)
toggle(a,true)
local touch=assert(source.Touched.fire)
toggle(a,true)
assert(source.Touched.fire==touch)
touch(source)
touch({Parent={IsA=function() return false end}})
body.Anchored=true
touch(body)
body.Anchored=false
b.Character.hum.Sit=true
touch(body)
b.Character.hum.Sit=false
body.Position=vector.create(50,0,0)
touch(body)
assert(hits==0)
body.Position=vector.create(4,0,0)
touch(body)
touch(body)
touch(other)
assert(hits==2 and body.impulse==vector.create(900,440,0) and other.impulse==vector.create(-900,440,0))
now=1
body.Position=vector.create(0,1,0)
touch(body)
assert(hits==3 and body.impulse==vector.create(0,440,-900))
a.CharacterRemoving.fire(a.Character)
assert(not source.Touched.fire)
local fresh,newPart=player(0)
a.Character=fresh.Character
a.Character.owner=a
a.CharacterAdded.fire(a.Character)
now=2
touch(body)
assert(hits==3)
newPart.Touched.fire(body)
assert(hits==4)
toggle(a,false)
assert(not newPart.Touched.fire and not a.CharacterAdded.fire)
toggle(a,true)
game.PlayerRemoving.fire(a)
assert(not newPart.Touched.fire and not a.CharacterAdded.fire)
game.CreatorType="Group"
override=11
run()
assert(remote.AdminUserId==11)
remote.OnServerEvent.fire(a,true)
assert(not newPart.Touched.fire)
remote.OnServerEvent.fire(c,true)
assert(other.Touched.fire)
remote.OnServerEvent.fire(c,false)
studio=true
run()
remote.OnServerEvent.fire(a,true)
assert(newPart.Touched.fire)
remote.OnServerEvent.fire(a,false)
studio = false
local clones,client = 0,nil
local template = {IsA=function(_,kind) return kind=="LocalScript" end}
function template:Clone()
    clones += 1
    client = {}
    return client
end
function script:FindFirstChild(name)
    assert(name=="ShiKopoFlingClient")
    return template
end
local gui = {}
function gui:FindFirstChild(name)
    local host = client and client.Parent
    if host and host.Parent==self and host.Name==name then return host end
end
function Instance.new(kind)
    if kind=="RemoteEvent" then return remote end
    assert(kind=="ScreenGui")
    return {}
end
game.PlayerAdded=signal()
function game:GetPlayers() return {a,c} end
function c:WaitForChild(name,timeout)
    assert(name=="PlayerGui" and timeout==30)
    return gui
end
run()
assert(clones==1 and client.Enabled and client.Parent.ResetOnSpawn==false)
assert(gui:FindFirstChild("ShiKopoFlingHost")==client.Parent)
game.PlayerAdded.fire(c)
game.PlayerAdded.fire(a)
assert(clones==1)
game.PlayerAdded.fire({UserId=11,Parent=game,WaitForChild=function() return nil end})
game.PlayerAdded.fire({UserId=11,Parent=game,WaitForChild=function(self)
    self.Parent=nil
    return {}
end})
assert(clones==1)
print("PASS Fling: contact, cooldown per target, respawn, disconnect, owner, group admin, Studio, install, duplicate, timeout, departure")
"""
with tempfile.TemporaryDirectory() as temp:
    script = Path(temp) / "fling.luau"
    script.write_text(fixture, encoding="utf-8")
    subprocess.run([os.getenv("LUAU_BIN", root / ".tools/luau/luau.exe"), script], check=True)
