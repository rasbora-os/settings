// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include <cmath>

#include "base/i18n.h"
#include "pages/input/availability.h"
#include "pages/input/compositorservice.h"
#include "ui/layout.h"
#include "ui/slider.h"
#include "widgets/card.h"
#include "widgets/listrow.h"
#include "widgets/metrics.h"
#include "widgets/rowcombobox.h"
#include "widgets/sections.h"
#include "widgets/sliderrow.h"
#include "window/page.h"
#include "window/pagelist.h"

using namespace cutefish;
using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace settings {

// libinput's speed runs from -1 to 1; eleven steps put its default in the
// middle.
static constexpr int kPointerSteps = 10;
// Ten steps doubling every third, from a quarter to twice libinput's speed;
// the default half is step 4.
static constexpr int kScrollSteps = 9;
static constexpr int kDefaultScrollStep = 3;
static constexpr double kDefaultScrollSpeed = 0.5;

namespace {

class TouchpadPage : public Page
{
public:
    explicit TouchpadPage(SettingsWindow& window)
        : Page(window, tr("Touchpad"))
        , m_touchpad("org.cutefish.Touchpad1")
    {
        m_deviceCard = content()->addChild<Card>(Card::Style::List);
        m_deviceCard->setName("touchpad:device");
        m_enabled = m_deviceCard->addChild<SwitchRow>(tr("Enable"));
        m_enabled->onToggled = [this](bool checked) { m_touchpad.call("setEnabled", checked); };
        m_disableWithMouse = m_deviceCard->addChild<SwitchRow>(tr("Disable when a mouse is connected"));
        m_disableWithMouse->onToggled = [this](bool checked) { m_touchpad.call("setDisableWithMouse", checked); };
        m_disableWhileTyping = m_deviceCard->addChild<SwitchRow>(tr("Disable while typing"));
        m_disableWhileTyping->onToggled = [this](bool checked) { m_touchpad.call("setDisableWhileTyping", checked); };

        m_gestureCard = content()->addChild<Card>(Card::Style::List);
        m_gestureCard->setName("touchpad:gestures");
        m_tapToClick = m_gestureCard->addChild<SwitchRow>(tr("Tap to click"));
        m_tapToClick->onToggled = [this](bool checked) { m_touchpad.call("setTapToClick", checked); };
        m_tapDragging = m_gestureCard->addChild<SwitchRow>(tr("Tap and drag"));
        m_tapDragging->setName("touchpad:tapDragging");
        m_tapDragging->onToggled = [this](bool checked) { m_touchpad.call("setTapDragging", checked); };
        m_secondaryClick = m_gestureCard->addChild<ComboRow>(tr("Secondary click"));
        m_secondaryClick->setName("touchpad:secondaryClick");
        m_secondaryClick->control()->setItems(
                std::vector<std::string>{tr("Two-finger press"), tr("Bottom-right corner press")});
        m_secondaryClick->control()->onActivated = [this](int index) {
            m_touchpad.call("setTwoFingerSecondaryClick", index == 0);
        };
        m_naturalScroll = m_gestureCard->addChild<SwitchRow>(tr("Natural scrolling"));
        m_naturalScroll->onToggled = [this](bool checked) { m_touchpad.call("setNaturalScroll", checked); };
        m_pointerSpeed = m_gestureCard->addChild<SliderRow>(tr("Pointer speed"));
        m_pointerSpeed->setRange(0, kPointerSteps);
        m_pointerSpeed->setStepSize(1);
        m_pointerSpeed->slider()->setSnapMode(Slider::SnapMode::SnapAlways);
        m_pointerSpeed->onMoved = [this](double value) {
            m_touchpad.call("setPointerAcceleration", std::round(value) * 2 / kPointerSteps - 1);
        };
        m_scrollSpeed = m_gestureCard->addChild<SliderRow>(tr("Scroll speed"));
        m_scrollSpeed->setName("touchpad:scrollSpeed");
        m_scrollSpeed->setRange(0, kScrollSteps);
        m_scrollSpeed->setStepSize(1);
        m_scrollSpeed->slider()->setSnapMode(Slider::SnapMode::SnapAlways);
        m_scrollSpeed->onMoved = [this](double value) {
            m_touchpad.call("setScrollSpeed",
                            kDefaultScrollSpeed * std::pow(2, (std::round(value) - kDefaultScrollStep) / 3));
        };

        m_swipeFingers = m_gestureCard->addChild<ComboRow>(tr("Swipe gestures"));
        m_swipeFingers->setName("touchpad:swipeFingers");
        m_swipeFingers->control()->setItems(std::vector<std::string>{tr("Three fingers"), tr("Four fingers")});
        m_swipeFingers->control()->onActivated = [this](int index) {
            m_touchpad.call("setSwipeFingers", int32_t(index == 0 ? 3 : 4));
        };

        // What the compositor's gestures do, as they cannot be found by looking.
        m_gestureList = content()->addChild<ColumnLayout>();
        m_gestureList->setName("touchpad:gestureList");
        m_gestureList->setSpacing(metrics::sectionLabelSpacing);
        m_gestureList->setLayoutHints({.fillWidth = true});
        m_gestureList->addChild<SectionLabel>(tr("Gestures"));
        Card* list = m_gestureList->addChild<Card>(Card::Style::List);
        m_switchDesks = list->addChild<InfoRow>(tr("Switch between desks"));
        m_switchDesks->setName("touchpad:gesture:desks");
        m_missionControl = list->addChild<InfoRow>(tr("Mission Control"));
        m_appExpose = list->addChild<InfoRow>(tr("App Exposé"));
        list->addChild<InfoRow>(tr("Launchpad"), tr("Pinch with your thumb and three fingers"));
        list->addChild<InfoRow>(tr("Show Desktop"), tr("Spread your thumb and three fingers"));

        m_changed = m_touchpad.changed.connect([this] { update(); });
        update();
    }

private:
    void update()
    {
        const bool available = m_touchpad.boolValue("available", false);
        const bool enabled = m_touchpad.boolValue("enabled", true);
        m_deviceCard->setEnabled(available);
        m_enabled->setChecked(enabled);
        m_disableWithMouse->setEnabled(enabled);
        m_disableWithMouse->setChecked(m_touchpad.boolValue("disableWithMouse", false));
        m_disableWhileTyping->setEnabled(enabled);
        m_disableWhileTyping->setChecked(m_touchpad.boolValue("disableWhileTyping", true));

        m_gestureCard->setEnabled(available && enabled);
        const bool tapToClick = m_touchpad.boolValue("tapToClick", false);
        m_tapToClick->setChecked(tapToClick);
        // Tap and drag starts with a tap, so it needs tapping on.
        m_tapDragging->setEnabled(tapToClick);
        m_tapDragging->setChecked(m_touchpad.boolValue("tapDragging", false));
        m_secondaryClick->setVisible(m_touchpad.boolValue("secondaryClickConfigurable", false));
        m_secondaryClick->control()->setCurrentIndex(m_touchpad.boolValue("twoFingerSecondaryClick", true) ? 0 : 1);
        m_naturalScroll->setChecked(m_touchpad.boolValue("naturalScroll", true));
        m_pointerSpeed->setValue(
                std::round((m_touchpad.doubleValue("pointerAcceleration", 0) + 1) * kPointerSteps / 2));
        const bool four = m_touchpad.intValue("swipeFingers", 3) == 4;
        m_swipeFingers->control()->setCurrentIndex(four ? 1 : 0);
        m_gestureList->setEnabled(available && enabled);
        m_switchDesks->setValue(four ? tr("Swipe left or right with four fingers")
                                     : tr("Swipe left or right with three fingers"));
        m_missionControl->setValue(four ? tr("Swipe up with four fingers") : tr("Swipe up with three fingers"));
        m_appExpose->setValue(four ? tr("Swipe down with four fingers") : tr("Swipe down with three fingers"));
        // The compositor's default: content under the fingers at 150%.
        m_scrollSpeed->setValue(std::round(
                kDefaultScrollStep + 3 * std::log2(m_touchpad.doubleValue("scrollSpeed", 0.5) / kDefaultScrollSpeed)));
    }

    CompositorService m_touchpad;
    base::Subscription m_changed;
    Card* m_deviceCard;
    SwitchRow* m_enabled;
    SwitchRow* m_disableWithMouse;
    SwitchRow* m_disableWhileTyping;
    Card* m_gestureCard;
    SwitchRow* m_tapToClick;
    SwitchRow* m_tapDragging;
    ComboRow* m_secondaryClick;
    SwitchRow* m_naturalScroll;
    SliderRow* m_pointerSpeed;
    SliderRow* m_scrollSpeed;
    ComboRow* m_swipeFingers;
    ColumnLayout* m_gestureList;
    InfoRow* m_switchDesks;
    InfoRow* m_missionControl;
    InfoRow* m_appExpose;
};

} // namespace

static const PageRegistration registration(
        "touchpad",
        [](SettingsWindow& window) -> std::unique_ptr<Page> { return std::make_unique<TouchpadPage>(window); },
        [](SettingsWindow&, AvailabilityCallback callback) {
            return answerOnce(CompositorService("org.cutefish.Touchpad1").boolValue("available", false),
                              std::move(callback));
        });

} // namespace settings
