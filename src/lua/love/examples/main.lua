local zero = require("zero")

local w, h = 320, 200
local fb
local running = true

function love.load()
    fb = zero.zero_open("Zero demo", w, h, 3, 2)
    for y = 0, h - 1 do
        for x = 0, w - 1 do
            local i = (y * w + x) * 3
            fb.data[i + 1] = math.floor(x * 255 / (w - 1))
            fb.data[i + 2] = math.floor(y * 255 / (h - 1))
            fb.data[i + 3] = 64
        end
    end
    zero.zero_events(function(eventType, p1, p2)
        if eventType == zero.KEY_DOWN or eventType == zero.MOUSE_UP then
            running = false
        end
    end)
end

function love.update(dt)
    if not running then
        love.event.quit()
    end
end

function love.draw()
    if running then
        zero.zero_update(fb)
    end
end

function love.quit()
    zero.zero_close()
end
