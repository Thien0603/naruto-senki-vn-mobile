#!/usr/bin/env python3
"""
Build Naruto Senki VN native iOS ARM64 application bundle and unsigned .ipa
Runs on macOS (Xcode / iPhoneOS SDK).
"""
import concurrent.futures
import os
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.abspath(os.path.join(SCRIPT_DIR, ".."))
REPO = os.path.abspath(os.path.join(PROJ, "..", ".."))
ROOT = os.path.abspath(os.path.join(REPO, ".."))

BUILD_DIR = os.path.join(SCRIPT_DIR, "build_ios")
OBJ_ROOT = os.path.join(BUILD_DIR, "obj")
PAYLOAD_DIR = os.path.join(BUILD_DIR, "Payload")
APP_DIR = os.path.join(PAYLOAD_DIR, "NarutoSenki.app")
OUT_DIR = os.path.join(ROOT, "dist-mobile") if os.path.isdir(os.path.join(ROOT, "_build_tools")) else BUILD_DIR
IPA_PATH = os.path.join(OUT_DIR, "NarutoSenki-VN.ipa")

LUA_URL = "https://www.lua.org/ftp/lua-5.1.5.tar.gz"

COCOS2DX_SOURCES = [
    "actions/CCAction.cpp",
    "actions/CCActionCamera.cpp",
    "actions/CCActionEase.cpp",
    "actions/CCActionGrid.cpp",
    "actions/CCActionGrid3D.cpp",
    "actions/CCActionInstant.cpp",
    "actions/CCActionInterval.cpp",
    "actions/CCActionManager.cpp",
    "actions/CCActionPageTurn3D.cpp",
    "actions/CCActionProgressTimer.cpp",
    "actions/CCActionTiledGrid.cpp",
    "actions/CCActionCatmullRom.cpp",
    "actions/CCActionTween.cpp",
    "base/CCValue.cpp",
    "base_nodes/CCAtlasNode.cpp",
    "base_nodes/CCGLBufferedNode.cpp",
    "base_nodes/CCNode.cpp",
    "cocoa/CCAffineTransform.cpp",
    "cocoa/CCAutoreleasePool.cpp",
    "cocoa/CCGeometry.cpp",
    "cocoa/CCNS.cpp",
    "cocoa/CCObject.cpp",
    "cocoa/CCSet.cpp",
    "cocoa/CCZone.cpp",
    "cocoa/CCArray.cpp",
    "cocoa/CCDictionary.cpp",
    "cocoa/CCString.cpp",
    "cocoa/CCDataVisitor.cpp",
    "draw_nodes/CCDrawingPrimitives.cpp",
    "draw_nodes/CCDrawNode.cpp",
    "effects/CCGrabber.cpp",
    "effects/CCGrid.cpp",
    "keypad_dispatcher/CCKeypadDelegate.cpp",
    "keypad_dispatcher/CCKeypadDispatcher.cpp",
    "label_nodes/CCLabelAtlas.cpp",
    "label_nodes/CCLabelBMFont.cpp",
    "label_nodes/CCLabelTTF.cpp",
    "layers_scenes_transitions_nodes/CCLayer.cpp",
    "layers_scenes_transitions_nodes/CCScene.cpp",
    "layers_scenes_transitions_nodes/CCTransition.cpp",
    "layers_scenes_transitions_nodes/CCTransitionPageTurn.cpp",
    "layers_scenes_transitions_nodes/CCTransitionProgress.cpp",
    "menu_nodes/CCMenu.cpp",
    "menu_nodes/CCMenuItem.cpp",
    "misc_nodes/CCMotionStreak.cpp",
    "misc_nodes/CCProgressTimer.cpp",
    "misc_nodes/CCClippingNode.cpp",
    "misc_nodes/CCRenderTexture.cpp",
    "particle_nodes/CCParticleExamples.cpp",
    "particle_nodes/CCParticleSystem.cpp",
    "particle_nodes/CCParticleSystemQuad.cpp",
    "particle_nodes/CCParticleBatchNode.cpp",
    "platform/CCImageCommonWebp.cpp",
    "platform/CCSAXParser.cpp",
    "platform/CCThread.cpp",
    "platform/platform.cpp",
    "platform/CCEGLViewProtocol.cpp",
    "platform/CCFileUtils.cpp",
    "platform/ios/AccelerometerDelegateWrapper.mm",
    "platform/ios/CCAccelerometer.mm",
    "platform/ios/CCApplication.mm",
    "platform/ios/CCCommon.mm",
    "platform/ios/CCDevice.mm",
    "platform/ios/CCDirectorCaller.mm",
    "platform/ios/CCEGLView.mm",
    "platform/ios/CCES2Renderer.m",
    "platform/ios/CCFileUtilsIOS.mm",
    "platform/ios/CCImage.mm",
    "platform/ios/CCLock.cpp",
    "platform/ios/CCThread.mm",
    "platform/ios/EAGLView.mm",
    "platform/ios/Simulation/AccelerometerSimulation.m",
    "script_support/CCScriptSupport.cpp",
    "sprite_nodes/CCAnimation.cpp",
    "sprite_nodes/CCAnimationCache.cpp",
    "sprite_nodes/CCSprite.cpp",
    "sprite_nodes/CCSpriteBatchNode.cpp",
    "sprite_nodes/CCSpriteFrame.cpp",
    "sprite_nodes/CCSpriteFrameCache.cpp",
    "support/ccUTF8.cpp",
    "support/CCPointExtension.cpp",
    "support/CCProfiling.cpp",
    "support/user_default/CCUserDefault.mm",
    "support/TransformUtils.cpp",
    "support/base64.cpp",
    "support/ccUtils.cpp",
    "support/CCVertex.cpp",
    "support/CCNotificationCenter.cpp",
    "support/image_support/TGAlib.cpp",
    "support/tinyxml2/tinyxml2.cpp",
    "support/zip_support/ZipUtils.cpp",
    "support/zip_support/ioapi.cpp",
    "support/zip_support/unzip.cpp",
    "support/data_support/ccCArray.cpp",
    "support/component/CCComponent.cpp",
    "support/component/CCComponentContainer.cpp",
    "text_input_node/CCIMEDispatcher.cpp",
    "text_input_node/CCTextFieldTTF.cpp",
    "textures/CCTexture2D.cpp",
    "textures/CCTextureAtlas.cpp",
    "textures/CCTextureCache.cpp",
    "textures/CCTextureETC.cpp",
    "textures/CCTexturePVR.cpp",
    "tilemap_parallax_nodes/CCParallaxNode.cpp",
    "tilemap_parallax_nodes/CCTMXLayer.cpp",
    "tilemap_parallax_nodes/CCTMXObjectGroup.cpp",
    "tilemap_parallax_nodes/CCTMXTiledMap.cpp",
    "tilemap_parallax_nodes/CCTMXXMLParser.cpp",
    "tilemap_parallax_nodes/CCTileMapAtlas.cpp",
    "touch_dispatcher/CCTouchDispatcher.cpp",
    "touch_dispatcher/CCTouchHandler.cpp",
    "touch_dispatcher/CCTouch.cpp",
    "shaders/CCGLProgram.cpp",
    "shaders/ccGLStateCache.cpp",
    "shaders/CCShaderCache.cpp",
    "shaders/ccShaders.cpp",
    "kazmath/src/aabb.c",
    "kazmath/src/plane.c",
    "kazmath/src/vec2.c",
    "kazmath/src/mat3.c",
    "kazmath/src/quaternion.c",
    "kazmath/src/vec3.c",
    "kazmath/src/mat4.c",
    "kazmath/src/ray2.c",
    "kazmath/src/vec4.c",
    "kazmath/src/neon_matrix_impl.c",
    "kazmath/src/utility.c",
    "kazmath/src/GL/mat4stack.c",
    "kazmath/src/GL/matrix.c",
    "CCCamera.cpp",
    "CCConfiguration.cpp",
    "CCDirector.cpp",
    "CCScheduler.cpp",
    "ccFPSImages.c",
    "cocos2d.cpp",
]

