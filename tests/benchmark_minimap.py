"""Mede o trabalho da atualização do minimapa no mock Luau, sem renderizador."""
import argparse
import subprocess
import tempfile
from pathlib import Path
from test_hub import ROOT, generate

SCENE = """
local r=setup()
local m=r.Modules.MinimapCore
for i=1,300 do
    local x,z=((i-1)%20-10)*6,(math.floor((i-1)/20)-7)*6
    local p=Instance.new("Part",workspace)
    p.Name,p.Size,p.Anchored="Wall",Vector3.new(5,6,1),true
    p.Position,p.CFrame=Vector3.new(x,3,z),CFrame.new(x,3,z)
    table.insert(MockRoblox.SpatialParts,p)
end
for i=1,40 do
    MockRoblox.createMockPlayer("Player"..i,300+i,nil,nil,Vector3.new(i-20,3,-10-i))
end
m:SetSize(200)
m:SetZoom(100)
m:SetTerrain(true)
m:SetEnabled(true)
MockRoblox.advance(2)
local content=r.Gui.ShiKopoMinimap:GetChildren()[1]
local layer=content:FindFirstChild("Terrain")
local walls={}
for _,node in ipairs((layer or content):GetChildren()) do
    if node:IsA("Frame") and node.Visible and (node.Name=="Wall" or node.ZIndex==1) then
        table.insert(walls,node)
    end
end
assert(#walls==300,#walls)
local refresh=r.Jobs.Minimap.Callback
local samples={}
-- Relógio de jogo fixo para isolar desenho, sem incluir descoberta espacial.
for pass=1,7 do
    local elapsed=0
    for i=1,100 do
        workspace.CurrentCamera.CFrame=CFrame.Angles(0,i*0.02,0)
        local t=wallClock()
        refresh(0.05)
        elapsed+=wallClock()-t
    end
    samples[pass]=elapsed*10
end
table.sort(samples)
local writes=0
for _,node in ipairs(walls) do
    node.Changed:Connect(function() writes+=1 end)
end
local calls=r.Stats.Minimap.Calls
local scans=MockRoblox.Counters.SpatialQueries
for i=1,200 do
    workspace.CurrentCamera.CFrame=CFrame.Angles(0,i*0.02,0)
    MockRoblox.advance(0.05)
end
assert(#r.Errors==0 and #MockRoblox.AsyncErrors==0)
print(string.format("%s | walls=%d players=40 ticks=%d queries=%d wall_changes=%d median_refresh_ms=%.4f",
    r.Version,#walls,r.Stats.Minimap.Calls-calls,MockRoblox.Counters.SpatialQueries-scans,writes,samples[4]))
"""

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources",type=Path,nargs="*",default=[ROOT/"ShiKopo.lua"])
    parser.add_argument("--luau",type=Path,default=ROOT/".tools/luau/luau.exe")
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        script=Path(folder)/"bench.luau"
        for source in args.sources:
            boot=generate(source).split("local bundledSource=",1)[0]
            script.write_text("local wallClock=os.clock\n"+boot+SCENE,encoding="utf8")
            subprocess.run([args.luau,script],check=True,timeout=60)

if __name__=="__main__":
    main()
