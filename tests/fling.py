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
    return {Connect=function(self,fn) self.fire=fn end}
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
local hits = 0
local function player(x)
    local part = {Position=vector.create(x,0,0),AssemblyMass=2,IsA=function() return true end}
    function part:ApplyImpulse(v)
        hits += 1
        self.impulse = v
    end
    local char = {
        IsDescendantOf=function() return true end,
        FindFirstChildOfClass=function() return {Health=100} end,
        FindFirstChild=function() return part end
    }
    return {Character=char,Parent=game,IsA=function() return true end},part
end
local a = player(0)
local b,body = player(5)
local c = player(10)
local launch = remote.OnServerEvent.fire
a.UserId = 42
c.UserId = 11
launch(c,b)
assert(hits == 0)
launch(a,a)
launch(a,"bad")
body.Anchored = true
launch(a,b)
body.Anchored = false
assert(hits == 0)
launch(a,b)
assert(hits == 1 and body.impulse == vector.create(90,170,0))
launch(a,c)
launch(c,b)
assert(hits == 1)
now = 2
body.Position = vector.create(0,1,0)
launch(a,b)
assert(hits == 2 and body.impulse == vector.create(0,170,-90))
game.CreatorType = "Group"
override = 11
run()
assert(remote.AdminUserId == 11)
remote.OnServerEvent.fire(a,b)
assert(hits == 2)
remote.OnServerEvent.fire(c,b)
assert(hits == 3)
studio = true
run()
remote.OnServerEvent.fire(a,b)
assert(hits == 4)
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
print("PASS Fling: owner, group admin, Studio, install, duplicate, timeout, departure")
"""
with tempfile.TemporaryDirectory() as temp:
    script = Path(temp) / "fling.luau"
    script.write_text(fixture, encoding="utf-8")
    subprocess.run([os.getenv("LUAU_BIN", root / ".tools/luau/luau.exe"), script], check=True)