DENSHION_SOURCES = [
    "CDAudioManager.m",
    "CDOpenALSupport.m",
    "CocosDenshion.m",
    "SimpleAudioEngine.mm",
    "SimpleAudioEngine_objc.m",
]

EXTENSION_SOURCES = [
    "GUI/CCScrollView/CCScrollView.cpp",
    "GUI/CCScrollView/CCSorting.cpp",
    "GUI/CCScrollView/CCTableView.cpp",
    "GUI/CCScrollView/CCTableViewCell.cpp",
    "GUI/CCControlExtension/CCControlButton.cpp",
    "GUI/CCControlExtension/CCControlColourPicker.cpp",
    "GUI/CCControlExtension/CCControl.cpp",
    "GUI/CCControlExtension/CCControlHuePicker.cpp",
    "GUI/CCControlExtension/CCControlSaturationBrightnessPicker.cpp",
    "GUI/CCControlExtension/CCControlSlider.cpp",
    "GUI/CCControlExtension/CCControlSwitch.cpp",
    "GUI/CCControlExtension/CCControlUtils.cpp",
    "GUI/CCControlExtension/CCInvocation.cpp",
    "GUI/CCControlExtension/CCScale9Sprite.cpp",
    "GUI/CCControlExtension/CCControlPotentiometer.cpp",
    "GUI/CCControlExtension/CCControlStepper.cpp",
    "GUI/CCEditBox/CCEditBox.cpp",
    "GUI/CCEditBox/CCEditBoxImplIOS.mm",
    "CocoStudio/Armature/CCArmature.cpp",
    "CocoStudio/Armature/CCBone.cpp",
    "CocoStudio/Armature/animation/CCArmatureAnimation.cpp",
    "CocoStudio/Armature/animation/CCProcessBase.cpp",
    "CocoStudio/Armature/animation/CCTween.cpp",
    "CocoStudio/Armature/datas/CCDatas.cpp",
    "CocoStudio/Armature/display/CCBatchNode.cpp",
    "CocoStudio/Armature/display/CCDecorativeDisplay.cpp",
    "CocoStudio/Armature/display/CCDisplayFactory.cpp",
    "CocoStudio/Armature/display/CCDisplayManager.cpp",
    "CocoStudio/Armature/display/CCSkin.cpp",
    "CocoStudio/Armature/utils/CCArmatureDefine.cpp",
    "CocoStudio/Armature/utils/CCArmatureDataManager.cpp",
    "CocoStudio/Armature/utils/CCSpriteFrameCacheHelper.cpp",
    "CocoStudio/Armature/utils/CCTransformHelp.cpp",
    "CocoStudio/Armature/utils/CCTweenFunction.cpp",
    "CocoStudio/Armature/utils/CCUtilMath.cpp",
    "CocoStudio/GUI/BaseClasses/UIWidget.cpp",
    "CocoStudio/GUI/Layouts/UILayout.cpp",
    "CocoStudio/GUI/Layouts/UILayoutParameter.cpp",
    "CocoStudio/GUI/Layouts/UILayoutDefine.cpp",
    "CocoStudio/GUI/System/CocosGUI.cpp",
    "CocoStudio/GUI/System/UIHelper.cpp",
    "CocoStudio/GUI/System/UITouchGroup.cpp",
    "CocoStudio/GUI/UIWidgets/ScrollWidget/UIListView.cpp",
    "CocoStudio/GUI/UIWidgets/ScrollWidget/UIPageView.cpp",
    "CocoStudio/GUI/UIWidgets/ScrollWidget/UIScrollView.cpp",
    "CocoStudio/GUI/UIWidgets/UIButton.cpp",
    "CocoStudio/GUI/UIWidgets/UICheckBox.cpp",
    "CocoStudio/GUI/UIWidgets/UIImageView.cpp",
    "CocoStudio/GUI/UIWidgets/UILabel.cpp",
    "CocoStudio/GUI/UIWidgets/UILabelAtlas.cpp",
    "CocoStudio/GUI/UIWidgets/UILabelBMFont.cpp",
    "CocoStudio/GUI/UIWidgets/UILoadingBar.cpp",
    "CocoStudio/GUI/UIWidgets/UISlider.cpp",
    "CocoStudio/GUI/UIWidgets/UITextField.cpp",
    "CocoStudio/GUI/UIWidgets/UIRichText.cpp",
]

