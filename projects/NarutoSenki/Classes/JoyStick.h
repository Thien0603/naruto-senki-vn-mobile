#pragma once
#include "Defines.h"

class HudLayer;

class JoyStick : public Sprite, public CCTouchDelegate
{
public:
	Vec2 _direction;
	Sprite *_joyStickControl;
	Vec2 _defaultPotion;
	bool _isHeld = false;
	bool _hasDirection = false;
	int _activeTouchId = -1;
	Vec2 _touchOrigin;

	bool init();
	void onEnter();
	void onExit();
	void update(float dt) override;

	void keyUpdate(float direction);
	void keyEnded(float direction);

	PROP(HudLayer *, _delegate, Delegate);

	CREATE_FUNC(JoyStick);

protected:
	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchMoved(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);
	void ccTouchCancelled(Touch *touch, Event *event) override;

	void updateDirectionForTouchLocation(Touch *touch);
	void updateJoyStick(float distance, Vec2 direction);
};
