#include "Effect.h"
#include "CharacterBase.h"
#include "GameLayer.h"
#include <functional>
#include <unordered_map>
#include <unordered_set>

bool Effect::init(const string &name, CharacterBase *attacker)
{
	RETURN_FALSE_IF(!Sprite::init());

	at = attacker;
	if (!at)
		return false;

	auto runAnim = [&](const string &prefix, size_t frameCount, uint8_t fps, bool isLoop)
	{
		runAction(createEffectAnimation(prefix, frameCount, fps, isLoop));
	};

	// hit effects
	static const std::unordered_set<string> kHitMinor = {"n_hit", "b_hit"};
	static const std::unordered_set<string> kHitMajor = {"l_hit", "f_hit", "f2_hit", "c_hit", "o_hit", "o2_hit", "ob_hit", "ab_hit", "ac_hit", "ct_hit", "ts_hit", "s_hit"};
	static const std::unordered_set<string> kHitBlue = {"bl_hit", "bc_hit", "bf_hit", "sl_hit"};

	if (kHitMinor.count(name) > 0)
	{
		runAnim("red_damge_", 3, 14, false);
		setAnchorPoint(Vec2(0.5f, 0));
		setScale(0.6f);
		setPosition(Vec2(at->getPositionX() + rand() % 4, at->getPositionY() + rand() % 16));
		return true;
	}
	if (kHitMajor.count(name) > 0)
	{
		runAnim("red_damge_", 3, 14, false);
		setScale(0.8f);
		setAnchorPoint(Vec2(0.5f, 0));
		setPosition(at->getPosition());
		return true;
	}
	if (kHitBlue.count(name) > 0)
	{
		runAnim("blue_damge_", 3, 14, false);
		setScale(0.6f);
		setRotation(rand() % 30 + 10);
		setPosition(Vec2(at->getPositionX(), at->getPositionY() + at->getContentSize().height / 2));
		return true;
	}

	// categorized static registry (zero per-call heap allocations)
	using EffectInitFn = void (*)(Effect *, CharacterBase *);
	static const std::unordered_map<string, EffectInitFn> kEffectRegistry = {
		{"a_hit", [](Effect *e, CharacterBase *atk) { e->runAction(e->createEffectAnimation("bottom_damage_", 5, 20, false)); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(Vec2(atk->getPositionX() + 16, atk->getPositionY())); }},
		{"Kagura", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("Kagura_", 8, 10, false)); }},
		{"Hupo", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("Hupo_", 6, 10, false)); }},
		{"hp_restore", [](Effect *e, CharacterBase *atk) { auto seq = newSequence(e->createEffectAnimation("hp_restore_", 4, 5, false), CallFunc::create(std::bind(&CharacterBase::disableEffect, atk))); e->runAction(seq); }},
		{"speedUp", [](Effect *e, CharacterBase *atk) { auto seq = newSequence(e->createEffectAnimation("speedUp_", 4, 5, false), CallFunc::create(std::bind(&CharacterBase::disableEffect, atk))); e->runAction(seq); }},
		{"smk", [](Effect *e, CharacterBase *atk) { e->runAction(e->createEffectAnimation("smk_", 4, 10, false)); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(atk->getPosition()); if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice")) SimpleAudioEngine::sharedEngine()->playEffect("Audio/Effect/poof.ogg"); }},
		{"tishen", [](Effect *e, CharacterBase *atk) { e->runAction(e->createEffectAnimation("tishen_", 6, 10, false)); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(atk->getPosition()); }},
		{"stun", [](Effect *e, CharacterBase *atk) { e->runAction(e->createEffectAnimation("stun_", 4, 5, false)); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(Vec2(atk->getPositionX(), atk->getPositionY() + atk->getContentSize().height - 2)); }},
		{"DarkFlame", [](Effect *e, CharacterBase *atk) { e->runAction(e->createEffectAnimation("DarkFlame_Effect_", 4, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(atk->getPosition()); e->runAction(newSequence(DelayTime::create(2.8f), CallFunc::create(std::bind(&Effect::removeEffect, e)))); }},
		{"Bagua", [](Effect *e, CharacterBase *atk) { e->runAction(e->createEffectAnimation("Bagua_", 23, 10, false)); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(Vec2(atk->getPositionX() + 2, atk->getPositionY() - 52)); }},
		{"Kujiyose", [](Effect *e, CharacterBase *atk) { e->initWithSpriteFrameName("Kujiyose"); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(Vec2(atk->getPositionX(), atk->getPositionY() - e->getContentSize().height / 2)); e->runAction(newSequence(DelayTime::create(0.3f), CallFunc::create(std::bind(&Effect::removeEffect, e)))); }},
		{"kazi", [](Effect *e, CharacterBase *atk) { e->initWithSpriteFrameName("kazi"); e->setAnchorPoint(Vec2(0.5f, 0)); e->setPosition(Vec2(atk->getPositionX() + (atk->_isFlipped ? -32 : 32), atk->getPositionY() + atk->getContentSize().height / 2)); auto su = ScaleBy::create(0.1f, 1.2f); e->runAction(newSequence(su, su->reverse(), CallFunc::create(std::bind(&Effect::removeEffect, e)))); }},
		{"hBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("hBuff_Effect_", 3, 5, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"sBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("sBuff_Effect_", 10, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"hsBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("hsBuff_Effect_", 12, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"tBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("tBuff_Effect_", 12, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"dcBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("dcBuff_Effect_", 10, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"jdBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("jdBuff_Effect_", 8, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"bmBuff", [](Effect *e, CharacterBase *) { e->runAction(e->createEffectAnimation("bmBuff_Effect_", 8, 10, true)); e->setAnchorPoint(Vec2(0.5f, 0)); }},
		{"dhBuff", [](Effect *e, CharacterBase *) { for (int i = 0; i < 3; i++) { auto ef = Sprite::createWithSpriteFrameName("FireEffect_01"); ef->setAnchorPoint(Vec2(0.5f, 0)); ef->setPosition(i == 0 ? Vec2(10, 0) : (i == 1 ? Vec2(-10, 18) : Vec2(10, 34))); ef->runAction(e->createEffectAnimation("FireEffect_", 4, 10, true)); e->addChild(ef); } }},
	};

	// special aliases mapped before fallback
	if (name == "sharingan" || name == "sharingan2" || name == "sharingan3" || name == "sharingan4")
	{
		initWithSpriteFrameName(name.c_str());
		setPosition(Vec2(at->getPositionX() + (at->_isFlipped ? -32 : 32), at->getPositionY() + at->getContentSize().height));
		auto rt = RotateBy::create(0.3f, 180, 180);
		auto su = ScaleBy::create(0.2f, 1.6f);
		runAction(newSequence(rt, su, CallFunc::create(std::bind(&Effect::removeEffect, this))));
		return true;
	}
	if (name == "Hiraishin" || name == "Hiraishin2")
	{
		runAnim(name + "_Effect_", 3, 10, false);
		setAnchorPoint(Vec2(0.5f, 0));
		setPosition(at->getPosition());
		return true;
	}

	auto it = kEffectRegistry.find(name);
	if (it != kEffectRegistry.end())
	{
		it->second(this, at);
		return true;
	}

	CCLOG("[EffectRegistry] Create effect failed by name %s", name.c_str());
	return false;
}

FiniteTimeAction *Effect::createEffectAnimation(const string &file, size_t frameCount, uint8_t fps, bool isLoop)
{
	Vector<SpriteFrame *> spriteFrames(frameCount);

	for (size_t i = 1; i < frameCount + 1; i++)
	{
		auto frame = getSpriteFrame("{}{:02d}", file, i);
		spriteFrames.pushBack(frame);

		// NOTE: For cocos2d-x 2.x using SpriteBatchNode,
		// the sprite must be initialized before SpriteBatchNode::addChild
		// Otherwise you will get an empty texture error
		if (i == 1)
			initWithSpriteFrame(frame);
	}

	auto animation = Animation::createWithSpriteFrames(spriteFrames, 1.0 / fps);
	auto animAction = Animate::create(animation);

	if (isLoop)
	{
		return RepeatForever::create(animAction);
	}
	else
	{
		auto call = CallFunc::create(std::bind(&Effect::removeEffect, this));
		return newSequence(animAction, call);
	}
}

FiniteTimeAction *Effect::createFontAnimation()
{
	auto delay = DelayTime::create(0.3f);
	auto call = CallFunc::create(std::bind(&Effect::removeFontEffect, this));
	auto seq = newSequence(delay, call);
	return seq;
}

void Effect::removeEffect()
{
	if (at->damageEffectCount > 0)
	{
		at->damageEffectCount--;
	}
	stopAllActions();
	removeFromParent();
}

void Effect::removeFontEffect()
{
	stopAllActions();
	removeFromParent();
}

Effect *Effect::create(const string &szImage, CharacterBase *attacker)
{
	Effect *ef = new Effect();
	if (ef && ef->init(szImage, attacker))
	{
		ef->autorelease();
		return ef;
	}
	else
	{
		delete ef;
		return nullptr;
	}
}