LUA_BIND_SOURCES = [
    "tolua/tolua_event.c",
    "tolua/tolua_is.c",
    "tolua/tolua_map.c",
    "tolua/tolua_push.c",
    "tolua/tolua_to.c",
    "cocos2dx_support/tolua_fix.c",
    "cocos2dx_support/CCLuaBridge.cpp",
    "cocos2dx_support/platform/ios/CCLuaObjcBridge.mm",
    "cocos2dx_support/CCLuaEngine.cpp",
    "cocos2dx_support/CCLuaStack.cpp",
    "cocos2dx_support/CCLuaValue.cpp",
    "cocos2dx_support/Cocos2dxLuaLoader.cpp",
    "cocos2dx_support/LuaCocos2d.cpp",
    "cocos2dx_support/LuaCocoStudio.cpp",
    "cocos2dx_support/lua_cocos2dx_manual.cpp",
    "cocos2dx_support/lua_cocos2dx_extensions_manual.cpp",
    "cocos2dx_support/lua_cocos2dx_cocostudio_manual.cpp",
    "xxtea/xxtea.cpp",
]

GAME_SOURCES = [
    "proj.ios/main.m",
    "proj.ios/AppController.mm",
    "proj.ios/RootViewController.mm",
    "Classes/AppDelegate.cpp",
    "Classes/ActionButton.cpp",
    "Classes/CharacterBase.cpp",
    "Classes/BGLayer.cpp",
    "Classes/CreditsLayer.cpp",
    "Classes/Effect.cpp",
    "Classes/Element.cpp",
    "Classes/GameLayer.cpp",
    "Classes/GameOver.cpp",
    "Classes/GameScene.cpp",
    "Classes/GearLayer.cpp",
    "Classes/HPBar.cpp",
    "Classes/HudLayer.cpp",
    "Classes/JoyStick.cpp",
    "Classes/LoadLayer.cpp",
    "Classes/PauseLayer.cpp",
    "Classes/SelectLayer.cpp",
    "Classes/StartMenu.cpp",
    "Classes/UI/GameModeLayer.cpp",
    "Classes/MyUtils/CCScrewLayer.cpp",
    "Classes/MyUtils/CCShake.cpp",
    "Classes/MyUtils/CCStrokeLabel.cpp",
    "Classes/MyUtils/KTools.cpp",
    "Classes/MyUtils/MD5ChecksumDefines.cpp",
]


