local nixio = require "nixio"

local section = arg[1]
local ledname = arg[2]
local reg = arg[3]

local function cmd(s)
    local p = io.popen(s .. " 2>/dev/null")
    if not p then return nil end
    local r = p:read("*a")
    p:close()
    return r and r:gsub("%s+$", "") or nil
end

local function getuci(key)
    return cmd("uci -q get mf269-leds." .. key)
end

local function valid(v)
    v = tonumber(v)
    if v and v >= 0 and v <= 255 and v == math.floor(v) then
        return v
    end
end

local bus = getuci("main.bus") or "0"
local addr = getuci("main.address") or "0x5b"

if not bus:match("^%d+$") or not addr:match("^0x[%da-fA-F]+$") then
    os.exit(1)
end

local function saved()
    return valid(getuci(section .. ".brightness")) or 128
end

local function chip_ready()
    return cmd("i2cget -y " .. bus .. " " .. addr .. " 0x10") == "0x23"
end

local function write_pwm(value)
    if getuci("main.enabled") ~= "1" then return end
    if not chip_ready() then return end

    cmd("i2cset -y " .. bus .. " " .. addr .. " " ..
        reg .. " " .. string.format("0x%02x", value))
end

local function save_pending(value)
    local path = "/tmp/mf269-leds-" .. section .. ".pending"
    local f = io.open(path .. ".tmp", "w")
    if f then
        f:write(tostring(value), "\n")
        f:close()
        os.rename(path .. ".tmp", path)
    end
end

local function read_exact(fd, count)
    local data = ""
    while #data < count do
        local part, err = fd:read(count - #data)
        if not part or #part == 0 then
            return nil, err
        end
        data = data .. part
    end
    return data
end

local fd, err = nixio.open("/dev/uleds", nixio.open_flags("rdwr"))
if not fd then
    io.stderr:write("uleds open failed: " .. tostring(err) .. "\n")
    os.exit(1)
end

local header = ledname .. string.rep("\0", 64 - #ledname)
header = header .. string.char(255, 0, 0, 0)

local written, werr = fd:write(header)
if not written or written ~= 68 then
    io.stderr:write("uleds registration failed: " .. tostring(werr) .. "\n")
    fd:close()
    os.exit(1)
end

local brightness_path = "/sys/class/leds/" .. ledname .. "/brightness"
local ready = false

for i = 1, 50 do
    local f = io.open(brightness_path, "r")
    if f then
        f:close()
        ready = true
        break
    end
    nixio.nanosleep(0, 100000000)
end

if not ready then
    io.stderr:write("LED sysfs registration timeout: " .. ledname .. "\n")
    fd:close()
    os.exit(1)
end

local initial = saved()
local bf = io.open(brightness_path, "w")
if bf then
    bf:write(tostring(initial))
    bf:close()
end

local startup_until = os.time() + 3

while true do
    local data = read_exact(fd, 4)
    if not data then break end

    local value = string.byte(data, 1)
        + string.byte(data, 2) * 256
        + string.byte(data, 3) * 65536
        + string.byte(data, 4) * 16777216

    value = valid(value)
    if value then
        write_pwm(value)

        if os.time() >= startup_until then
            save_pending(value)
        end
    end
end

fd:close()
os.exit(1)
