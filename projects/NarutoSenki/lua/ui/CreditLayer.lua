--
-- CreditLayer
--
function CreditsLayer_BackToStartMenu()
--     audio.stopMusic(false)
    audio.playSound('Audio/Menu/cancel.ogg')
    local menuScene = CCScene:create()
    local menuLayer = StartMenu:create()

    hook.registerInitHandlerOnly(menuLayer)
    menuScene:addChild(menuLayer)
    director.replaceSceneWithFade(menuScene, 0.2)
end