def ensure_lua_src():
    candidates = [
        os.path.join(ROOT, "_build_tools", "lua-5.1.5", "src"),
        os.path.join(REPO, "external", "lua-5.1.5", "src"),
        os.path.join(BUILD_DIR, "lua-5.1.5", "src"),
    ]
    lua_dir = None
    for cand in candidates:
        if os.path.isdir(cand) and os.path.exists(os.path.join(cand, "lua.h")):
            lua_dir = cand
            break

    if lua_dir is None:
        os.makedirs(BUILD_DIR, exist_ok=True)
        tgz = os.path.join(BUILD_DIR, "lua-5.1.5.tar.gz")
        if not os.path.exists(tgz):
            print(f"Downloading Lua 5.1.5 from {LUA_URL}...")
            urllib.request.urlretrieve(LUA_URL, tgz)
        with tarfile.open(tgz, "r:gz") as tf:
            tf.extractall(BUILD_DIR)
        lua_dir = os.path.join(BUILD_DIR, "lua-5.1.5", "src")

    # iOS SDK marks system() API_UNAVAILABLE(ios); patch os.execute stub
    loslib = os.path.join(lua_dir, "loslib.c")
    if os.path.exists(loslib):
        with open(loslib, "r", encoding="utf-8", errors="ignore") as f:
            src_text = f.read()
        old_call = "system(luaL_optstring(L, 1, NULL))"
        if old_call in src_text:
            with open(loslib, "w", encoding="utf-8") as f:
                f.write(src_text.replace(old_call, "(-1)"))
    return lua_dir


