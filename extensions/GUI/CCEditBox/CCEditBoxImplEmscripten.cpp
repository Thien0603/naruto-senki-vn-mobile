#include "CCEditBoxImpl.h"

#if (CC_TARGET_PLATFORM == CC_PLATFORM_EMSCRIPTEN)

#include "CCEditBox.h"

NS_CC_EXT_BEGIN

class CCEditBoxImplEmscripten : public CCEditBoxImpl
{
public:
    CCEditBoxImplEmscripten(CCEditBox* pEditText)
        : CCEditBoxImpl(pEditText)
        , m_pLabel(NULL)
        , m_pLabelPlaceHolder(NULL)
        , m_colText(ccWHITE)
        , m_colPlaceHolder(ccGRAY)
    {}

    virtual ~CCEditBoxImplEmscripten() {}

    virtual bool initWithSize(const CCSize& size) override
    {
        m_pLabel = CCLabelTTF::create("", "", size.height - 12);
        m_pLabel->setAnchorPoint(ccp(0, 0.5f));
        m_pLabel->setPosition(ccp(5, size.height / 2.0f));
        m_pLabel->setColor(m_colText);
        m_pEditBox->addChild(m_pLabel);

        m_pLabelPlaceHolder = CCLabelTTF::create("", "", size.height - 12);
        m_pLabelPlaceHolder->setAnchorPoint(ccp(0, 0.5f));
        m_pLabelPlaceHolder->setPosition(ccp(5, size.height / 2.0f));
        m_pLabelPlaceHolder->setVisible(false);
        m_pLabelPlaceHolder->setColor(m_colPlaceHolder);
        m_pEditBox->addChild(m_pLabelPlaceHolder);
        return true;
    }

    virtual void setFont(const char* pFontName, int fontSize) override
    {
        if (m_pLabel) { m_pLabel->setFontName(pFontName); m_pLabel->setFontSize(fontSize); }
        if (m_pLabelPlaceHolder) { m_pLabelPlaceHolder->setFontName(pFontName); m_pLabelPlaceHolder->setFontSize(fontSize); }
    }
    virtual void setFontColor(const ccColor3B& color) override { m_colText = color; if (m_pLabel) m_pLabel->setColor(color); }
    virtual void setPlaceholderFont(const char* pFontName, int fontSize) override
    {
        if (m_pLabelPlaceHolder) { m_pLabelPlaceHolder->setFontName(pFontName); m_pLabelPlaceHolder->setFontSize(fontSize); }
    }
    virtual void setPlaceholderFontColor(const ccColor3B& color) override { m_colPlaceHolder = color; if (m_pLabelPlaceHolder) m_pLabelPlaceHolder->setColor(color); }
    virtual void setInputMode(EditBoxInputMode) override {}
    virtual void setInputFlag(EditBoxInputFlag) override {}
    virtual void setMaxLength(int) override {}
    virtual int getMaxLength() override { return 0; }
    virtual void setReturnType(KeyboardReturnType) override {}
    virtual bool isEditing() override { return false; }
    virtual void setText(const char* pText) override
    {
        if (pText)
        {
            m_strText = pText;
            if (m_pLabel) m_pLabel->setString(m_strText.c_str());
            if (m_pLabelPlaceHolder) m_pLabelPlaceHolder->setVisible(m_strText.empty());
        }
    }
    virtual const char* getText(void) override { return m_strText.c_str(); }
    virtual void setPlaceHolder(const char* pText) override { if (pText && m_pLabelPlaceHolder) m_pLabelPlaceHolder->setString(pText); }
    virtual void setPosition(const CCPoint&) override {}
    virtual void setVisible(bool) override {}
    virtual void setContentSize(const CCSize&) override {}
    virtual void setAnchorPoint(const CCPoint&) override {}
    virtual void visit(void) override {}
    virtual void doAnimationWhenKeyboardMove(float, float) override {}
    virtual void openKeyboard() override {}
    virtual void closeKeyboard() override {}
    virtual void onEnter(void) override {}

private:
    CCLabelTTF* m_pLabel;
    CCLabelTTF* m_pLabelPlaceHolder;
    std::string m_strText;
    ccColor3B m_colText;
    ccColor3B m_colPlaceHolder;
};

CCEditBoxImpl* __createSystemEditBox(CCEditBox* pEditBox)
{
    return new CCEditBoxImplEmscripten(pEditBox);
}

NS_CC_EXT_END

#endif
