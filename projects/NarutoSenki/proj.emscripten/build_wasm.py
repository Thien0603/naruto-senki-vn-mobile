import concurrent.futures
import glob
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = r"d:\Projects\tryhard"
REPO = os.path.join(ROOT, "NarutoSenki-V2")
TOOLS = os.path.join(ROOT, "_build_tools")
EMSDK = os.path.join(TOOLS, "emsdk")
LUA_SRC = os.path.join(TOOLS, "lua-5.1.5", "src")
PROJ = os.path.join(REPO, "projects", "NarutoSenki")
OBJ_ROOT = os.path.join(PROJ, "proj.emscripten", "build_obj")
PRELOAD_DIR = os.path.join(PROJ, "proj.emscripten", "_preload")
DIST_WEB = os.path.join(ROOT, "dist-web")

def find_emsdk_env():
    def pick(name):
        for ext in (".exe", ".bat"):
            p = os.path.join(EMSDK, "upstream", "emscripten", name + ext)
            if os.path.exists(p):
                return p
        return os.path.join(EMSDK, "upstream", "emscripten", name + ".exe")

    emcc = pick("emcc")
    emxx = pick("em++")
    emar = pick("emar")
    if not os.path.exists(emxx):
        raise FileNotFoundError(f"Emscripten not found at {emxx}")

    env = os.environ.copy()
    extra_paths = [
        os.path.join(EMSDK),
        os.path.join(EMSDK, "upstream", "emscripten"),
        os.path.join(EMSDK, "upstream", "bin"),
    ]
    for sub in ("node", "python"):
        base = os.path.join(EMSDK, sub)
        if os.path.isdir(base):
            for entry in os.listdir(base):
                cand = os.path.join(base, entry)
                if os.path.isdir(cand):
                    extra_paths.append(cand)
                    bin_cand = os.path.join(cand, "bin")
                    if os.path.isdir(bin_cand):
                        extra_paths.append(bin_cand)
    env["PATH"] = os.pathsep.join(extra_paths) + os.pathsep + env.get("PATH", "")
    env["EMSDK"] = EMSDK
    env["EM_CONFIG"] = os.path.join(EMSDK, ".emscripten")
    return emcc, emxx, emar, env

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
    "platform/CCSAXParser.cpp",
    "platform/CCThread.cpp",
    "platform/platform.cpp",
    "platform/CCEGLViewProtocol.cpp",
    "platform/CCFileUtils.cpp",
    "platform/emscripten/CCStdC.cpp",
    "platform/emscripten/CCFileUtilsEmscripten.cpp",
    "platform/emscripten/CCCommon.cpp",
    "platform/emscripten/CCApplication.cpp",
    "platform/emscripten/CCEGLView.cpp",
    "platform/emscripten/CCImage.cpp",
    "platform/emscripten/CCDevice.cpp",
    "platform/emscripten/CCWebBatcher.cpp",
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
    "support/user_default/CCUserDefault.cpp",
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
    "GUI/CCEditBox/CCEditBoxImplEmscripten.cpp",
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
    "proj.emscripten/main.cpp",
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

def newest_mtime(obj_path):
    dep_path = os.path.splitext(obj_path)[0] + ".d"
    if not os.path.exists(obj_path):
        return False
    obj_m = os.path.getmtime(obj_path)
    if os.path.exists(dep_path):
        with open(dep_path, "r", encoding="utf-8", errors="ignore") as f:
            txt = f.read().replace("\\\n", " ")
        parts = txt.split(":", 1)
        if len(parts) == 2:
            for dep in parts[1].split():
                if os.path.exists(dep) and os.path.getmtime(dep) > obj_m:
                    return False
            return True
    return False

