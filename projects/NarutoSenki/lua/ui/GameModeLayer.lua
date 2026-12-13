--
-- SelectLayer
--

GameModeLayer = class('GameModeLayer', function() return display.newLayer() end)

function GameModeLayer:create(selectLayer) return GameModeLayer.new(selectLayer) end

function GameModeLayer:init()
    log('Initial GameModeLayer2')
    audio.playMusic(ns.music.INTRO_MUSIC, true)
    return true
end