def find_xcode_tools():
    sdk = subprocess.check_output(["xcrun", "--sdk", "iphoneos", "--show-sdk-path"]).decode().strip()
    cc = subprocess.check_output(["xcrun", "--sdk", "iphoneos", "--find", "clang"]).decode().strip()
    cxx = subprocess.check_output(["xcrun", "--sdk", "iphoneos", "--find", "clang++"]).decode().strip()
    ar = subprocess.check_output(["xcrun", "--sdk", "iphoneos", "--find", "ar"]).decode().strip()
    return sdk, cc, cxx, ar


def compile_unit(task):
    compiler, src, obj, flags = task
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    if os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
        return ("skip", src)
    cmd = [compiler] + flags + ["-c", src, "-o", obj]
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if res.returncode != 0:
        raise RuntimeError(
            f"Compile failed for {src}:\n{res.stdout.decode(errors='ignore')}\n{res.stderr.decode(errors='ignore')}"
        )
    return ("ok", src)


def make_archive(ar, lib_path, objs):
    os.makedirs(os.path.dirname(lib_path), exist_ok=True)
    if os.path.exists(lib_path):
        os.remove(lib_path)
    res = subprocess.run([ar, "rcs", lib_path] + objs, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if res.returncode != 0:
        raise RuntimeError(f"Archive failed for {lib_path}:\n{res.stderr.decode(errors='ignore')}")


def convert_audio_to_mp3_if_needed(audio_dst):
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        print("[ios] ffmpeg not found; keeping existing audio files as-is.")
        return
    tasks = []
    for root, _, files in os.walk(audio_dst):
        for fn in files:
            if fn.lower().endswith((".ogg", ".wav")):
                src = os.path.join(root, fn)
                mp3 = os.path.splitext(src)[0] + ".mp3"
                if not os.path.exists(mp3):
                    is_music = ("music" in src.lower()) or (os.path.getsize(src) > 300 * 1024)
                    tasks.append((src, mp3, "96k" if is_music else "64k"))
    if not tasks:
        return
    print(f"[ios] Converting {len(tasks)} .ogg/.wav files to .mp3 for iOS hardware audio...")

    def run_ff(t):
        src, mp3, br = t
        res = subprocess.run(
            [ffmpeg, "-y", "-v", "error", "-i", src, "-vn", "-c:a", "libmp3lame", "-b:a", br, mp3],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        if res.returncode == 0 and os.path.exists(mp3):
            os.remove(src)

    with concurrent.futures.ThreadPoolExecutor(max_workers=min(8, os.cpu_count() or 4)) as ex:
        list(ex.map(run_ff, tasks))


def package_ipa(bin_path):
    if os.path.exists(PAYLOAD_DIR):
        shutil.rmtree(PAYLOAD_DIR)
    os.makedirs(APP_DIR, exist_ok=True)

    shutil.copy2(bin_path, os.path.join(APP_DIR, "NarutoSenki"))
    os.chmod(os.path.join(APP_DIR, "NarutoSenki"), 0o755)

    # Copy Info.plist and icons/launch images
    shutil.copy2(os.path.join(SCRIPT_DIR, "Info.plist"), os.path.join(APP_DIR, "Info.plist"))
    for fn in os.listdir(SCRIPT_DIR):
        if fn.lower().endswith(".png"):
            shutil.copy2(os.path.join(SCRIPT_DIR, fn), os.path.join(APP_DIR, fn))

    # Copy Resources & lua
    res_src = os.path.join(PROJ, "Resources")
    lua_src = os.path.join(PROJ, "lua")
    merged = os.path.join(ROOT, "_build_tools", "merged_resources")
    if os.path.isdir(merged):
        res_dst = os.path.join(APP_DIR, "Resources")
        lua_dst = os.path.join(APP_DIR, "lua")
        shutil.copytree(merged, res_dst, ignore=shutil.ignore_patterns("lua"))
        shutil.copytree(os.path.join(merged, "lua"), lua_dst)
    else:
        shutil.copytree(res_src, os.path.join(APP_DIR, "Resources"))
        shutil.copytree(lua_src, os.path.join(APP_DIR, "lua"))

    convert_audio_to_mp3_if_needed(os.path.join(APP_DIR, "Resources", "Audio"))

    os.makedirs(OUT_DIR, exist_ok=True)
    if os.path.exists(IPA_PATH):
        os.remove(IPA_PATH)

    print(f"[ios] Zipping {IPA_PATH}...")
    with zipfile.ZipFile(IPA_PATH, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for root, _, files in os.walk(PAYLOAD_DIR):
            for fn in sorted(files):
                full = os.path.join(root, fn)
                arc = os.path.relpath(full, BUILD_DIR)
                zf.write(full, arc)

    size_mb = os.path.getsize(IPA_PATH) / (1024 * 1024)
    print(f"[ios] Built {IPA_PATH} ({size_mb:.2f} MB)")


def main():
    if sys.platform != "darwin":
        raise EnvironmentError("build_ios.py must run on macOS with Xcode installed.")

    sdk, cc, cxx, ar = find_xcode_tools()
    lua_src = ensure_lua_src()
    os.makedirs(OBJ_ROOT, exist_ok=True)

    arch_flags = [
        "-arch", "arm64",
        "-isysroot", sdk,
        "-miphoneos-version-min=12.0",
        "-O3",
        "-DNDEBUG",
        "-DCC_TARGET_OS_IPHONE",
        "-DCOCOS2D_DEBUG=0",
        "-DLUA_OK=0",
        "-DUSE_FILE32API",
    ]
    warn_flags = [
        "-Wno-deprecated-declarations",
        "-Wno-inconsistent-missing-override",
        "-Wno-writable-strings",
        "-Wno-multichar",
        "-Wno-deprecated-literal-operator",
        "-Wno-objc-method-access",
    ]
    cocos_inc = [
        f"-I{REPO}/cocos2dx",
        f"-I{REPO}/cocos2dx/include",
        f"-I{REPO}/cocos2dx/cocoa",
        f"-I{REPO}/cocos2dx/actions",
        f"-I{REPO}/cocos2dx/base",
        f"-I{REPO}/cocos2dx/base_nodes",
        f"-I{REPO}/cocos2dx/draw_nodes",
        f"-I{REPO}/cocos2dx/effects",
        f"-I{REPO}/cocos2dx/keypad_dispatcher",
        f"-I{REPO}/cocos2dx/label_nodes",
        f"-I{REPO}/cocos2dx/layers_scenes_transitions_nodes",
        f"-I{REPO}/cocos2dx/menu_nodes",
        f"-I{REPO}/cocos2dx/misc_nodes",
        f"-I{REPO}/cocos2dx/particle_nodes",
        f"-I{REPO}/cocos2dx/platform",
        f"-I{REPO}/cocos2dx/kazmath/include",
        f"-I{REPO}/cocos2dx/platform/ios",
        f"-I{REPO}/cocos2dx/platform/ios/Simulation",
        f"-I{REPO}/cocos2dx/platform/third_party/ios",
        f"-I{REPO}/cocos2dx/script_support",
        f"-I{REPO}/cocos2dx/shaders",
        f"-I{REPO}/cocos2dx/sprite_nodes",
        f"-I{REPO}/cocos2dx/support",
        f"-I{REPO}/cocos2dx/support/component",
        f"-I{REPO}/cocos2dx/support/data_support",
        f"-I{REPO}/cocos2dx/support/image_support",
        f"-I{REPO}/cocos2dx/support/tinyxml2",
        f"-I{REPO}/cocos2dx/support/user_default",
        f"-I{REPO}/cocos2dx/support/zip_support",
        f"-I{REPO}/cocos2dx/text_input_node",
        f"-I{REPO}/cocos2dx/textures",
        f"-I{REPO}/cocos2dx/tilemap_parallax_nodes",
        f"-I{REPO}/cocos2dx/touch_dispatcher",
        f"-I{REPO}/CocosDenshion/include",
        f"-I{REPO}/CocosDenshion/ios",
        f"-I{REPO}/extensions",
        f"-I{REPO}/external",
    ]

    c_flags = arch_flags + warn_flags + cocos_inc
    cxx_flags = arch_flags + ["-std=c++17"] + warn_flags + cocos_inc
    m_flags = arch_flags + ["-x", "objective-c", "-fno-objc-arc"] + warn_flags + cocos_inc
    mm_flags = arch_flags + ["-x", "objective-c++", "-std=c++17", "-fno-objc-arc"] + warn_flags + cocos_inc

    def pick_tool_and_flags(path, extra_inc):
        low = path.lower()
        if low.endswith(".mm"):
            return cxx, mm_flags + extra_inc
        if low.endswith(".m"):
            return cc, m_flags + extra_inc
        if low.endswith(".c"):
            return cc, c_flags + extra_inc
        return cxx, cxx_flags + extra_inc

    tasks = []

    # 1. Lua 5.1.5
    lua_objs = []
    for fn in sorted(os.listdir(lua_src)):
        if fn.endswith(".c") and fn not in ("lua.c", "luac.c", "print.c"):
            src = os.path.join(lua_src, fn)
            obj = os.path.join(OBJ_ROOT, "lua51", fn + ".o")
            lua_objs.append(obj)
            tasks.append((cc, src, obj, arch_flags + ["-DLUA_USE_POSIX", f"-I{lua_src}"]))

    # 2. SQLite3
    sql_src = os.path.join(REPO, "external", "sqlite3", "src", "sqlite3.c")
    sql_obj = os.path.join(OBJ_ROOT, "sqlite3", "sqlite3.c.o")
    tasks.append((cc, sql_src, sql_obj, arch_flags + ["-DSQLITE_THREADSAFE=0"]))

    # 3. Cocos2d-x
    cocos_extra = [f"-I{REPO}/extensions", f"-I{REPO}/extensions/GUI/CCControlExtension", f"-I{REPO}/extensions/Components"]
    cocos_objs = []
    for rel in COCOS2DX_SOURCES:
        src = os.path.join(REPO, "cocos2dx", rel)
        obj = os.path.join(OBJ_ROOT, "cocos2dx", rel + ".o")
        cocos_objs.append(obj)
        tool, fl = pick_tool_and_flags(src, cocos_extra)
        tasks.append((tool, src, obj, fl))

    # 4. CocosDenshion
    cd_objs = []
    for rel in DENSHION_SOURCES:
        src = os.path.join(REPO, "CocosDenshion", "ios", rel)
        obj = os.path.join(OBJ_ROOT, "denshion", rel + ".o")
        cd_objs.append(obj)
        tool, fl = pick_tool_and_flags(src, [f"-I{REPO}/CocosDenshion/ios"])
        tasks.append((tool, src, obj, fl))

    # 5. Extensions
    ext_inc = [
        f"-I{REPO}/extensions",
        f"-I{REPO}/extensions/GUI/CCControlExtension",
        f"-I{REPO}/extensions/GUI/CCEditBox",
        f"-I{REPO}/extensions/CocoStudio/Armature",
        f"-I{REPO}/extensions/CocoStudio/GUI",
    ]
    ext_objs = []
    for rel in EXTENSION_SOURCES:
        src = os.path.join(REPO, "extensions", rel)
        obj = os.path.join(OBJ_ROOT, "extensions", rel + ".o")
        ext_objs.append(obj)
        tool, fl = pick_tool_and_flags(src, ext_inc)
        tasks.append((tool, src, obj, fl))

    # 6. Lua bindings
    lua_bind_inc = [
        f"-I{lua_src}",
        f"-I{REPO}/scripting/lua",
        f"-I{REPO}/scripting/lua/tolua",
        f"-I{REPO}/scripting/lua/xxtea",
        f"-I{REPO}/scripting/lua/cocos2dx_support",
        f"-I{REPO}/scripting/lua/cocos2dx_support/platform/ios",
        f"-I{PROJ}/Classes",
        f"-I{PROJ}/Classes/Core",
        f"-I{REPO}/external/sqlite3/src",
    ]
    lua_bind_objs = []
    for rel in LUA_BIND_SOURCES:
        src = os.path.join(REPO, "scripting", "lua", rel)
        obj = os.path.join(OBJ_ROOT, "cocoslua", rel + ".o")
        lua_bind_objs.append(obj)
        tool, fl = pick_tool_and_flags(src, lua_bind_inc)
        tasks.append((tool, src, obj, fl))

    # 7. Game sources
    game_inc = [
        f"-I{lua_src}",
        f"-I{PROJ}",
        f"-I{PROJ}/proj.ios",
        f"-I{PROJ}/Classes",
        f"-I{PROJ}/Classes/Core",
        f"-I{REPO}/scripting/lua/tolua",
        f"-I{REPO}/scripting/lua/cocos2dx_support",
        f"-I{REPO}/external/sqlite3/src",
        "-include", os.path.join(SCRIPT_DIR, "Prefix.pch"),
    ]
    game_objs = []
    for rel in GAME_SOURCES:
        src = os.path.join(PROJ, rel)
        obj = os.path.join(OBJ_ROOT, "game", rel + ".o")
        game_objs.append(obj)
        tool, fl = pick_tool_and_flags(src, game_inc)
        tasks.append((tool, src, obj, fl))

    print(f"[ios] Compiling {len(tasks)} translation units for arm64 iOS...")
    workers = min(8, os.cpu_count() or 4)
    errors = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
        futs = [ex.submit(compile_unit, t) for t in tasks]
        for idx, fut in enumerate(concurrent.futures.as_completed(futs), 1):
            try:
                fut.result()
            except Exception as e:
                errors.append(str(e))
            if idx % 25 == 0 or idx == len(tasks):
                print(f"[ios] Progress: {idx}/{len(tasks)} (errors={len(errors)})")
    if errors:
        raise RuntimeError("\n\n".join(errors[:15]))

    lib_lua = os.path.join(OBJ_ROOT, "liblua51.a")
    lib_sql = os.path.join(OBJ_ROOT, "libsqlite3.a")
    lib_cc = os.path.join(OBJ_ROOT, "libcocos2d.a")
    lib_cd = os.path.join(OBJ_ROOT, "libcocosdenshion.a")
    lib_ext = os.path.join(OBJ_ROOT, "libextension.a")
    lib_cclua = os.path.join(OBJ_ROOT, "libcocoslua.a")

    make_archive(ar, lib_lua, lua_objs)
    make_archive(ar, lib_sql, [sql_obj])
    make_archive(ar, lib_cc, cocos_objs)
    make_archive(ar, lib_cd, cd_objs)
    make_archive(ar, lib_ext, ext_objs)
    make_archive(ar, lib_cclua, lua_bind_objs)

    bin_path = os.path.join(BUILD_DIR, "NarutoSenki")
    link_cmd = [
        cxx,
        "-arch", "arm64",
        "-isysroot", sdk,
        "-miphoneos-version-min=12.0",
        "-ObjC",
        "-o", bin_path,
    ] + game_objs + [
        lib_cclua,
        lib_ext,
        lib_cd,
        lib_cc,
        lib_lua,
        lib_sql,
        "-lz",
        "-liconv",
        "-lc++",
        "-framework", "Foundation",
        "-framework", "UIKit",
        "-framework", "CoreGraphics",
        "-framework", "QuartzCore",
        "-framework", "OpenGLES",
        "-framework", "OpenAL",
        "-framework", "AVFoundation",
        "-framework", "AudioToolbox",
        "-framework", "CoreMotion",
        "-framework", "Security",
    ]
    print("[ios] Linking NarutoSenki arm64 binary...")
    res = subprocess.run(link_cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if res.returncode != 0:
        raise RuntimeError(f"Link failed:\n{res.stderr.decode(errors='ignore')}")

    package_ipa(bin_path)


if __name__ == "__main__":
    main()