def compile_unit(task):
    compiler, src, obj, flags, env = task
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    if newest_mtime(obj) and os.path.getmtime(src) <= os.path.getmtime(obj):
        return ("skip", src)
    cmd = [compiler] + flags + ["-MMD", "-MF", os.path.splitext(obj)[0] + ".d", "-c", src, "-o", obj]
    res = subprocess.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if res.returncode != 0:
        out = res.stdout.decode(errors="ignore")
        err = res.stderr.decode(errors="ignore")
        raise RuntimeError(f"Compile failed for {src}:\n{out}\n{err}")
    return ("ok", src)

def make_archive(emar, lib_path, objs, env):
    os.makedirs(os.path.dirname(lib_path), exist_ok=True)
    if os.path.exists(lib_path):
        os.remove(lib_path)
    rsp_path = lib_path + ".rsp"
    with open(rsp_path, "w", encoding="utf-8") as f:
        for o in objs:
            f.write(o.replace("\\", "/") + "\n")
    res = subprocess.run([emar, "rcs", lib_path, f"@{rsp_path}"], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if res.returncode != 0:
        raise RuntimeError(f"Archive failed for {lib_path}:\n{res.stderr.decode(errors='ignore')}")

def stage_and_package_splits(env):
    merged_res = os.path.join(TOOLS, "merged_resources")
    pack_staging = os.path.join(TOOLS, "_pack_staging")
    file_packager = os.path.join(EMSDK, "upstream", "emscripten", "tools", "file_packager.py")

    if not os.path.isdir(merged_res):
        raise FileNotFoundError(f"Merged resources not found at {merged_res}")
    if not os.path.exists(file_packager):
        raise FileNotFoundError(f"file_packager.py not found at {file_packager}")

    if os.path.exists(pack_staging):
        shutil.rmtree(pack_staging)
    os.makedirs(pack_staging, exist_ok=True)

    # Remove old single .data or old split packs from DIST_WEB
    old_single = os.path.join(DIST_WEB, "NarutoSenki.data")
    if os.path.exists(old_single):
        os.remove(old_single)
    for old_f in glob.glob(os.path.join(DIST_WEB, "pack_*.data")) + glob.glob(os.path.join(DIST_WEB, "pack_*.js")):
        os.remove(old_f)

    # Collect all non-Audio files mapped to /lua/... or /Resources/...
    entries = []
    for root, _, files in os.walk(merged_res):
        rel_dir = os.path.relpath(root, merged_res)
        if rel_dir == "Audio" or rel_dir.startswith("Audio" + os.sep):
            continue
        for fn in sorted(files):
            src = os.path.join(root, fn)
            rel = os.path.relpath(src, merged_res)
            if rel == "lua" or rel.startswith("lua" + os.sep):
                vfs_rel = rel  # mounts at /lua/...
            else:
                vfs_rel = os.path.join("Resources", rel)  # mounts at /Resources/...
            entries.append((src, vfs_rel, os.path.getsize(src)))

    # Keep lua/ and core plists/fonts together in pack_1, then bin-pack <= 15 MiB per pack
    MAX_PACK_BYTES = 15 * 1024 * 1024
    def sort_key(item):
        _, vfs_rel, _ = item
        is_lua = vfs_rel.startswith("lua" + os.sep) or vfs_rel.startswith("lua/")
        return (0 if is_lua else 1, vfs_rel)
    entries.sort(key=sort_key)

    packs = []
    cur_pack = []
    cur_bytes = 0
    for item in entries:
        sz = item[2]
        if cur_pack and cur_bytes + sz > MAX_PACK_BYTES:
            packs.append(cur_pack)
            cur_pack = []
            cur_bytes = 0
        cur_pack.append(item)
        cur_bytes += sz
    if cur_pack:
        packs.append(cur_pack)

    pack_names = []
    for idx, items in enumerate(packs, 1):
        pname = f"pack_{idx}"
        pdir = os.path.join(pack_staging, pname)
        os.makedirs(pdir, exist_ok=True)
        for src, vfs_rel, _ in items:
            dst = os.path.join(pdir, vfs_rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copy2(src, dst)

        data_name = f"{pname}.data"
        js_name = f"{pname}.js"
        cmd = [
            sys.executable, file_packager,
            data_name,
            "--preload", f"{pdir}@/",
            f"--js-output={js_name}",
            "--no-node",
            "--quiet",
        ]
        res = subprocess.run(cmd, cwd=DIST_WEB, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if res.returncode != 0:
            raise RuntimeError(f"file_packager failed for {pname}:\n{res.stderr.decode(errors='ignore')}")
        sz_mb = os.path.getsize(os.path.join(DIST_WEB, data_name)) / (1024 * 1024)
        print(f"[pack] {pname}: {len(items)} files -> {data_name} ({sz_mb:.2f} MB)")
        if sz_mb >= 25.0:
            raise RuntimeError(f"{data_name} exceeds 25 MiB ({sz_mb:.2f} MB)!")
        pack_names.append(pname)

    manifest_path = os.path.join(DIST_WEB, "packs-manifest.json")
    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(pack_names, f, indent=2)
    return pack_names

def generate_audio_groups():
    merged_res = os.path.join(TOOLS, "merged_resources")
    ninja_dir = os.path.join(merged_res, "Unit", "Ninja")
    mon_dir = os.path.join(merged_res, "Unit", "Mon")
    re_audio = re.compile(r"Audio/[^\s<\"']+", re.IGNORECASE)
    re_ref = re.compile(r"<p[^>]*type=[\"']setMon[\"'][^>]*>([^<]+)</p>", re.IGNORECASE)

    def to_mp3_url(rel_aud):
        norm = rel_aud.strip().replace("\\", "/")
        for ext in (".ogg", ".wav", ".mp3"):
            if norm.lower().endswith(ext):
                norm = norm[:-len(ext)] + ".mp3"
                break
        else:
            norm += ".mp3"
        disk = os.path.join(DIST_WEB, "audio", norm.replace("/", os.sep))
        if os.path.exists(disk):
            return "./audio/" + norm
        return None

    groups = {}
    if os.path.isdir(ninja_dir):
        for hero in sorted(os.listdir(ninja_dir)):
            hdir = os.path.join(ninja_dir, hero)
            if not os.path.isdir(hdir):
                continue
            urls = []
            seen = set()
            xml_files = [os.path.join(hdir, f) for f in os.listdir(hdir) if f.endswith(".xml")]
            visited_xml = set()
            while xml_files:
                xf = xml_files.pop(0)
                if xf in visited_xml or not os.path.exists(xf):
                    continue
                visited_xml.add(xf)
                txt = open(xf, "r", encoding="utf-8", errors="ignore").read()
                for m in re_audio.findall(txt):
                    u = to_mp3_url(m)
                    if u and u not in seen:
                        seen.add(u)
                        urls.append(u)
                for mon in re_ref.findall(txt):
                    mp = os.path.join(mon_dir, f"{mon.strip()}.xml")
                    if os.path.exists(mp):
                        xml_files.append(mp)
            ougi_u = to_mp3_url(f"Audio/Ougis/{hero}_ougis.ogg")
            if ougi_u and ougi_u not in seen:
                seen.add(ougi_u)
                urls.append(ougi_u)
            if urls:
                groups[hero] = urls

    core_candidates = [
        "Audio/Menu/battle_start.mp3",
        "Audio/Menu/battle_start1.mp3",
        "Audio/Effect/poof.mp3",
        "Audio/Effect/poof2.mp3",
        "Audio/Effect/damage_n.mp3",
        "Audio/Effect/damage_l.mp3",
        "Audio/Effect/damage_c.mp3",
        "Audio/Effect/damage_o.mp3",
        "Audio/Effect/damage_k.mp3",
        "Audio/Effect/damage_i.mp3",
        "Audio/Effect/blade_damage.mp3",
        "Audio/Effect/blade_damage2.mp3",
        "Audio/Effect/bom.mp3",
        "Audio/Effect/tishen.mp3",
    ]
    core_urls = []
    for c in core_candidates:
        u = to_mp3_url(c)
        if u and u not in core_urls:
            core_urls.append(u)
    if len(core_urls) < 10:
        eff_dir = os.path.join(DIST_WEB, "audio", "Audio", "Effect")
        if os.path.isdir(eff_dir):
            for fn in sorted(os.listdir(eff_dir)):
                if fn.endswith(".mp3") and len(core_urls) < 14:
                    u = "./audio/Audio/Effect/" + fn
                    if u not in core_urls:
                        core_urls.append(u)
    groups["CoreHit"] = core_urls[:14]

    out_path = os.path.join(DIST_WEB, "audio-groups.json")
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(groups, f, ensure_ascii=False, separators=(",", ":"))
    print(f"[audio-groups] Built {len(groups)} groups (Madara={len(groups.get('Madara', []))}, CoreHit={len(groups.get('CoreHit', []))}).")


def main():
    emcc, emxx, emar, env = find_emsdk_env()
    os.makedirs(OBJ_ROOT, exist_ok=True)
    os.makedirs(DIST_WEB, exist_ok=True)

    cocos_inc = [
        f"-I{REPO}/cocos2dx",
        f"-I{REPO}/cocos2dx/include",
        f"-I{REPO}/cocos2dx/cocoa",
        f"-I{REPO}/cocos2dx/kazmath/include",
        f"-I{REPO}/cocos2dx/platform/emscripten",
        f"-I{REPO}/CocosDenshion/include",
        f"-I{REPO}/extensions",
        f"-I{REPO}/external",
    ]
    common_defs = [
        "-DNDEBUG",
        "-DCOCOS2D_DEBUG=0",
        "-DLUA_OK=0",
        "-DEMSCRIPTEN=1",
        "-DGL_GLEXT_PROTOTYPES=1",
        "-sUSE_ZLIB=1",
        "-sUSE_LIBPNG=1",
        "-fwasm-exceptions",
    ]
    c_flags = ["-O3", "-msimd128", "-Wall", "-Wno-sequence-point", "-Wno-deprecated-declarations", "-Wno-deprecated-pragma"] + common_defs + cocos_inc
    cxx_flags = ["-O3", "-msimd128", "-std=c++20", "-Wall", "-Wno-sequence-point", "-Wno-deprecated-declarations", "-Wno-overloaded-virtual", "-Wno-writable-strings", "-Wno-multichar", "-Wno-delete-non-virtual-dtor", "-Wno-inconsistent-missing-override", "-Wno-deprecated-pragma", "-Wno-deprecated-literal-operator"] + common_defs + cocos_inc

    # 1. Compile Lua 5.1.5
    lua_c_files = sorted(
        f for f in os.listdir(LUA_SRC)
        if f.endswith(".c") and f not in ("lua.c", "luac.c", "print.c")
    )
    lua_tasks = []
    lua_objs = []
    for f in lua_c_files:
        src = os.path.join(LUA_SRC, f)
        obj = os.path.join(OBJ_ROOT, "lua51", f + ".o")
        lua_objs.append(obj)
        lua_tasks.append((emcc, src, obj, ["-O3", "-msimd128", "-fwasm-exceptions", "-DLUA_USE_POSIX", f"-I{LUA_SRC}"], env))

    # 2. Compile SQLite3
    sqlite_src = os.path.join(REPO, "external", "sqlite3", "src", "sqlite3.c")
    sqlite_obj = os.path.join(OBJ_ROOT, "sqlite3", "sqlite3.c.o")
    sqlite_tasks = [(emcc, sqlite_src, sqlite_obj, ["-O3", "-msimd128", "-fwasm-exceptions", "-DSQLITE_THREADSAFE=0"], env)]

    # 3. Compile Cocos2d-x
    cocos_flags_c = c_flags + [f"-I{REPO}/extensions", f"-I{REPO}/extensions/GUI/CCControlExtension", f"-I{REPO}/extensions/Components"]
    cocos_flags_cxx = cxx_flags + [f"-I{REPO}/extensions", f"-I{REPO}/extensions/GUI/CCControlExtension", f"-I{REPO}/extensions/Components"]
    cocos_tasks = []
    cocos_objs = []
    for rel in COCOS2DX_SOURCES:
        src = os.path.join(REPO, "cocos2dx", rel)
        obj = os.path.join(OBJ_ROOT, "cocos2dx", rel + ".o")
        cocos_objs.append(obj)
        is_c = rel.endswith(".c")
        cocos_tasks.append((emcc if is_c else emxx, src, obj, cocos_flags_c if is_c else cocos_flags_cxx, env))

    # 4. Compile CocosDenshion
    denshion_src = os.path.join(REPO, "CocosDenshion", "emscripten", "SimpleAudioEngineEmscripten.cpp")
    denshion_obj = os.path.join(OBJ_ROOT, "denshion", "SimpleAudioEngineEmscripten.cpp.o")
    denshion_tasks = [(emxx, denshion_src, denshion_obj, cxx_flags + [f"-I{REPO}/CocosDenshion"], env)]

    # 5. Compile Extensions
    ext_inc = [
        f"-I{REPO}/extensions",
        f"-I{REPO}/extensions/GUI/CCControlExtension",
        f"-I{REPO}/extensions/GUI/CCEditBox",
        f"-I{REPO}/extensions/CocoStudio/Armature",
        f"-I{REPO}/extensions/CocoStudio/GUI",
    ]
    ext_tasks = []
    ext_objs = []
    for rel in EXTENSION_SOURCES:
        src = os.path.join(REPO, "extensions", rel)
        obj = os.path.join(OBJ_ROOT, "extensions", rel + ".o")
        ext_objs.append(obj)
        ext_tasks.append((emxx, src, obj, cxx_flags + ext_inc, env))

    # 6. Compile Lua bindings (using Lua 5.1.5 include dir FIRST!)
    lua_bind_inc = [
        f"-I{LUA_SRC}",
        f"-I{REPO}/scripting/lua",
        f"-I{REPO}/scripting/lua/tolua",
        f"-I{REPO}/scripting/lua/xxtea",
        f"-I{REPO}/scripting/lua/cocos2dx_support",
        f"-I{PROJ}/Classes",
        f"-I{PROJ}/Classes/Core",
        f"-I{REPO}/external/sqlite3/src",
    ]
    lua_bind_tasks = []
    lua_bind_objs = []
    for rel in LUA_BIND_SOURCES:
        src = os.path.join(REPO, "scripting", "lua", rel)
        obj = os.path.join(OBJ_ROOT, "cocoslua", rel + ".o")
        lua_bind_objs.append(obj)
        is_c = rel.endswith(".c")
        lua_bind_tasks.append((emcc if is_c else emxx, src, obj, (c_flags if is_c else cxx_flags) + lua_bind_inc, env))

    # 7. Compile NarutoSenki game sources
    game_inc = [
        f"-I{LUA_SRC}",
        f"-I{PROJ}",
        f"-I{PROJ}/Classes",
        f"-I{PROJ}/Classes/Core",
        f"-I{REPO}/scripting/lua/tolua",
        f"-I{REPO}/scripting/lua/cocos2dx_support",
        f"-I{REPO}/external/sqlite3/src",
    ]
    game_tasks = []
    game_objs = []
    for rel in GAME_SOURCES:
        src = os.path.join(PROJ, rel)
        obj = os.path.join(OBJ_ROOT, "game", rel + ".o")
        game_objs.append(obj)
        game_tasks.append((emxx, src, obj, cxx_flags + game_inc, env))

    all_tasks = lua_tasks + sqlite_tasks + cocos_tasks + denshion_tasks + ext_tasks + lua_bind_tasks + game_tasks
    print(f"Compiling {len(all_tasks)} translation units...")
    workers = min(8, (os.cpu_count() or 4))
    built = 0
    skipped = 0
    errors = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
        futures = [ex.submit(compile_unit, t) for t in all_tasks]
        for idx, fut in enumerate(concurrent.futures.as_completed(futures), 1):
            try:
                status, src = fut.result()
                if status == "ok":
                    built += 1
                else:
                    skipped += 1
            except Exception as e:
                errors.append(str(e))
            if idx % 25 == 0 or idx == len(all_tasks):
                print(f"Compile progress: {idx}/{len(all_tasks)} (built={built}, cached={skipped}, errors={len(errors)})")
    if errors:
        raise RuntimeError("\n\n".join(errors[:5]) + f"\n\n(Total failed files: {len(errors)})")

    print("Archiving static libraries...")
    lib_lua = os.path.join(OBJ_ROOT, "liblua51.a")
    lib_sql = os.path.join(OBJ_ROOT, "libsqlite3.a")
    lib_cc = os.path.join(OBJ_ROOT, "libcocos2d.a")
    lib_cd = os.path.join(OBJ_ROOT, "libcocosdenshion.a")
    lib_ext = os.path.join(OBJ_ROOT, "libextension.a")
    lib_cclua = os.path.join(OBJ_ROOT, "libcocoslua.a")

    make_archive(emar, lib_lua, lua_objs, env)
    make_archive(emar, lib_sql, [sqlite_obj], env)
    make_archive(emar, lib_cc, cocos_objs, env)
    make_archive(emar, lib_cd, [denshion_obj], env)
    make_archive(emar, lib_ext, ext_objs, env)
    make_archive(emar, lib_cclua, lua_bind_objs, env)

    print("Packaging merged assets into split < 16 MiB packs...")
    pack_names = stage_and_package_splits(env)
    generate_audio_groups()

    print("Linking WebAssembly binary...")
    out_js = os.path.join(DIST_WEB, "NarutoSenki.js")
    link_rsp = os.path.join(OBJ_ROOT, "link_args.rsp")
    link_args = [
        "-O3",
        "-msimd128",
        "-fwasm-exceptions",
        "-sUSE_ZLIB=1",
        "-sUSE_LIBPNG=1",
        "-sMIN_WEBGL_VERSION=1",
        "-sMAX_WEBGL_VERSION=2",
        "-sGL_UNSAFE_OPTS=1",
        "-sALLOW_MEMORY_GROWTH=1",
        "-sINITIAL_MEMORY=134217728",
        "-sSTACK_SIZE=5242880",
        "-sFORCE_FILESYSTEM=1",
        "-lidbfs.js",
        "-sNO_EXIT_RUNTIME=1",
        "-sEXPORTED_FUNCTIONS=_main,_ns_on_resize,_ns_on_touch,_malloc,_free",
        "-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS,IDBFS",
    ] + game_objs + [
        lib_cclua,
        lib_ext,
        lib_cd,
        lib_cc,
        lib_lua,
        lib_sql,
        "-o", out_js,
    ]
    with open(link_rsp, "w", encoding="utf-8") as f:
        for arg in link_args:
            s = arg.replace("\\", "/")
            if " " in s or "@" in s:
                f.write(f'"{s}"\n')
            else:
                f.write(s + "\n")

    res = subprocess.run([emxx, f"@{link_rsp}"], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    print(res.stdout.decode(errors="ignore"))
    if res.returncode != 0:
        print(res.stderr.decode(errors="ignore"), file=sys.stderr)
        raise RuntimeError("Link failed")

    for fname in ["NarutoSenki.js", "NarutoSenki.wasm"] + [f"{p}.data" for p in pack_names]:
        fpath = os.path.join(DIST_WEB, fname)
        size_mb = os.path.getsize(fpath) / (1024 * 1024)
        print(f"Artifact {fname}: {size_mb:.2f} MB")
        if os.path.getsize(fpath) >= 25 * 1024 * 1024:
            raise RuntimeError(f"{fname} exceeds 25 MiB!")

if __name__ == "__main__":
    main()
