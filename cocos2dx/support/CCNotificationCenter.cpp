/****************************************************************************
Copyright (c) 2010-2012 cocos2d-x.org
Copyright (c) 2011      Erawppa
http://www.cocos2d-x.org

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
****************************************************************************/

#include "CCNotificationCenter.h"
#include "cocoa/CCArray.h"
#include "script_support/CCScriptSupport.h"
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

NS_CC_BEGIN

using ObserverList = std::vector<CCNotificationObserver*>;
using ObserverBuckets = std::unordered_map<std::string, ObserverList>;

static CCNotificationCenter *s_sharedNotifCenter = NULL;

CCNotificationCenter::CCNotificationCenter()
: m_observers(NULL)
, m_pObserverBuckets(new ObserverBuckets())
, m_scriptHandler(0)
{
}

CCNotificationCenter::~CCNotificationCenter()
{
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    if (buckets)
    {
        for (auto& kv : *buckets)
        {
            for (CCNotificationObserver* obs : kv.second)
            {
                CC_SAFE_RELEASE(obs);
            }
        }
        delete buckets;
        m_pObserverBuckets = NULL;
    }
    CC_SAFE_RELEASE(m_observers);
}

CCNotificationCenter *CCNotificationCenter::sharedNotificationCenter(void)
{
    if (!s_sharedNotifCenter)
    {
        s_sharedNotifCenter = new CCNotificationCenter;
    }
    return s_sharedNotifCenter;
}

void CCNotificationCenter::purgeNotificationCenter(void)
{
    CC_SAFE_RELEASE_NULL(s_sharedNotifCenter);
}

bool CCNotificationCenter::observerExisted(CCObject *target, const char *name)
{
    if (!name || !m_pObserverBuckets)
        return false;
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    auto it = buckets->find(name);
    if (it == buckets->end())
        return false;
    for (CCNotificationObserver* observer : it->second)
    {
        if (observer && observer->getTarget() == target)
            return true;
    }
    return false;
}

void CCNotificationCenter::addObserver(CCObject *target,
                                       SEL_CallFuncO selector,
                                       const char *name,
                                       CCObject *obj)
{
    if (!name || this->observerExisted(target, name))
        return;

    CCNotificationObserver *observer = new CCNotificationObserver(target, selector, name, obj);
    if (!observer)
        return;

    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    (*buckets)[name].push_back(observer);
}

void CCNotificationCenter::removeObserver(CCObject *target, const char *name)
{
    if (!name || !m_pObserverBuckets)
        return;
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    auto it = buckets->find(name);
    if (it == buckets->end())
        return;

    ObserverList& list = it->second;
    for (size_t i = 0; i < list.size(); ++i)
    {
        CCNotificationObserver* observer = list[i];
        if (observer && observer->getTarget() == target)
        {
            list.erase(list.begin() + i);
            observer->release();
            return;
        }
    }
}

int CCNotificationCenter::removeAllObservers(CCObject *target)
{
    if (!m_pObserverBuckets)
        return 0;
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    int removed = 0;
    for (auto& kv : *buckets)
    {
        ObserverList& list = kv.second;
        for (size_t i = list.size(); i > 0; --i)
        {
            CCNotificationObserver* observer = list[i - 1];
            if (observer && observer->getTarget() == target)
            {
                list.erase(list.begin() + (i - 1));
                observer->release();
                ++removed;
            }
        }
    }
    return removed;
}

void CCNotificationCenter::registerScriptObserver(CCObject *target, int handler, const char* name)
{
    if (!name || this->observerExisted(target, name))
        return;

    CCNotificationObserver *observer = new CCNotificationObserver(target, NULL, name, NULL);
    if (!observer)
        return;

    observer->setHandler(handler);
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    (*buckets)[name].push_back(observer);
}

void CCNotificationCenter::unregisterScriptObserver(CCObject *target, const char* name)
{
    if (!name || !m_pObserverBuckets)
        return;
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    auto it = buckets->find(name);
    if (it == buckets->end())
        return;

    ObserverList& list = it->second;
    for (size_t i = list.size(); i > 0; --i)
    {
        CCNotificationObserver* observer = list[i - 1];
        if (observer && observer->getTarget() == target)
        {
            list.erase(list.begin() + (i - 1));
            observer->release();
        }
    }
}

void CCNotificationCenter::postNotification(const char *name, CCObject *object)
{
    if (!name || !m_pObserverBuckets)
        return;
    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    auto it = buckets->find(name);
    if (it == buckets->end() || it->second.empty())
        return;

    std::vector<CCNotificationObserver*> snapshot;
    snapshot.reserve(it->second.size());
    for (CCNotificationObserver* observer : it->second)
    {
        if (observer)
        {
            observer->retain();
            snapshot.push_back(observer);
        }
    }

    for (CCNotificationObserver* observer : snapshot)
    {
        if (observer->getObject() == object || observer->getObject() == NULL || object == NULL)
        {
            if (0 != observer->getHandler())
            {
                CCScriptEngineProtocol* engine = CCScriptEngineManager::sharedManager()->getScriptEngine();
                engine->executeNotificationEvent(this, name);
            }
            else
            {
                observer->performSelector(object);
            }
        }
        observer->release();
    }
}

void CCNotificationCenter::postNotification(const char *name)
{
    this->postNotification(name, NULL);
}

int CCNotificationCenter::getObserverHandlerByName(const char* name)
{
    if (NULL == name || strlen(name) == 0 || !m_pObserverBuckets)
    {
        return -1;
    }

    ObserverBuckets* buckets = static_cast<ObserverBuckets*>(m_pObserverBuckets);
    auto it = buckets->find(name);
    if (it == buckets->end() || it->second.empty())
        return -1;

    for (CCNotificationObserver* observer : it->second)
    {
        if (observer)
            return observer->getHandler();
    }
    return -1;
}

////////////////////////////////////////////////////////////////////////////////
///
/// CCNotificationObserver
///
////////////////////////////////////////////////////////////////////////////////
CCNotificationObserver::CCNotificationObserver(CCObject *target,
                                               SEL_CallFuncO selector,
                                               const char *name,
                                               CCObject *obj)
{
    m_target = target;
    m_selector = selector;
    m_object = obj;

    m_name = new char[strlen(name)+1];
    memset(m_name,0,strlen(name)+1);

    string orig (name);
    orig.copy(m_name,strlen(name),0);
    m_nHandler = 0;
}

CCNotificationObserver::~CCNotificationObserver()
{
    CC_SAFE_DELETE_ARRAY(m_name);
}

void CCNotificationObserver::performSelector(CCObject *obj)
{
    if (m_target)
    {
        if (obj) {
            (m_target->*m_selector)(obj);
        } else {
            (m_target->*m_selector)(m_object);
        }
    }
}

CCObject *CCNotificationObserver::getTarget()
{
    return m_target;
}

SEL_CallFuncO CCNotificationObserver::getSelector()
{
    return m_selector;
}

char *CCNotificationObserver::getName()
{
    return m_name;
}

CCObject *CCNotificationObserver::getObject()
{
    return m_object;
}

int CCNotificationObserver::getHandler()
{
    return m_nHandler;
}

void CCNotificationObserver::setHandler(int var)
{
    m_nHandler = var;
}

NS_CC_END
