-- ZERO LÖVE (Lua) backend - single file, requires LÖVE 11+.

local zero = {}

zero.RESIZE = 1
zero.KEY_DOWN = 2
zero.KEY_UP = 3
zero.MOUSE_DOWN = 4
zero.MOUSE_UP = 5
zero.MOUSE_MOVE = 6
zero.MOUSE_ENTER = 7
zero.MOUSE_LEAVE = 8

zero.SHIFT = 1
zero.CONTROL = 2
zero.ALT = 4
zero.SUPER = 8

zero.MOUSE_LEFT = 0
zero.MOUSE_RIGHT = 1
zero.MOUSE_MIDDLE = 2

local state = {
    width = 1,
    height = 1,
    depth = 3,
    scale = 1,
    palette = nil,
    handler = nil,
    imageData = nil,
    image = nil,
    saved = {},
    callbacksInstalled = false,
}

local function modifiers()
    local mods = 0
    if love.keyboard.isDown("lshift", "rshift") then mods = mods + zero.SHIFT end
    if love.keyboard.isDown("lctrl", "rctrl") then mods = mods + zero.CONTROL end
    if love.keyboard.isDown("lalt", "ralt") then mods = mods + zero.ALT end
    if love.keyboard.isDown("lgui", "rgui") then mods = mods + zero.SUPER end
    return mods
end

local function emit(t, p1, p2)
    if state.handler then
        state.handler(t, p1, p2)
    end
end

local function keyCode(key)
    if type(key) == "number" then return key end
    if type(key) == "string" and #key > 0 then
        return string.byte(key, 1)
    end
    return 0
end

local function buttonCode(button)
    if button == 1 then return zero.MOUSE_LEFT end
    if button == 2 then return zero.MOUSE_RIGHT end
    if button == 3 then return zero.MOUSE_MIDDLE end
    return -1
end

local function installCallbacks()
    if state.callbacksInstalled then return end
    state.callbacksInstalled = true

    state.saved.keypressed = love.keypressed
    love.keypressed = function(key, scancode, isrepeat)
        emit(zero.KEY_DOWN, keyCode(key), modifiers())
        if state.saved.keypressed then state.saved.keypressed(key, scancode, isrepeat) end
    end

    state.saved.keyreleased = love.keyreleased
    love.keyreleased = function(key, scancode)
        emit(zero.KEY_UP, keyCode(key), modifiers())
        if state.saved.keyreleased then state.saved.keyreleased(key, scancode) end
    end

    state.saved.mousepressed = love.mousepressed
    love.mousepressed = function(x, y, button, istouch, presses)
        local mapped = buttonCode(button)
        if mapped >= 0 then emit(zero.MOUSE_DOWN, mapped, modifiers()) end
        if state.saved.mousepressed then state.saved.mousepressed(x, y, button, istouch, presses) end
    end

    state.saved.mousereleased = love.mousereleased
    love.mousereleased = function(x, y, button, istouch, presses)
        local mapped = buttonCode(button)
        if mapped >= 0 then emit(zero.MOUSE_UP, mapped, modifiers()) end
        if state.saved.mousereleased then state.saved.mousereleased(x, y, button, istouch, presses) end
    end

    state.saved.mousemoved = love.mousemoved
    love.mousemoved = function(x, y, dx, dy, istouch)
        emit(zero.MOUSE_MOVE,
            math.floor(x / state.scale),
            math.floor(y / state.scale))
        if state.saved.mousemoved then state.saved.mousemoved(x, y, dx, dy, istouch) end
    end

    state.saved.resize = love.resize
    love.resize = function(w, h)
        emit(zero.RESIZE, w, h)
        if state.saved.resize then state.saved.resize(w, h) end
    end
end

function zero.zero_open(title, w, h, d, s)
    w = math.max(1, math.floor(w or 1))
    h = math.max(1, math.floor(h or 1))
    s = math.max(1, math.floor(s or 1))
    local depth = 4
    if d == 1 then
        depth = 1
    elseif d == 3 then
        depth = 3
    end

    state.width = w
    state.height = h
    state.depth = depth
    state.scale = s
    state.palette = nil
    state.handler = nil

    love.window.setMode(w * s, h * s, { resizable = false })
    love.window.setTitle(title or "Zero")
    state.imageData = love.image.newImageData(w, h)
    state.image = love.graphics.newImage(state.imageData)
    state.image:setFilter("nearest", "nearest")
    installCallbacks()

    local fb = { width = w, height = h, depth = depth, data = {} }
    for i = 1, w * h * depth do
        fb.data[i] = 0
    end
    return fb
end

function zero.zero_update(fb, pal)
    if not state.image or not state.imageData then return false end
    if pal ~= nil then state.palette = pal end
    if state.depth == 1 and state.palette == nil then return false end

    local data = fb.data or fb
    local w = state.width
    local h = state.height
    local depth = state.depth
    local imageData = state.imageData

    for y = 0, h - 1 do
        for x = 0, w - 1 do
            local r, g, b, a = 0, 0, 0, 1
            if depth == 1 then
                local idx = data[y * w + x + 1]
                local p = state.palette
                r = p[idx * 3 + 1] / 255
                g = p[idx * 3 + 2] / 255
                b = p[idx * 3 + 3] / 255
                a = 1
            elseif depth == 3 then
                local i = (y * w + x) * 3
                r = data[i + 1] / 255
                g = data[i + 2] / 255
                b = data[i + 3] / 255
                a = 1
            else
                local i = (y * w + x) * 4
                r = data[i + 1] / 255
                g = data[i + 2] / 255
                b = data[i + 3] / 255
                a = data[i + 4] / 255
            end
            imageData:setPixel(x, y, r, g, b, a)
        end
    end

    state.image:replacePixels(imageData)
    love.graphics.push()
    love.graphics.origin()
    love.graphics.draw(state.image, 0, 0, 0, state.scale, state.scale)
    love.graphics.pop()
    return true
end

function zero.zero_events(handler)
    state.handler = handler
end

function zero.zero_close()
    state.image = nil
    state.imageData = nil
    state.palette = nil
    state.handler = nil
end

return zero
