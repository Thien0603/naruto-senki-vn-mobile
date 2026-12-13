#include "StartMenu.h"
#include "UI/GameModeLayer.h"
#include "UI/ModeMenuButton.hpp"
#include "Constants/UiFlowKeys.hpp"

extern const GameData kDefaultGameData;

// const GameModeData &GameModeData::from(const char *path)
// {
//     GameModeData data = {}
//     return data;
// }

bool GameModeLayer::init()
{
	auto bgSprite = Sprite::create("red_bg.png");
	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -100);

	// menu bars
	auto menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	auto menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	auto modemenu_title = Sprite::createWithSpriteFrameName("startmenu_title.png");
	modemenu_title->setAnchorPoint(Vec2(0, 0));
	modemenu_title->setPosition(Vec2(2, winSize.height - modemenu_title->getContentSize().height - 2));
	addChild(modemenu_title, 3);

	initModeData();

	// 6 playable modes mapped cleanly to APK 1.0.7 card art (locked Boss & Deathmatch removed)
	const float cx = winSize.width * 0.5f - 10.0f;
	const float cy = winSize.height * 0.5f + 2.0f;

	struct ModeLayoutItem
	{
		GameMode mode;
		const char *img;
		float x;
		float y;
		float scale;
	};
	const ModeLayoutItem layout[] = {
		{GameMode::OneVsOne,         "GameMode/3.png", cx - 132.0f, cy + 68.0f, 0.72f},
		{GameMode::Classic,          "GameMode/4.png", cx - 132.0f, cy,         0.72f},
		{GameMode::FourVsFour,       "GameMode/5.png", cx - 132.0f, cy - 68.0f, 0.72f},
		{GameMode::HardCore_4Vs4,    "GameMode/6.png", cx,          cy,         0.76f},
		{GameMode::Clone,            "GameMode/2.png", cx + 132.0f, cy + 52.0f, 0.74f},
		{GameMode::RandomDeathmatch, "GameMode/1.png", cx + 132.0f, cy - 52.0f, 0.74f},
	};

	for (const auto &item : layout)
	{
		auto mode_btn = ModeMenuButton::create(item.img);
		mode_btn->mode = item.mode;
		mode_btn->setDelegate(this);
		mode_btn->setScale(item.scale);
		mode_btn->setPosition(Vec2(item.x, item.y));
		menuButtons[item.mode] = mode_btn;
		addChild(mode_btn);
	}

	menuLabel = CCLabelTTF::create("Chọn chế độ chơi (nhấn 2 lần để vào trận)", FONT_NAME, 12);
	menuLabel->setAnchorPoint(Vec2(0, 0));
	menuLabel->setPosition(Vec2(10, 4));
	menuLabel->setColor(ccc3(255, 224, 120));
	addChild(menuLabel, 5);

	// init return button
	auto return_img = MenuItemSprite::create(Sprite::create("UI/return_btn.png"), nullptr, nullptr, this, menu_selector(GameModeLayer::backToMenu));
	Menu *return_btn = Menu::create(return_img, nullptr);
	return_btn->setAnchorPoint(Vec2(1, 0.5f));
	return_btn->setPosition(winSize.width - 38, 65);
	addChild(return_btn, 5);

	return Layer::init();
}

void GameModeLayer::backToMenu(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");

	auto menuScene = Scene::create();
	auto menuLayer = StartMenu::create();
	menuScene->addChild(menuLayer);
	Director::sharedDirector()->replaceScene(TransitionFade::create(0.2f, menuScene));
}

void GameModeLayer::initModeData()
{
	// Vietnamese titles & descriptions for all 6 active modes
	modes[GameMode::OneVsOne] = {"Đấu 1 VS 1", "Đấu đơn tay đôi"};
	modes[GameMode::Classic] = {"Đấu 3 VS 3", "Chế độ Cổ điển"};
	modes[GameMode::FourVsFour] = {"Đấu 4 VS 4", "Đại chiến 8 nhẫn giả"};
	modes[GameMode::HardCore_4Vs4] = {"4 VS 4 Siêu Khó", "Tắt trang bị, thử thách cao"};
	modes[GameMode::Boss] = {"Chế độ Boss", ""};
	modes[GameMode::Clone] = {"Phân Thân (3 VS 3)", "Cả hai đội cùng một nhẫn giả"};
	modes[GameMode::Deathmatch] = {"Sinh Tử (3 VS 3)", ""};
	modes[GameMode::RandomDeathmatch] = {"Loạn Chiến Ngẫu Nhiên (3 VS 3)", "Tướng ngẫu nhiên"};

	modes[GameMode::Boss].isLocked = true;
	modes[GameMode::Deathmatch].isLocked = true;
}

bool GameModeLayer::pushMode(const GameModeData &data)
{
	return true;
}

void GameModeLayer::removeMode(const GameModeData &data)
{
}

void GameModeLayer::selectMode(GameMode mode)
{
	auto data = modes[(size_t)mode];
	string label = data.title;
	if (data.description.size() > 0)
	{
		label += " | ";
		label += data.description;
	}
	menuLabel->setString(label.c_str());

	if (setSelect(mode))
	{
		for (size_t i = 0; i < modes.size(); i++)
			modes.at(i).isLocked = true;
		CCLOG("Selected %s mode", data.title.c_str());

		s_GameMode = mode;
		bool enableCustomSelect = false;
		if (Cheats < kMaxCheats && (mode == GameMode::FourVsFour || mode == GameMode::HardCore_4Vs4))
		{
			enableCustomSelect = false;
		}
		else if (mode != GameMode::RandomDeathmatch && mode != GameMode::Clone)
		{
			enableCustomSelect = Cheats >= kMaxCheats;
		}

		// call lua global function StartMenu.enterSelectLayer
		auto pStack = get_luastack;
		auto state = pStack->getLuaState();
		lua_getglobal(state, UiFlowKeys::kEnterSelectLayer);
		pStack->pushInt(mode);
		pStack->pushBoolean(enableCustomSelect);
		pStack->executeFunction(2);

		auto handler = getGameModeHandler();
		handler->setOldCheats(Cheats);
		handler->init();
	}
}

bool GameModeLayer::setSelect(GameMode mode)
{
	auto &data = modes.at(mode);
	if (!data.isLocked && data.hasSelected)
		return true;

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).hasSelected = false;
	data.hasSelected = true;
	return false;
}
