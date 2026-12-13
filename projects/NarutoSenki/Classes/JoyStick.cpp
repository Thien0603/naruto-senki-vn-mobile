#include "JoyStick.h"
#include "HudLayer.h"

bool JoyStick::init()
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName("JoyStickBg.png");
	setAnchorPoint(Vec2(0, 0));

	_joyStickControl = Sprite::createWithSpriteFrameName("JoyStick.png");
	_joyStickControl->setAnchorPoint(Vec2(0, 0));

	_defaultPotion = Vec2(getContentSize().width / 2 - _joyStickControl->getContentSize().width / 2,
						  getContentSize().height / 2 - _joyStickControl->getContentSize().height / 2);

	_joyStickControl->setPosition(_defaultPotion);
	addChild(_joyStickControl);

	_isHeld = false;
	_hasDirection = false;
	_activeTouchId = -1;
	scheduleUpdate();

	return true;
}

void JoyStick::onEnter()
{
	Sprite::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

void JoyStick::onExit()
{
	Sprite::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

bool JoyStick::ccTouchBegan(Touch *touch, Event *event)
{
	if (_isHeld)
	{
		return false;
	}

	Vec2 curPoint = touch->getLocation();
	if (curPoint.x > winSize.width * 0.48f || curPoint.y > winSize.height * 0.62f)
	{
		return false;
	}

	_isHeld = true;
	_activeTouchId = touch->getID();

	Vec2 padCenter = getPosition() + Vec2(getContentSize().width * 0.5f, getContentSize().height * 0.5f);
	float distFromPad = (curPoint - padCenter).getLength();
	if (distFromPad <= getContentSize().width * 0.85f)
	{
		_touchOrigin = padCenter;
		if (distFromPad >= 6.0f && _delegate && !_delegate->_isAllButtonLocked)
		{
			updateDirectionForTouchLocation(touch);
		}
		else
		{
			_hasDirection = false;
		}
	}
	else
	{
		_touchOrigin = curPoint;
		_hasDirection = false;
	}

	return true;
}

void JoyStick::ccTouchMoved(Touch *touch, Event *event)
{
	if (!_isHeld || touch->getID() != _activeTouchId)
	{
		return;
	}
	if (_delegate && !_delegate->_isAllButtonLocked)
	{
		updateDirectionForTouchLocation(touch);
	}
}

void JoyStick::ccTouchEnded(Touch *touch, Event *event)
{
	if (!_isHeld || touch->getID() != _activeTouchId)
	{
		return;
	}
	_isHeld = false;
	_hasDirection = false;
	_activeTouchId = -1;
	_joyStickControl->setPosition(_defaultPotion);
	if (_delegate && !_delegate->_isAllButtonLocked)
	{
		_delegate->JoyStickRelease();
	}
}

void JoyStick::ccTouchCancelled(Touch *touch, Event *event)
{
	ccTouchEnded(touch, event);
}

void JoyStick::update(float dt)
{
	CC_UNUSED_PARAM(dt);
	if (_isHeld && _hasDirection && _delegate && !_delegate->_isAllButtonLocked)
	{
		_delegate->JoyStickUpdate(_direction);
	}
}

void JoyStick::updateDirectionForTouchLocation(Touch *touch)
{
	Vec2 curPoint = touch->getLocation();
	Vec2 sp = curPoint - _touchOrigin;
	float distance = sp.getLength();
	if (distance < 5.0f)
	{
		_hasDirection = false;
		_joyStickControl->setPosition(_defaultPotion);
		if (_delegate)
		{
			_delegate->JoyStickRelease();
		}
		return;
	}
	float radians = sp.getAngle();
	float degrees = -1 * CC_RADIANS_TO_DEGREES(radians);

	if (degrees <= 22.5 && degrees >= -22.5)
	{
		// right
		_direction = Vec2(1.0, 0.0);
	}
	else if (degrees > 22.5 && degrees < 67.5)
	{
		// bottom right
		_direction = Vec2(1.0, -1.0);
	}
	else if (degrees >= 67.5 && degrees <= 112.5)
	{
		// bottom
		_direction = Vec2(0.0, -1.0);
	}
	else if (degrees > 112.5 && degrees < 157.5)
	{
		// bottom left
		_direction = Vec2(-1.0, -1.0);
	}
	else if (degrees >= 157.5 || degrees <= -157.5)
	{
		// left
		_direction = Vec2(-1.0, 0.0);
	}
	else if (degrees < -22.5 && degrees > -67.5)
	{
		// top right
		_direction = Vec2(1.0, 1.0);
	}
	else if (degrees <= -67.5 && degrees >= -112.5)
	{
		// top
		_direction = Vec2(0.0, 1.0);
	}
	else if (degrees < -112.5 && degrees > -157.5)
	{
		// top left
		_direction = Vec2(-1.0, 1.0);
	};

	_hasDirection = true;
	updateJoyStick(distance, _direction);
	if (_delegate)
	{
		_delegate->JoyStickUpdate(_direction);
	}
}

void JoyStick::updateJoyStick(float distance, Vec2 direction)
{
	if (distance < 27.5)
	{
		_joyStickControl->setPosition(_defaultPotion + (direction * distance));
	} /*else if (distance > 96) {
		_joyStickControl->setPosition(_defaultPotion + (direction * 53));
	} */
	else
	{
		_joyStickControl->setPosition(_defaultPotion + (direction * 26.5f));
	}
}
