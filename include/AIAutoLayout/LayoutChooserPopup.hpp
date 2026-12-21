#pragma once

#include "AIAutoLayout/Layout.hpp"
#include <Geode/ui/Popup.hpp>

namespace aiauto {
class LayoutChooserPopup : public geode::Popup {
public:
    static LayoutChooserPopup* create(LayoutSet const& layouts);
protected:
    bool init(LayoutSet const& layouts);
    void onPrevious(cocos2d::CCObject*);
    void onNext(cocos2d::CCObject*);
    void onInsert(cocos2d::CCObject*);
    void refreshCandidate();
private:
    LayoutSet m_layouts;
    std::size_t m_index = 0;
    cocos2d::CCNode* m_preview = nullptr;
    cocos2d::CCLabelBMFont* m_info = nullptr;
    cocos2d::CCMenu* m_controls = nullptr;
    cocos2d::CCMenuItem* m_insertButton = nullptr;
};
}
