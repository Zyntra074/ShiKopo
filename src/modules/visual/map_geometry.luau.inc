-- Minimap: XZ em studs, Y para cima. A frente da câmera aponta para o topo.
local MinimapCore = (function()
    local map = {MinSize=100,MaxSize=300,MinZoom=50,MaxZoom=500}
    local enabled,terrain,locked,round = false,false,false,true
    local size,zoom,reach = 150,250,500
    local container,canvas,corner,pointer,layer
    local abs,min,max,sqrt = math.abs,math.min,math.max,math.sqrt
    local centered = Vector2.new(0.5,0.5)
    local white = Color3.fromRGB(253,253,255)
    local ink = Color3.fromRGB(16,18,27)
    local elevation = {6,14,28}
    local colors = {
        Lower=Color3.fromRGB(49,53,66), Floor=Color3.fromRGB(69,74,90),
        Raised=Color3.fromRGB(93,98,118), Ramp=Color3.fromRGB(115,122,141),
        Wall=Color3.fromRGB(151,157,177), Object=Color3.fromRGB(122,128,148),
    }
    local function valid(v)
        return v and abs(v.X)<1e8 and abs(v.Y)<1e8 and abs(v.Z)<1e8
    end
    local function ground(y,hum,root)
        local hip = hum.HipHeight or 0
        if hum.RigType==Enum.HumanoidRigType.R6 or hip<=0 then
            local leg = root.Parent:FindFirstChild("Left Leg")
            hip = hip + (leg and leg.Size.Y or 2)
        end
        return y-hip-root.Size.Y*0.5
    end
    local function level(delta)
        local h = abs(delta)
        local n = h>=elevation[3] and 3 or h>=elevation[2] and 2 or h>=elevation[1] and 1 or 0
        return delta<0 and -n or n
    end

    -- Retângulo orientado pelo eixo dominante da projeção. Inclui a espessura
    -- projetada em rampas e peças erguidas sobre o eixo local X ou Z.
    local function bounds(d,cf,s)
        local p = cf.Position
        if not valid(p) or not valid(s) or min(s.X,s.Y,s.Z)<=0 then return false end
        local a,b,c = cf.RightVector,cf.UpVector,cf.LookVector
        local ax,ay,az = a.X*s.X,a.Y*s.X,a.Z*s.X
        local bx,by,bz = b.X*s.Y,b.Y*s.Y,b.Z*s.Y
        local cx,cy,cz = c.X*s.Z,c.Y*s.Z,c.Z*s.Z
        local l,m,n = ax*ax+az*az,bx*bx+bz*bz,cx*cx+cz*cz
        local x,z = ax,az
        if m>l and m>=n then x,z=bx,bz elseif n>l then x,z=cx,cz end
        local len = sqrt(max(l,m,n))
        if not (len>0 and len<1e8) then return false end
        x,z = x/len,z/len
        local u = (abs(ax*x+az*z)+abs(bx*x+bz*z)+abs(cx*x+cz*z))*0.5
        local v = (abs(az*x-ax*z)+abs(bz*x-bx*z)+abs(cz*x-cx*z))*0.5
        local h = (abs(ay)+abs(by)+abs(cy))*0.5
        if not (h>0 and u>0 and v>0) then return false end
        d.cf,d.size,d.x,d.z,d.u,d.v = cf,s,p.X,p.Z,u,v
        d.low,d.high,d.angle = p.Y-h,p.Y+h,math.deg(math.atan2(z,x))
        d.ax,d.az = x,z
        d.slope = (abs(b.Y)>0.15 and abs(b.Y)<0.995 and s.Y<min(s.X,s.Z))
            or d.part:IsA("WedgePart")
        return true
    end
    local function classify(d,feet)
        local top,bottom = d.high-feet,d.low-feet
        if top < -12 or bottom > 5.5 then return end
        local narrow = min(d.u,d.v)
        local wide = max(d.u,d.v)
        if wide<0.5 then return end
        if d.slope and narrow>=0.6 then return "Ramp",4 end
        if top<=1 or (top-bottom<=2 and narrow>=1.5) then
            if top>3 or narrow<0.4 then return end
            if top < -2 then return "Lower",1 end
            if top > 1 then return "Raised",3 end
            return "Floor",2
        end
        if bottom>3 then return end
        if top>=3 and wide>=1.5 then return "Wall",6 end
        return "Object",5
    end

    -- Distância ao ponto mais próximo da peça, não ao centro. No modo
    -- quadrado os quatro eixos separadores incluem cantos e paredes oblíquas.
    local function distance2(d,dx,dz)
        local a = max(0,abs(dx*d.ax+dz*d.az)-d.u)
        local b = max(0,abs(dz*d.ax-dx*d.az)-d.v)
        return a*a+b*b
    end
    local function intersects(d,dx,dz,cos,sin)
        local limit = round and min(zoom,reach) or reach
        if distance2(d,dx,dz)>limit*limit then return false end
        if round then return true end
        local x,y = dx*cos-dz*sin,dx*sin+dz*cos
        local u,v = abs(d.ax*cos-d.az*sin),abs(d.ax*sin+d.az*cos)
        local span = zoom*(u+v)
        return abs(x)<=zoom+d.u*u+d.v*v and abs(y)<=zoom+d.u*v+d.v*u
            and abs(dx*d.ax+dz*d.az)<=d.u+span and abs(dz*d.ax-dx*d.az)<=d.v+span
    end
