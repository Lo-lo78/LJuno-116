// TEST117: MIDI Step Entry speech and computer-keyboard navigation update; audio unchanged.
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "SequencerStepAudition.h"
#include "GeneratedParameters.h"
#include "GeneratedPages.h"
#include "ParameterSearchKey.h"
#include "ParameterKeyboardTheme.h"
#include "ScreenReaderAnnouncer.h"
#include <BinaryData.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace
{

// Matches LSampler-24 TEST187: only real activation/deactivation actions
// count; Show/Hide changes just the visibility of an envelope.
enum class HostEnvelopeCommand { none, show, hide, toggle, activate, deactivate };
HostEnvelopeCommand classifyHostEnvelopeItem(const juce::String& original)
{
    auto label = original.toLowerCase().trim();
    if (label.isEmpty() || label.contains("all envelope") || label.contains("all automation")
        || label.contains("tutte") || label.contains("tutti")
        || label.contains("write") || label.contains("record") || label.contains("learn")
        || label.contains("mode") || label.contains("arm") || label.contains("modulation"))
        return HostEnvelopeCommand::none;
    label = label.replace("&", "").replace("...", "").trim();
    const bool envelope = label.contains("envelope") || label.contains("automation lane")
        || label.contains("automation track") || label.contains("automation for parameter")
        || label.contains("parameter automation") || label.contains("inviluppo")
        || label.contains("corsia di automazione") || label.contains("traccia di automazione")
        || label.contains("pista de automatizaci") || label.contains("courbe d'automation")
        || label.contains("automationsspur");
    if (!envelope) return HostEnvelopeCommand::none;
    if (label.startsWith("disable ") || label.startsWith("deactivate ") || label.startsWith("bypass ")
        || label.startsWith("disattiva ")) return HostEnvelopeCommand::deactivate;
    if (label.startsWith("enable ") || label.startsWith("activate ")
        || label.startsWith("attiva ")) return HostEnvelopeCommand::activate;
    if (label.startsWith("hide ") || label.startsWith("remove ")
        || label.startsWith("nascondi ") || label.startsWith("ocultar ")
        || label.startsWith("masquer ") || label.contains(" ausblenden"))
        return HostEnvelopeCommand::hide;
    if (label.startsWith("show ") || label.startsWith("display ")
        || label.startsWith("mostra ") || label.startsWith("visualizza ")
        || label.startsWith("mostrar ") || label.startsWith("afficher ")
        || label.contains(" anzeigen")) return HostEnvelopeCommand::show;
    if (label.startsWith("toggle ") || label.startsWith("commuta ")
        || label.startsWith("attiva/disattiva ")) return HostEnvelopeCommand::toggle;
    return HostEnvelopeCommand::none;
}

juce::File gridSettingsFile()
{
    auto directory = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Lo-lo78")
        .getChildFile ("LJuno-116");
    return directory.getChildFile ("settings.xml");
}

int loadGridRowsPreference()
{
    const auto file = gridSettingsFile();
    if (! file.existsAsFile())
        return 8;

    juce::XmlDocument document (file);
    if (auto xml = document.getDocumentElement())
        if (xml->hasTagName ("SETTINGS"))
            return juce::jmax (1, xml->getIntAttribute ("gridRows", 8));

    return 8;
}

void saveGridRowsPreference (int rows)
{
    const auto file = gridSettingsFile();
    file.getParentDirectory().createDirectory();

    std::unique_ptr<juce::XmlElement> xml;
    if (file.existsAsFile())
    {
        juce::XmlDocument document (file);
        xml = document.getDocumentElement();
    }

    if (xml == nullptr || ! xml->hasTagName ("SETTINGS"))
        xml = std::make_unique<juce::XmlElement> ("SETTINGS");

    xml->setAttribute ("gridRows", juce::jmax (1, rows));
    file.replaceWithText (xml->toString());
}
// Local accessibility preference, independent of APVTS and presets.
juce::String keyboardThemeAttribute (int pageIndex)
{
    return "keyboardTheme_" + juce::String (ljuno::generated::pages[pageIndex].name)
        .replaceCharacter (' ', '_');
}

bool loadKeyboardThemePreference (int pageIndex)
{
    const auto file = gridSettingsFile();
    if (file.existsAsFile())
    {
        juce::XmlDocument document (file);
        if (auto xml = document.getDocumentElement())
            if (xml->hasTagName ("SETTINGS"))
                return xml->getBoolAttribute (keyboardThemeAttribute (pageIndex), false);
    }
    return false;
}

bool saveKeyboardThemePreference (int pageIndex, bool keyboard)
{
    const auto file = gridSettingsFile();
    file.getParentDirectory().createDirectory();
    std::unique_ptr<juce::XmlElement> xml;
    if (file.existsAsFile())
    {
        juce::XmlDocument document (file);
        xml = document.getDocumentElement();
    }
    if (xml == nullptr || ! xml->hasTagName ("SETTINGS"))
        xml = std::make_unique<juce::XmlElement> ("SETTINGS");
    xml->setAttribute (keyboardThemeAttribute (pageIndex), keyboard);
    return file.replaceWithText (xml->toString());
}

// Only actual changes to the focused step should sound. A SequencerState
// revision also changes when navigating patterns, switching lanes or editing
// global configuration; those must NOT trigger a micro-audition.
bool audibleStepChanged (const ljuno::SequencerStep& a,
                         const ljuno::SequencerStep& b) noexcept
{
    if (a.note != b.note || a.lastActiveNote != b.lastActiveNote
        || a.length != b.length || a.lastNormalLength != b.lastNormalLength
        || a.velocity != b.velocity || a.repeat != b.repeat || a.shift != b.shift
        || a.parameterLockCount != b.parameterLockCount)
        return true;
    const int count = juce::jlimit (0, ljuno::SequencerStep::maximumParameterLocks,
                                    a.parameterLockCount);
    for (int index = 0; index < count; ++index)
    {
        const auto& x = a.parameterLocks[static_cast<size_t> (index)];
        const auto& y = b.parameterLocks[static_cast<size_t> (index)];
        if (x.sliderNumber != y.sliderNumber || x.value != y.value)
            return true;
    }
    return false;
}

constexpr int parameterListPageStep = 5;
constexpr int valuePageStep = 40;
constexpr int stepWidths[] { 1, 5, 10, 15, 20 };
constexpr auto ljunoVersion = "0.99.70";
constexpr auto ljunoReleaseDate = "22 December 2026";
constexpr auto ljunoProjectUrl = "https://github.com/Lo-lo78/LJuno-116";
constexpr auto ljunoContactEmail = "vmanolo301@gmail.com";
constexpr auto ljunoLicense = "GNU Affero General Public License v3 or later (AGPL-3.0-or-later)";
const juce::Identifier stepWidthState { "editorStepWidthIndex" };
const juce::Identifier selectedPageState { "editorSelectedPage" };
const juce::Identifier presetBrowserDirectoryState { "presetBrowserDirectory" };
const juce::Identifier presetBrowserSelectionState { "presetBrowserSelection" };
const juce::Identifier presetBrowserRowState { "presetBrowserRow" };
const juce::Identifier presetWritableDirectoryState { "presetWritableDirectory" };
constexpr int applicationMenuKeyCode = 0x5d; // Windows VK_APPS.
constexpr int applicationMenuExtendedKeyCode = 0x1005d; // JUCE marks extended Windows keys with 0x10000.
const juce::Identifier deletedValueCharacter { "deletedValueCharacter" };

juce::Identifier selectedParameterState (int pageIndex)
{
    return juce::Identifier ("editorSelectedParameterPage" + juce::String (pageIndex));
}

// Power-on colours 6 and 14 from the VIC-II palette, using the commonly
// documented PAL RGB conversion. The original signal was YUV, so no RGB pair
// can be universally exact across all CRTs.
const auto c64Blue = juce::Colour::fromRGB (0x50, 0x45, 0x9b);
const auto c64LightBlue = juce::Colour::fromRGB (0x88, 0x7e, 0xcb);

using ValueEditorShortcut = std::function<bool (const juce::KeyPress&, juce::Component*)>;

class ShortcutValueTextEditor final : public juce::TextEditor
{
public:
    ShortcutValueTextEditor (const juce::String& name, ValueEditorShortcut shortcutToUse)
        : juce::TextEditor (name), shortcut (std::move (shortcutToUse)) {}

    bool keyPressed (const juce::KeyPress& key) override
    {
        // This runs before TextEditor::keyPressed, which otherwise inserts
        // Alt+letters before a KeyListener can see the global shortcuts.
        if (key.getModifiers().isAltDown() && shortcut)
        {
            const auto keyCode = key.getKeyCode();
            const auto isValueNavigation = keyCode == juce::KeyPress::upKey
                                        || keyCode == juce::KeyPress::downKey
                                        || keyCode == juce::KeyPress::leftKey
                                        || keyCode == juce::KeyPress::rightKey
                                        || keyCode == juce::KeyPress::pageUpKey
                                        || keyCode == juce::KeyPress::pageDownKey
                                        || keyCode == juce::KeyPress::homeKey
                                        || keyCode == juce::KeyPress::endKey;
            const auto updatesValue = isValueNavigation
                                   && keyCode != juce::KeyPress::leftKey
                                   && keyCode != juce::KeyPress::rightKey;
            const juce::Component::SafePointer<ShortcutValueTextEditor> safeThis (this);
            const auto descriptionBefore = getDescription();
            if (shortcut (key, this))
            {
                if (updatesValue && safeThis != nullptr)
                    if (auto* slider = safeThis->findParentComponentOfClass<juce::Slider>())
                    {
                        safeThis->setText (slider->getTextFromValue (slider->getValue()), false);
                        safeThis->selectAll();
                    }
                if (safeThis != nullptr && safeThis->getDescription().isNotEmpty()
                    && (isValueNavigation
                        || safeThis->getDescription() != descriptionBefore))
                    ljuno::announceToActiveScreenReader (*safeThis,
                                                         safeThis->getDescription());
                return true;
            }
        }

        const auto valueSlider = findParentComponentOfClass<juce::Slider>();
        const auto valueBefore = valueSlider != nullptr ? valueSlider->getValue() : 0.0;
        const auto safeNumeric = juce::Component::SafePointer<ShortcutValueTextEditor> (this);
        // Hand both directions of Tab (and Ctrl+Tab) to the parent editor.
        // A temporary numeric TextEditor would otherwise consume the shortcut
        // before the custom four-stop focus cycle or page switch sees it.
        if ((key.getKeyCode() == juce::KeyPress::returnKey
             || key.getKeyCode() == juce::KeyPress::escapeKey
             || key.getKeyCode() == juce::KeyPress::tabKey
             || key.getModifiers().isCtrlDown()
             || key.getModifiers().isCommandDown()
             || ljuno::shortcuts::isFunctionKey (key.getKeyCode()))
            && shortcut)
            if (shortcut (key, this))
            {
                if (safeNumeric == nullptr) return true;
                if (auto* slider = safeNumeric->findParentComponentOfClass<juce::Slider>())
                    if (slider->getValue() != valueBefore)
                    {
                        safeNumeric->setText (slider->getTextFromValue (slider->getValue()), false);
                        safeNumeric->selectAll();
                    }
                // Ctrl+Shift+A is announced from this numeric field once
                // the scoped shortcut callback has finished updating UIA.
                if (key.getModifiers().isCtrlDown() && key.getModifiers().isShiftDown()
                    && getDescription().isNotEmpty())
                    ljuno::announceToActiveScreenReader (*this, getDescription());
                return true;
            }

        const auto keyCode = key.getKeyCode();
        const auto character = key.getTextCharacter();
        const auto modifiers = key.getModifiers();
        const auto isNumericInput = ! modifiers.isAltDown() && ! modifiers.isCtrlDown()
                                 && ! modifiers.isCommandDown()
                                 && (juce::CharacterFunctions::isDigit (character)
                                     || character == '.');

        if (keyCode == juce::KeyPress::backspaceKey)
        {
            juce::juce_wchar deleted = 0;
            const auto selectedRange = getHighlightedRegion();
            if (! selectedRange.isEmpty())
            {
                const auto selectedText = getTextInRange (selectedRange);
                if (selectedText.isNotEmpty())
                    deleted = selectedText.getLastCharacter();
            }
            else if (getCaretPosition() > 0)
            {
                const auto beforeCaret = getTextInRange (
                    { getCaretPosition() - 1, getCaretPosition() });
                if (beforeCaret.isNotEmpty())
                    deleted = beforeCaret.getLastCharacter();
            }

            const auto handled = juce::TextEditor::keyPressed (key);
            if (deleted != 0 && shortcut)
            {
                getProperties().set (deletedValueCharacter,
                                     juce::String::charToString (deleted));
                shortcut (key, this);
                getProperties().remove (deletedValueCharacter);
                if (getDescription().isNotEmpty())
                    ljuno::announceToActiveScreenReader (*this, getDescription());
            }
            return handled;
        }

        const auto handled = juce::TextEditor::keyPressed (key);
        if (isNumericInput && shortcut)
        {
            shortcut (key, this);
            if (getDescription().isNotEmpty())
                ljuno::announceToActiveScreenReader (*this, getDescription());
        }
        return handled;
    }

private:
    ValueEditorShortcut shortcut;
};

class ShortcutSliderLabel final : public juce::Label
{
public:
    explicit ShortcutSliderLabel (ValueEditorShortcut shortcutToUse)
        : shortcut (std::move (shortcutToUse)) {}

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}

    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
    {
        return createIgnoredAccessibilityHandler (*this);
    }

protected:
    juce::TextEditor* createEditorComponent() override
    {
        auto* textEditor = new ShortcutValueTextEditor (getName(), shortcut);
        textEditor->setInputRestrictions (0, "0123456789.");
        textEditor->applyFontToAllText (getLookAndFeel().getLabelFont (*this));
        textEditor->setColour (juce::TextEditor::textColourId,
                           findColour (juce::TextEditor::textColourId));
        textEditor->setColour (juce::TextEditor::backgroundColourId,
                           findColour (juce::TextEditor::backgroundColourId));
        textEditor->setColour (juce::TextEditor::outlineColourId,
                           findColour (juce::TextEditor::outlineColourId));
        textEditor->setColour (juce::TextEditor::highlightColourId,
                           findColour (juce::TextEditor::highlightColourId));
        return textEditor;
    }

private:
    ValueEditorShortcut shortcut;
};

juce::Font c64Font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

class C64LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    explicit C64LookAndFeel (ValueEditorShortcut shortcutToUse,
                             juce::String popupWindowTitleToUse = {})
        : valueEditorShortcut (std::move (shortcutToUse)),
          popupWindowTitle (std::move (popupWindowTitleToUse))
    {
        setColour (juce::TextButton::buttonColourId, c64Blue);
        setColour (juce::TextButton::buttonOnColourId, c64LightBlue);
        setColour (juce::TextButton::textColourOffId, c64LightBlue);
        setColour (juce::TextButton::textColourOnId, c64Blue);

        setColour (juce::ComboBox::backgroundColourId, c64Blue);
        setColour (juce::ComboBox::textColourId, c64LightBlue);
        setColour (juce::ComboBox::outlineColourId, c64LightBlue);
        setColour (juce::ComboBox::buttonColourId, c64Blue);
        setColour (juce::ComboBox::arrowColourId, c64LightBlue);
        setColour (juce::ComboBox::focusedOutlineColourId, c64LightBlue);

        setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, c64LightBlue);
        setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::backgroundWhenEditingColourId, c64Blue);
        setColour (juce::Label::textWhenEditingColourId, c64LightBlue);
        setColour (juce::Label::outlineWhenEditingColourId, c64LightBlue);

        setColour (juce::Slider::backgroundColourId, c64Blue);
        setColour (juce::Slider::trackColourId, c64LightBlue);
        setColour (juce::Slider::thumbColourId, c64LightBlue);
        setColour (juce::Slider::textBoxTextColourId, c64LightBlue);
        setColour (juce::Slider::textBoxBackgroundColourId, c64Blue);
        setColour (juce::Slider::textBoxHighlightColourId, c64LightBlue);
        setColour (juce::Slider::textBoxOutlineColourId, c64LightBlue);

        setColour (juce::ListBox::backgroundColourId, c64Blue);
        setColour (juce::ListBox::outlineColourId, c64LightBlue);
        setColour (juce::ListBox::textColourId, c64LightBlue);

        setColour (juce::PopupMenu::backgroundColourId, c64Blue);
        setColour (juce::PopupMenu::textColourId, c64LightBlue);
        setColour (juce::PopupMenu::headerTextColourId, c64LightBlue);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, c64LightBlue);
        setColour (juce::PopupMenu::highlightedTextColourId, c64Blue);

        setColour (juce::TextEditor::backgroundColourId, c64Blue);
        setColour (juce::TextEditor::textColourId, c64LightBlue);
        setColour (juce::TextEditor::highlightColourId, c64LightBlue);
        setColour (juce::TextEditor::highlightedTextColourId, c64Blue);
        setColour (juce::TextEditor::outlineColourId, c64LightBlue);
        setColour (juce::TextEditor::focusedOutlineColourId, c64LightBlue);
        setColour (juce::CaretComponent::caretColourId, c64LightBlue);
        setColour (juce::ScrollBar::backgroundColourId, c64Blue);
        setColour (juce::ScrollBar::thumbColourId, c64LightBlue);
        setColour (juce::ScrollBar::trackColourId, c64Blue);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int height) override
    {
        return c64Font (juce::jlimit (13.0f, 17.0f, height * 0.43f), true);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return c64Font (16.0f, true); }
    juce::Font getLabelFont (juce::Label& label) override
    {
        if (label.getFont().getHeight() > 20.0f)
            return label.getFont();
        return c64Font (16.0f, true);
    }
    juce::Font getPopupMenuFont() override { return c64Font (16.0f, true); }

    void preparePopupMenuWindow (juce::Component& window) override
    {
        juce::LookAndFeel_V4::preparePopupMenuWindow (window);

        if (popupWindowTitle.isNotEmpty())
        {
            // PopupMenu otherwise exposes the host/plugin window title to UIA.
            // Give this particular popup a useful, role-independent name.
            window.setName (popupWindowTitle);
            window.setTitle (popupWindowTitle);
        }
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* label = new ShortcutSliderLabel (valueEditorShortcut);
        label->setJustificationType (juce::Justification::centred);
        label->setKeyboardType (juce::TextInputTarget::decimalKeyboard);
        label->setColour (juce::Label::textColourId,
                          slider.findColour (juce::Slider::textBoxTextColourId));
        label->setColour (juce::Label::backgroundColourId,
                          slider.findColour (juce::Slider::textBoxBackgroundColourId));
        label->setColour (juce::Label::outlineColourId,
                          slider.findColour (juce::Slider::textBoxOutlineColourId));
        label->setColour (juce::TextEditor::textColourId,
                          slider.findColour (juce::Slider::textBoxTextColourId));
        label->setColour (juce::TextEditor::backgroundColourId,
                          slider.findColour (juce::Slider::textBoxBackgroundColourId));
        label->setColour (juce::TextEditor::outlineColourId,
                          slider.findColour (juce::Slider::textBoxOutlineColourId));
        label->setColour (juce::TextEditor::highlightColourId,
                          slider.findColour (juce::Slider::textBoxHighlightColourId));
        return label;
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool highlighted, bool down) override
    {
        const auto inverse = highlighted || down || button.hasKeyboardFocus (false);
        g.setColour ((inverse ? c64LightBlue : c64Blue)
                         .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.45f));
        g.fillRect (button.getLocalBounds());
        g.setColour ((inverse ? c64Blue : c64LightBlue)
                         .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.45f));
        g.drawRect (button.getLocalBounds(), inverse ? 3 : 2);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool highlighted, bool down) override
    {
        const auto inverse = highlighted || down || button.hasKeyboardFocus (false);
        g.setFont (getTextButtonFont (button, button.getHeight()));
        g.setColour ((inverse ? c64Blue : c64LightBlue)
                         .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.45f));
        g.drawFittedText (button.getButtonText().toUpperCase(),
                          button.getLocalBounds().reduced (6, 2),
                          juce::Justification::centred, 1, 0.85f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool down,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override
    {
        const auto focused = box.hasKeyboardFocus (true);
        g.setColour (down ? c64LightBlue : c64Blue);
        g.fillRect (0, 0, width, height);
        g.setColour (down ? c64Blue : c64LightBlue);
        g.drawRect (0, 0, width, height, focused ? 3 : 2);
        g.drawLine (static_cast<float> (buttonX), 2.0f,
                    static_cast<float> (buttonX), static_cast<float> (height - 2), 2.0f);

        juce::Path arrow;
        const auto cx = buttonX + buttonW * 0.5f;
        const auto cy = buttonY + buttonH * 0.52f;
        arrow.addTriangle (cx - 6.0f, cy - 3.0f,
                           cx + 6.0f, cy - 3.0f,
                           cx, cy + 5.0f);
        g.fillPath (arrow);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float,
                           juce::Slider::SliderStyle style,
                           juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearHorizontal
            && style != juce::Slider::LinearBar)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
                                              0.0f, 0.0f, style, slider);
            return;
        }

        const auto track = juce::Rectangle<float> (static_cast<float> (x),
                                                    y + height * 0.36f,
                                                    static_cast<float> (width),
                                                    juce::jmax (8.0f, height * 0.28f));
        g.setColour (c64Blue);
        g.fillRect (track);
        g.setColour (c64LightBlue);
        g.drawRect (track, 2.0f);
        g.fillRect (track.withRight (juce::jlimit (track.getX(), track.getRight(), sliderPos)));

        const auto thumb = juce::Rectangle<float> (12.0f, height * 0.72f)
                               .withCentre ({ sliderPos, y + height * 0.5f });
        g.setColour (c64LightBlue);
        g.fillRect (thumb);
        g.setColour (c64Blue);
        g.drawRect (thumb.reduced (3.0f), 1.0f);
    }

private:
    ValueEditorShortcut valueEditorShortcut;
    juce::String popupWindowTitle;
};

}

LJuno116AudioProcessorEditor::LJuno116AudioProcessorEditor (LJuno116AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    gridRowsPerColumn = loadGridRowsPreference();
    shortcutSettings = ljuno::shortcuts::Settings::load();
    shortcutSettings.publishMidi (processor.midiCommandRouter);
    c64LookAndFeel = std::make_unique<C64LookAndFeel> (
        [this] (const juce::KeyPress& key, juce::Component* source)
        {
            const juce::ScopedValueSetter shortcutScope (valueTextEditorShortcutActive, true);
            const juce::ScopedValueSetter sourceScope (valueTextEditorAnnouncementSource, source);
            return keyPressed (key, source);
        });
    helpMenuLookAndFeel = std::make_unique<C64LookAndFeel> (
        ValueEditorShortcut {}, "Choose Help language");
    presetMenuLookAndFeel = std::make_unique<C64LookAndFeel> (
        ValueEditorShortcut {}, "Preset actions");
    setLookAndFeel (c64LookAndFeel.get());

    title.setText ("**** LJUNO-116 SYNTHESIZER ****", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setFont (c64Font (22.0f, true));
    title.setAccessible (false);
    addAndMakeVisible (title);

    for (int i = 0; i < static_cast<int> (std::size (ljuno::generated::pages)); ++i)
        pageSelector.addItem (ljuno::generated::pages[static_cast<size_t> (i)].name, i + 1);
    const auto pageCount = static_cast<int> (std::size (ljuno::generated::pages));
    const auto rememberedPage = juce::jlimit (0, pageCount - 1,
        static_cast<int> (processor.parameters.state.getProperty (selectedPageState, 0)));
    pageSelector.setSelectedId (rememberedPage + 1, juce::dontSendNotification);
    pageSelector.setLineReadingMode();
    pageSelector.onChange = [this]
    {
        const auto previousPage = displayedPageIndex;
        updateParameterList();
        // The native ComboBox already announces the selected section name.
        if (displayedPageIndex != previousPage && parameterSelector.isKeyboardTheme())
            announceMessage ("Keyboard");
    };
    pageSelector.setExplicitFocusOrder (1);
    addAndMakeVisible (pageSelector);

    // Keep normal parameter-grid navigation concise. The custom ComboBox
    // adds Alt+L whenever keyboard focus enters the grid and key handling below
    // clears it before navigation so it is not repeated for every parameter.
    parameterSelector.setAutomationKeyHandler ([this] (const juce::KeyPress& k)
    {
        return handleMappedControlShortcut (k, parameterSelector);
    });
    parameterSelector.setLineReadingMode();
    parameterSelector.setTextWhenNothingSelected ("Select a parameter");
    parameterSelector.setExplicitFocusOrder (2);
    parameterSelector.onChange = [this] { selectParameter(); };
    addAndMakeVisible (parameterSelector);

    parameterValue.setAutomationKeyHandler ([this] (const juce::KeyPress& k)
    {
        return handleMappedControlShortcut (k, parameterValue);
    });
    parameterValue.setSliderStyle (juce::Slider::LinearHorizontal);
    parameterValue.setTextBoxStyle (juce::Slider::TextBoxRight, false, 150, 32);
    // Slider constructs its label before this editor has a parent LookAndFeel.
    // Assign explicitly so that the label and its TextEditor are rebuilt using
    // ShortcutSliderLabel rather than JUCE's consuming default editor.
    parameterValue.setLookAndFeel (c64LookAndFeel.get());
    parameterValue.setParameterAccessibilityName ("Parameter value");
    parameterValue.setWantsKeyboardFocus (true);
    parameterValue.setExplicitFocusOrder (3);
    parameterValue.onValueChange = [this]
    {
        updateCurrentParameterLabel();

        const auto index = parameterSelector.getSelectedItemIndex();
        if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
            return;

        const auto catalogIndex = visibleParameterIndices[static_cast<std::size_t> (index)];
        const auto& descriptor = ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)];
        const auto changedId = juce::String (descriptor.id);
        if (changedId != "slider100" && changedId != "slider140")
            return;

        auto delayMode = processor.parameters.getRawParameterValue ("slider100") != nullptr
            ? juce::jlimit (0, 2, juce::roundToInt (
                processor.parameters.getRawParameterValue ("slider100")->load()))
            : 0;
        auto reverbMode = processor.parameters.getRawParameterValue ("slider140") != nullptr
            ? juce::jlimit (0, 6, juce::roundToInt (
                processor.parameters.getRawParameterValue ("slider140")->load()))
            : 0;

        // The SliderAttachment may publish the APVTS value just after the
        // Slider's own onValueChange callback. Use the value the user has just
        // selected for the engine selector so we never miss the refresh by
        // comparing against one stale APVTS sample.
        if (changedId == "slider100")
            delayMode = juce::jlimit (0, 2, juce::roundToInt (parameterValue.getValue()));
        else if (changedId == "slider140")
            reverbMode = juce::jlimit (0, 6, juce::roundToInt (parameterValue.getValue()));
        if ((delayMode == displayedDelayMode && reverbMode == displayedReverbMode)
            || effectParameterRefreshPending)
            return;

        effectParameterRefreshPending = true;
        const auto restoreValueFocus = parameterValue.hasKeyboardFocus (true);
        const auto restoreParameterFocus = parameterSelector.hasKeyboardFocus (true);
        juce::Component::SafePointer<LJuno116AudioProcessorEditor> safeThis (this);
        juce::MessageManager::callAsync ([safeThis, restoreValueFocus, restoreParameterFocus]
        {
            if (safeThis == nullptr)
                return;

            safeThis->effectParameterRefreshPending = false;
            safeThis->updateParameterList();

            // Delay/Reverb engine changes alter the FX parameter grid itself.
            // Notify accessibility clients explicitly. updateParameterList()
            // restores the selected parameter by stable parameter ID rather
            // than by its old row, so the cursor follows the parameter when
            // controls are inserted or removed around it.
            if (auto* handler = safeThis->parameterSelector.getAccessibilityHandler())
                handler->notifyAccessibilityEvent (juce::AccessibilityEvent::structureChanged);

            // Preserve the user's editing context as well as the selected
            // parameter. If the value slider owned focus, keep editing the
            // same parameter; if the parameter grid owned focus, stay there.
            // Fall back to the grid for any unusual programmatic change.
            auto* focusTarget = restoreValueFocus
                ? static_cast<juce::Component*> (&safeThis->parameterValue)
                : static_cast<juce::Component*> (&safeThis->parameterSelector);
            if (! restoreValueFocus && ! restoreParameterFocus)
                focusTarget = &safeThis->parameterSelector;

            safeThis->parameterValue.hideTextBox (false);
            juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
            focusTarget->grabKeyboardFocus();
            if (auto* handler = focusTarget->getAccessibilityHandler())
                handler->grabFocus();
        });
    };
    addAndMakeVisible (parameterValue);

    // The main Tab cycle is Grid -> Value -> numeric Editor -> Edit Shortcuts -> Grid.
    // The Sequencer, Reset, Initialize, Browser, Save, Help and About remain
    // clickable but are reached by their Alt shortcuts, not Tab/Shift+Tab.
    sequencerButton.setButtonText ("Sequencer step editor");
    sequencerButton.setWantsKeyboardFocus (false);
    sequencerButton.setExplicitFocusOrder (5);
    sequencerButton.onClick = [this] { openSequencerEditor(); };
    addAndMakeVisible (sequencerButton);

    resetParameter.setWantsKeyboardFocus (false);
    resetParameter.setExplicitFocusOrder (6);
    resetParameter.onClick = [this] { resetSelectedParameter(); };
    addAndMakeVisible (resetParameter);

    initializeSynth.setWantsKeyboardFocus (false);
    initializeSynth.setExplicitFocusOrder (7);
    initializeSynth.onClick = [this] { initializeAllParameters(); };
    addAndMakeVisible (initializeSynth);

    // Previous/Next preset remain keyboard commands (Alt+- / Alt++) but are no
    // longer exposed as buttons. This keeps the main UI and Tab order compact.
    previousPreset.onClick = [this] { changePreset (-1); };
    previousPreset.setWantsKeyboardFocus (false);
    previousPreset.setAccessible (false);

    nextPreset.onClick = [this] { changePreset (1); };
    nextPreset.setWantsKeyboardFocus (false);
    nextPreset.setAccessible (false);

    loadPreset.setWantsKeyboardFocus (false);
    loadPreset.setExplicitFocusOrder (8);
    loadPreset.onClick = [this] { togglePresetBrowser(); };
    addAndMakeVisible (loadPreset);

    savePreset.setWantsKeyboardFocus (false);
    savePreset.setExplicitFocusOrder (9);
    savePreset.onClick = [this] { showPresetSave(); };
    addAndMakeVisible (savePreset);

    help.setWantsKeyboardFocus (false);
    help.setExplicitFocusOrder (10);
    help.onClick = [this] { showHelpLanguageMenu(); };
    addAndMakeVisible (help);

    aboutButton.setWantsKeyboardFocus (false);
    aboutButton.setExplicitFocusOrder (11);
    aboutButton.onClick = [this] { openAbout(); };
    addAndMakeVisible (aboutButton);

    editShortcutsButton.setDescription ("Edit keyboard shortcuts");
    editShortcutsButton.setWantsKeyboardFocus (true);
    editShortcutsButton.setExplicitFocusOrder (4);
    editShortcutsButton.onClick = [this] { openShortcutEditor(); };
    addAndMakeVisible (editShortcutsButton);
    addChildComponent (shortcutEditor);
    shortcutEditor.setVisible (false);
    shortcutEditor.onSave = [this] (const ljuno::shortcuts::Settings& proposed)
    {
        if (! proposed.save()) return false;
        shortcutSettings = proposed;
        shortcutSettings.publishMidi (processor.midiCommandRouter);
        keyboardThemeShortcutDown = false;
        updateShortcutHints();
        return true;
    };
    shortcutEditor.onClose = [this] { closeShortcutEditor(); };
    shortcutEditor.onCaptureChanged = [this] { syncMidiShortcutMode (true); };
    updateShortcutHints();

    const auto aboutText =
        juce::String ("LJuno-116\nVersion: ") + ljunoVersion
        + "\nRelease date: " + ljunoReleaseDate
        + "\nNew: Biscot 8580 Warm LP/BP/HP filters for Layer 1, Layer 2 and Noise."
        + "\nLicense: " + ljunoLicense
        + "\nProject: " + ljunoProjectUrl
        + "\nContact: " + ljunoContactEmail;

    aboutInfo.setTitle ("About LJuno-116");
    aboutInfo.setMultiLine (true, true);
    aboutInfo.setReturnKeyStartsNewLine (false);
    aboutInfo.setReadOnly (true);
    aboutInfo.setScrollbarsShown (true);
    aboutInfo.setCaretVisible (true);
    aboutInfo.setPopupMenuEnabled (false);
    aboutInfo.setTabKeyUsedAsCharacter (false);
    aboutInfo.setText (aboutText, false);
    // NVDA announces the real About information when focus enters the panel.
    // Do not expose keyboard instructions here: the user hears the actual
    // version, release date, license, project URL and contact address instead.
    aboutInfo.setDescription (aboutText);
    aboutInfo.setJustification (juce::Justification::centredLeft);
    aboutInfo.setFont (c64Font (18.0f, true));
    aboutInfo.setColour (juce::TextEditor::backgroundColourId, c64Blue);
    aboutInfo.setColour (juce::TextEditor::textColourId, c64LightBlue);
    aboutInfo.setColour (juce::TextEditor::outlineColourId, c64LightBlue);
    aboutInfo.setColour (juce::TextEditor::focusedOutlineColourId, c64LightBlue);
    aboutInfo.setBorder (juce::BorderSize<int> (12));
    aboutInfo.setWantsKeyboardFocus (true);
    aboutInfo.setExplicitFocusOrder (1);
    aboutInfo.setKeyHandler ([this] (const juce::KeyPress& key)
    {
        return keyPressed (key, &aboutInfo);
    });
    aboutInfo.onEscapeKey = [this] { closeAbout(); };
    addAndMakeVisible (aboutInfo);
    aboutInfo.setVisible (false);

    aboutProject.setButtonText (juce::String ("Project: ") + ljunoProjectUrl);
    aboutProject.setDescription ("LJuno-116 GitHub project URL. Press Enter to open in the default browser.");
    aboutProject.setWantsKeyboardFocus (true);
    aboutProject.setExplicitFocusOrder (2);
    aboutProject.onClick = [this] { openProjectPage(); };
    aboutProject.addKeyListener (this);
    addAndMakeVisible (aboutProject);
    aboutProject.setVisible (false);

    aboutContact.setButtonText (juce::String ("Contact: ") + ljunoContactEmail);
    aboutContact.setDescription ("LJuno-116 contact email. Press Enter to open the default email application.");
    aboutContact.setWantsKeyboardFocus (true);
    aboutContact.setExplicitFocusOrder (3);
    aboutContact.onClick = [this] { openContactEmail(); };
    aboutContact.addKeyListener (this);
    addAndMakeVisible (aboutContact);
    aboutContact.setVisible (false);

    aboutClose.setDescription ("Closes About. Shortcut Alt C");
    aboutClose.setWantsKeyboardFocus (true);
    aboutClose.setExplicitFocusOrder (4);
    aboutClose.onClick = [this] { closeAbout(); };
    aboutClose.addKeyListener (this);
    addAndMakeVisible (aboutClose);
    aboutClose.setVisible (false);

    sequencerEditorPanel.setTitle ("Sequencer step editor");
    sequencerEditorPanel.setDescription (
        "Sequencer editor. Steps, Song and MIDI Step Entry shortcuts are configurable in Edit Shortcuts, Sequencer list.");
    sequencerEditorPanel.setJustificationType (juce::Justification::topLeft);
    sequencerEditorPanel.setFont (c64Font (17.0f, true));
    sequencerEditorPanel.setColour (juce::Label::backgroundColourId, c64Blue);
    sequencerEditorPanel.setColour (juce::Label::textColourId, c64LightBlue);
    sequencerEditorPanel.setColour (juce::Label::outlineColourId, c64LightBlue);
    sequencerEditorPanel.setBorderSize (juce::BorderSize<int> (10));
    sequencerEditorPanel.setWantsKeyboardFocus (true);
    sequencerEditorPanel.addKeyListener (this);
    addAndMakeVisible (sequencerEditorPanel);
    sequencerEditorPanel.setVisible (false);

    sequencerParameterPickerPanel.setTitle ("Sequencer parameter grid");
    sequencerParameterPickerPanel.setDescription (
        "Parameter grid for the current sequencer step. Navigation and editing commands are configurable in Edit Shortcuts. "
        "Letters and numbers search incrementally; Shift searches backward.");
    sequencerParameterPickerPanel.setJustificationType (juce::Justification::topLeft);
    sequencerParameterPickerPanel.setFont (c64Font (17.0f, true));
    sequencerParameterPickerPanel.setColour (juce::Label::backgroundColourId, c64Blue);
    sequencerParameterPickerPanel.setColour (juce::Label::textColourId, c64LightBlue);
    sequencerParameterPickerPanel.setColour (juce::Label::outlineColourId, c64LightBlue);
    sequencerParameterPickerPanel.setBorderSize (juce::BorderSize<int> (10));
    addAndMakeVisible (sequencerParameterPickerPanel);
    sequencerParameterPickerPanel.setVisible (false);

    sequencerParameterPicker.setTitle ("Sequencer parameter grid");
    sequencerParameterPicker.setWantsKeyboardFocus (true);
    sequencerParameterPicker.addKeyListener (this);
    addAndMakeVisible (sequencerParameterPicker);
    sequencerParameterPicker.setVisible (false);
    buildSequencerParameterPickerList();

    for (auto* control : std::array<juce::Component*, 11> {
             &pageSelector,
             &parameterSelector, &parameterValue, &sequencerButton, &resetParameter, &initializeSynth,
             &loadPreset, &savePreset, &help, &aboutButton, &editShortcutsButton })
    {
        control->addKeyListener (this);
    }

    presetBrowserPath.setTitle ("Preset browser folder");
    presetBrowserPath.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (presetBrowserPath);
    presetBrowser.setTitle ("Preset browser");
    // Keep the list itself terse. The selected row already exposes its own name,
    // and long static instructions make NVDA repeat the whole help paragraph
    // when the user asks it to read the current line.
    presetBrowser.setDescription (juce::String());
    presetBrowser.setAccessible (true);
    presetBrowser.setMultipleSelectionEnabled (false);
    presetBrowser.setRowHeight (32);
    presetBrowser.setOutlineThickness (1);
    presetBrowser.addKeyListener (this);
    addAndMakeVisible (presetBrowser);
    presetBrowserBack.setDescription ("Goes to the parent preset folder. Shortcut Backspace");
    presetBrowserBack.onClick = [this] { goToParentPresetFolder(); };
    presetBrowserBack.addKeyListener (this);
    addAndMakeVisible (presetBrowserBack);
    presetBrowserClose.setDescription (
        "Closes the preset browser and restores the sound from before it was opened. Shortcut Alt C");
    presetBrowserClose.onClick = [this] { closePresetBrowser(); };
    presetBrowserClose.addKeyListener (this);
    addAndMakeVisible (presetBrowserClose);

    presetSaveLabel.setText ("Preset name", juce::dontSendNotification);
    presetSaveLabel.setTitle ("Save preset");
    addAndMakeVisible (presetSaveLabel);
    presetSaveName.setTitle ("Preset name");
    presetSaveName.setDescription ("Type a name for the current patch");
    // Keep this as a genuine accessible editable-text control.  In particular,
    // the save overlay must expose the TextEditor itself to UI Automation, not
    // merely move keyboard focus into it.
    presetSaveName.setAccessible (true);
    presetSaveName.setWantsKeyboardFocus (true);
    presetSaveName.setReturnKeyStartsNewLine (false);
    presetSaveName.onReturnKey = [this]
    {
        if (presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
            commitPresetBrowserNameEdit();
        else
            commitPresetSave();
    };
    presetSaveName.onEscapeKey = [this]
    {
        if (presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
            closePresetBrowserNameEdit();
        else
            closePresetSave();
    };
    presetSaveName.addKeyListener (this);
    addAndMakeVisible (presetSaveName);
    presetSaveConfirm.onClick = [this]
    {
        if (presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
            commitPresetBrowserNameEdit();
        else
            commitPresetSave();
    };
    presetSaveConfirm.addKeyListener (this);
    addAndMakeVisible (presetSaveConfirm);
    presetSaveCancel.setDescription ("Closes Save preset without saving. Shortcut Alt C");
    presetSaveCancel.onClick = [this]
    {
        if (presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
            closePresetBrowserNameEdit();
        else
            closePresetSave();
    };
    presetSaveCancel.addKeyListener (this);
    addAndMakeVisible (presetSaveCancel);

    presetOverwriteLabel.setTitle ("Overwrite preset confirmation");
    presetOverwriteLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (presetOverwriteLabel);
    presetOverwriteYes.setDescription ("Overwrites the existing preset");
    presetOverwriteYes.onClick = [this]
    {
        if (presetDeleteConfirmationOpen)
            confirmPresetDelete();
        else
            confirmPresetOverwrite();
    };
    presetOverwriteYes.addKeyListener (this);
    addAndMakeVisible (presetOverwriteYes);
    presetOverwriteNo.setDescription (
        "Does not overwrite and returns to the preset name. Default choice");
    presetOverwriteNo.onClick = [this]
    {
        if (presetDeleteConfirmationOpen)
            dismissPresetDeleteConfirmation();
        else
            dismissPresetOverwriteConfirmation();
    };
    presetOverwriteNo.addKeyListener (this);
    addAndMakeVisible (presetOverwriteNo);
    presetOverwriteClose.setDescription (
        "Closes Save preset and cancels the save. Shortcut Alt C");
    presetOverwriteClose.onClick = [this]
    {
        if (presetDeleteConfirmationOpen)
            dismissPresetDeleteConfirmation();
        else
            closePresetSave();
    };
    presetOverwriteClose.addKeyListener (this);
    addAndMakeVisible (presetOverwriteClose);

    for (auto* component : std::array<juce::Component*, 12> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose,
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel,
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
        component->setVisible (false);

    status.setText ("READY.", juce::dontSendNotification);
    status.setJustificationType (juce::Justification::centred);
    status.setAccessible (true);
    status.setTitle ("Migration status");
    addAndMakeVisible (status);

    setFocusContainerType (juce::Component::FocusContainerType::keyboardFocusContainer);
    setWantsKeyboardFocus (true);
    setSize (720, 540);

    stepWidthIndex = juce::jlimit (
        0, static_cast<int> (std::size (stepWidths)) - 1,
        static_cast<int> (processor.parameters.state.getProperty (stepWidthState, 0)));

    lastParameterIndexByPage.resize (static_cast<std::size_t> (pageCount));
    for (int page = 0; page < pageCount; ++page)
        lastParameterIndexByPage[static_cast<std::size_t> (page)] = std::max (0,
            static_cast<int> (processor.parameters.state.getProperty (
                selectedParameterState (page), 0)));

    updateParameterList();
    automationStatusTimer.startTimer (500);
    syncMidiShortcutMode();
}

LJuno116AudioProcessorEditor::~LJuno116AudioProcessorEditor()
{
    midiShortcutTimer.stopTimer();
    processor.midiCommandRouter.setMode (0, true);
    automationStatusTimer.stopTimer();
    finishMidiEntry (false);
    cancelPendingUpdate();
    pendingShortcutFocusTarget = nullptr;
    // The sequencer transport survives leaving Alt+Q, but must STOP when the
    // plug-in window itself is closed, even if REAPER keeps the VST3 loaded.
    if (sequencerPreviewActive)
    {
        processor.requestSequencerPreview (processor.getSelectedSequencerIndex(), false);
        sequencerPreviewActive = false;
    }
    // Preserve the selected parameter even if the host closes the editor while
    // focus is in its value control rather than the parameter grid.
    rememberCurrentPageAndParameter();
    // Closing the editor is also a cancellation unless Enter already committed
    // the preset preview. This preserves an unsaved sound on window close.
    if (presetBrowserOpen && presetBrowserHasPreview
        && presetBrowserOriginalPatch.isValid())
        processor.presetManager.restorePatchSnapshot (presetBrowserOriginalPatch);
    parameterValue.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void LJuno116AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (c64LightBlue);
    const auto screen = getC64ScreenBounds();
    g.setColour (c64Blue);
    g.fillRect (screen);

    // Very light scan lines suggest a composite CRT without reducing legibility.
    g.setColour (juce::Colours::black.withAlpha (0.035f));
    for (int y = screen.getY() + 1; y < screen.getBottom(); y += 3)
        g.drawHorizontalLine (y, static_cast<float> (screen.getX()),
                             static_cast<float> (screen.getRight()));

    if (presetBrowserOpen || presetSaveOpen || aboutOpen)
    {
        g.setColour (c64Blue);
        g.fillRect (getLocalBounds().reduced (28));
        g.setColour (c64LightBlue);
        g.drawRect (getLocalBounds().reduced (28), 4);
    }

}

juce::Rectangle<int> LJuno116AudioProcessorEditor::getC64ScreenBounds() const
{
    return getLocalBounds().reduced (20);
}

void LJuno116AudioProcessorEditor::requestShortcutFocus (juce::Component& target)
{
    pendingShortcutFocusTarget = &target;
    triggerAsyncUpdate();
}

juce::Component* LJuno116AudioProcessorEditor::normaliseFocusTarget (
    juce::Component* source) noexcept
{
    if (source == nullptr || ! isParentOf (source))
        return nullptr;
    if (source == &parameterValue || parameterValue.isParentOf (source))
        return &parameterValue;
    for (auto* control : std::array<juce::Component*, 11> {
             &pageSelector, &parameterSelector, &parameterValue, &sequencerButton, &resetParameter,
             &initializeSynth, &loadPreset, &savePreset, &help, &aboutButton, &editShortcutsButton })
        if (source == control || control->isParentOf (source))
            return control;
    return nullptr;
}

void LJuno116AudioProcessorEditor::rememberOverlayReturnFocus()
{
    if (auto* target = normaliseFocusTarget (
            juce::Component::getCurrentlyFocusedComponent()))
        overlayReturnFocusTarget = target;
}

void LJuno116AudioProcessorEditor::restoreOverlayReturnFocus (
    juce::Component& fallback)
{
    auto* target = overlayReturnFocusTarget;
    overlayReturnFocusTarget = nullptr;
    if (target == nullptr || ! isParentOf (target) || ! target->isShowing()
        || ! target->isEnabled())
        target = &fallback;
    requestShortcutFocus (*target);
}

void LJuno116AudioProcessorEditor::rememberCurrentPageAndParameter()
{
    if (! juce::isPositiveAndBelow (displayedPageIndex,
                                    static_cast<int> (lastParameterIndexByPage.size())))
        return;
    const auto parameterIndex = parameterSelector.getSelectedItemIndex();
    if (parameterIndex < 0)
        return;
    lastParameterIndexByPage[static_cast<std::size_t> (displayedPageIndex)] = parameterIndex;
    processor.parameters.state.setProperty (
        selectedParameterState (displayedPageIndex), parameterIndex, nullptr);
}

void LJuno116AudioProcessorEditor::handleAsyncUpdate()
{
    auto* target = pendingShortcutFocusTarget;
    pendingShortcutFocusTarget = nullptr;
    if (target == nullptr || ! isParentOf (target) || ! target->isShowing())
        return;

    // The numeric field is a temporary child of the slider. Close it only after
    // its key event has returned, then reset JUCE's logical accessibility focus.
    // This prevents grabFocus() from treating the destination slider as an
    // already-focused ancestor and guarantees a fresh UIA focus-changed event.
    parameterValue.hideTextBox (false);
    juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
    target->grabKeyboardFocus();
    if (auto* handler = target->getAccessibilityHandler())
        handler->grabFocus();
}

void LJuno116AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    title.setBounds (area.removeFromTop (42));
    area.removeFromTop (16);

    pageSelector.setBounds (area.removeFromTop (36));

    // The old Sequencer button is visible/clickable but not in the Tab cycle.
    area.removeFromTop (14);
    parameterSelector.setBounds (area.removeFromTop (38));
    area.removeFromTop (8);
    auto valueRow = area.removeFromTop (42);
    editShortcutsButton.setBounds (valueRow.removeFromRight (160).withSizeKeepingCentre (160, 36));
    valueRow.removeFromRight (10);
    parameterValue.setBounds (valueRow);
    area.removeFromTop (8);
    sequencerButton.setBounds (area.removeFromTop (36).withSizeKeepingCentre (220, 36));
    area.removeFromTop (8);
    resetParameter.setBounds (area.removeFromTop (36).withSizeKeepingCentre (180, 36));
    area.removeFromTop (8);
    initializeSynth.setBounds (area.removeFromTop (36).withSizeKeepingCentre (180, 36));
    area.removeFromTop (12);
    previousPreset.setBounds ({});
    nextPreset.setBounds ({});
    auto presetButtons = area.removeFromTop (36).withSizeKeepingCentre (370, 36);
    loadPreset.setBounds (presetButtons.removeFromLeft (180));
    presetButtons.removeFromLeft (10);
    savePreset.setBounds (presetButtons.removeFromLeft (180));
    area.removeFromTop (10);
    status.setBounds (area.removeFromTop (42));
    area.removeFromTop (4);
    auto infoButtons = area.removeFromTop (36).withSizeKeepingCentre (300, 36);
    help.setBounds (infoButtons.removeFromLeft (140));
    infoButtons.removeFromLeft (20);
    aboutButton.setBounds (infoButtons.removeFromLeft (140));
    shortcutEditor.setBounds (getLocalBounds().reduced (24));

    auto aboutArea = getLocalBounds().withSizeKeepingCentre (700, 430);
    auto aboutCloseArea = aboutArea.removeFromBottom (42);
    aboutArea.removeFromBottom (10);
    auto aboutContactArea = aboutArea.removeFromBottom (38);
    aboutArea.removeFromBottom (8);
    auto aboutProjectArea = aboutArea.removeFromBottom (38);
    aboutArea.removeFromBottom (10);
    aboutInfo.setBounds (aboutArea);
    aboutProject.setBounds (aboutProjectArea);
    aboutContact.setBounds (aboutContactArea);
    aboutClose.setBounds (aboutCloseArea.withSizeKeepingCentre (140, 36));

    auto sequencerParameterArea = getLocalBounds().reduced (36);
    sequencerParameterPickerPanel.setBounds (sequencerParameterArea);
    auto sequencerPickerBounds = sequencerParameterArea.removeFromTop (54).reduced (12, 8);
    sequencerParameterPicker.setBounds (sequencerPickerBounds);

    auto overlay = getLocalBounds().reduced (36);
    presetBrowserPath.setBounds (overlay.removeFromTop (38));
    overlay.removeFromTop (10);
    auto browserButtons = overlay.removeFromBottom (36);
    presetBrowserBack.setBounds (browserButtons.removeFromLeft (130));
    presetBrowserClose.setBounds (browserButtons.removeFromRight (130));
    overlay.removeFromBottom (10);
    presetBrowser.setBounds (overlay);

    auto saveArea = getLocalBounds().withSizeKeepingCentre (520, 190);
    presetSaveLabel.setBounds (saveArea.removeFromTop (36));
    saveArea.removeFromTop (8);
    presetSaveName.setBounds (saveArea.removeFromTop (38));
    saveArea.removeFromTop (20);
    auto saveButtons = saveArea.removeFromTop (36);
    presetSaveConfirm.setBounds (saveButtons.removeFromLeft (150));
    presetSaveCancel.setBounds (saveButtons.removeFromRight (150));

    auto overwriteArea = getLocalBounds().withSizeKeepingCentre (560, 190);
    presetOverwriteLabel.setBounds (overwriteArea.removeFromTop (76));
    overwriteArea.removeFromTop (18);
    auto overwriteButtons = overwriteArea.removeFromTop (38);
    presetOverwriteYes.setBounds (overwriteButtons.removeFromLeft (140));
    overwriteButtons.removeFromLeft (20);
    presetOverwriteClose.setBounds (overwriteButtons.removeFromRight (140));
    overwriteButtons.removeFromRight (20);
    presetOverwriteNo.setBounds (overwriteButtons);

    sequencerEditorPanel.setBounds (getLocalBounds().reduced (36));
}

void LJuno116AudioProcessorEditor::focusGained (FocusChangeType)
{
    scheduleInitialFocusTransfer();
}

void LJuno116AudioProcessorEditor::visibilityChanged()
{
    syncMidiShortcutMode();
    if (isVisible())
        scheduleInitialFocusTransfer();
}

std::unique_ptr<juce::AccessibilityHandler>
LJuno116AudioProcessorEditor::createAccessibilityHandler()
{
    // REAPER already exposes the plug-in window title.  Keeping the JUCE editor
    // root in the accessibility tree as another named, focusable element makes
    // screen readers repeat that title before reaching the first real control.
    // An ignored root still exposes all focusable children and routes an initial
    // accessibility focus request to the last selected parameter grid.
    return createIgnoredAccessibilityHandler (*this);
}

void LJuno116AudioProcessorEditor::selectRelativePage (int delta)
{
    const auto count = static_cast<int> (std::size (ljuno::generated::pages));
    const auto next = juce::jlimit (1, count, pageSelector.getSelectedId() + delta);
    if (next == pageSelector.getSelectedId())
        return;
    // For the shortcuts, rebuild silently and send one ordered screen-reader
    // announcement. Separate ComboBox valueChanged events can otherwise cause
    // the parameter event to replace the page event in NVDA.
    pageSelector.setSelectedId (next, juce::dontSendNotification);
    updateParameterList();
    announcePage();
    requestShortcutFocus (parameterSelector);
}

void LJuno116AudioProcessorEditor::selectPageByInitial (juce::juce_wchar initial,
                                                         bool focusParameterGrid)
{
    const auto wanted = juce::CharacterFunctions::toLowerCase (initial);
    std::vector<int> matches;
    for (int page = 0; page < static_cast<int> (std::size (ljuno::generated::pages)); ++page)
    {
        const auto name = juce::String (ljuno::generated::pages[static_cast<std::size_t> (page)].name);
        if (name.isNotEmpty()
            && juce::CharacterFunctions::toLowerCase (name[0]) == wanted)
            matches.push_back (page + 1);
    }

    if (matches.empty())
        return;

    const auto current = pageSelector.getSelectedId();
    auto target = matches.front();
    const auto currentMatch = std::find (matches.begin(), matches.end(), current);
    if (currentMatch != matches.end())
    {
        const auto next = std::next (currentMatch);
        target = next == matches.end() ? matches.front() : *next;
    }

    pageSelector.setSelectedId (target, juce::dontSendNotification);
    updateParameterList();
    announcePage();
    if (focusParameterGrid)
        // Changing the ComboBox selection and announcing the page is not enough
        // for UIA: JUCE may still regard the old accessibility object as focused.
        // Use the same explicit focus reset as Alt+L so Alt+Shift+G (and every
        // other direct-page shortcut) really lands in that page's parameter grid.
        requestShortcutFocus (parameterSelector);
    else
        pageSelector.grabKeyboardFocus();
}

void LJuno116AudioProcessorEditor::announcePage()
{
    const auto pageIndex = pageSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (pageIndex,
                                    static_cast<int> (std::size (ljuno::generated::pages))))
        return;

    // Add only the Keyboard suffix for sections using the alternative theme.
    // Standard sections retain the existing page-only announcement.
    auto message = juce::String (ljuno::generated::pages[static_cast<std::size_t> (pageIndex)].name);
    if (parameterSelector.isKeyboardTheme())
        message += ", Keyboard";
    announceMessage (message);
}

void LJuno116AudioProcessorEditor::updateParameterList()
{
    mainParameterSearch.reset();
    const auto pageIndex = pageSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (pageIndex, static_cast<int> (std::size (ljuno::generated::pages))))
        return;

    // A contextual rebuild may insert/remove controls before the current one.
    // Remember the stable parameter ID before clearing the list so selection
    // follows that parameter to its new row instead of staying at the old row.
    juce::String selectedParameterId;
    if (pageIndex == displayedPageIndex)
    {
        const auto currentIndex = parameterSelector.getSelectedItemIndex();
        if (juce::isPositiveAndBelow (currentIndex,
                                      static_cast<int> (visibleParameterIndices.size())))
        {
            const auto catalogIndex = visibleParameterIndices[static_cast<std::size_t> (currentIndex)];
            selectedParameterId = ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)].id;
        }
    }

    rememberCurrentPageAndParameter();
    processor.parameters.state.setProperty (selectedPageState, pageIndex, nullptr);
    valueAttachment.reset();
    visibleParameterIndices.clear();
    visibleParameterNames.clear();
    parameterSelector.clear (juce::dontSendNotification);

    const auto& page = ljuno::generated::pages[static_cast<size_t> (pageIndex)];
    pageSelector.setLineReadingMode();
    // The Sequencer step editor button is available on every parameter page.
    // Do not hide it while rebuilding the selected page's parameter grid.
    const auto delayMode = processor.parameters.getRawParameterValue ("slider100") != nullptr
        ? juce::jlimit (0, 2, juce::roundToInt (
            processor.parameters.getRawParameterValue ("slider100")->load()))
        : 0;
    displayedDelayMode = delayMode;
    const auto reverbMode = processor.parameters.getRawParameterValue ("slider140") != nullptr
        ? juce::jlimit (0, 6, juce::roundToInt (
            processor.parameters.getRawParameterValue ("slider140")->load()))
        : 0;
    displayedReverbMode = reverbMode;

    const auto isDelay1Control = [] (const juce::String& id)
    {
        return id == "slider101" || id == "slider102" || id == "slider103"
            || id == "slider104" || id == "slider105" || id == "slider106"
            || id == "slider107" || id == "slider108";
    };
    const auto isDelay2Control = [] (const juce::String& id)
    {
        const auto number = id.substring (6).getIntValue();
        return number >= 298 && number <= 312;
    };
    const auto isDelaySendControl = [] (const juce::String& id)
    {
        const auto number = id.substring (6).getIntValue();
        return number >= 368 && number <= 370;
    };
    const auto isReverbSendControl = [] (const juce::String& id)
    {
        const auto number = id.substring (6).getIntValue();
        return number >= 371 && number <= 373;
    };
    const auto isReverbControl = [] (const juce::String& id)
    {
        const auto number = id.substring (6).getIntValue();
        return (number >= 141 && number <= 156) || number == 161
            || (number >= 446 && number <= 451);
    };

    for (std::size_t pageParameter = 0; pageParameter < page.parameterCount; ++pageParameter)
    {
        const auto id = juce::String (page.parameterIds[pageParameter]);
        if (juce::String (page.name) == "FX")
        {
            if (delayMode == 0 && (isDelay1Control (id) || isDelay2Control (id)
                                   || isDelaySendControl (id)))
                continue;
            if (delayMode == 1 && isDelay2Control (id))
                continue;
            if (delayMode == 2 && isDelay1Control (id))
                continue;
            if (reverbMode == 0 && (isReverbControl (id) || isReverbSendControl (id)))
                continue;
            // The extra LSampler FDN parameters must not clutter Reverb 1/2.
            if (reverbMode < 3 && id.substring (6).getIntValue() >= 446
                && id.substring (6).getIntValue() <= 451)
                continue;
            // Early Pan and Early Ratio / R2 Motion and Body are meaningful
            // only for the original two engines; the new FDN has six ER taps.
            if (reverbMode >= 3 && (id == "slider145" || id == "slider149"
                                   || id == "slider150"))
                continue;
        }
        for (int catalogIndex = 0;
             catalogIndex < static_cast<int> (std::size (ljuno::generated::parameters));
             ++catalogIndex)
        {
            const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];
            if (id == descriptor.id)
            {
                visibleParameterIndices.push_back (catalogIndex);
                auto displayName = juce::String (page.parameterNames[pageParameter]);
                // For the four LSampler algorithms, do not announce names that
                // describe Reverb 2's different controls. The parameter IDs,
                // VST3 automation and preset data remain exactly the same.
                if (pageIndex == 8 && reverbMode >= 3)
                {
                    if (id == "slider141") displayName = "Reverb Predelay";
                    else if (id == "slider142") displayName = "Reverb XOver / Open Sky";
                    else if (id == "slider143") displayName = "Reverb Bass / Warmth";
                    else if (id == "slider144") displayName = "Reverb Decay RT60";
                    else if (id == "slider148") displayName = "Reverb Early Reflections";
                }
                visibleParameterNames.emplace_back (displayName);
                auto label = visibleParameterNames.back();
                if (auto* parameter = processor.parameters.getParameter (descriptor.id))
                    label += ", " + parameter->getCurrentValueAsText();
                parameterSelector.addItem (label,
                                           static_cast<int> (visibleParameterIndices.size()));
                break;
            }
        }
    }

    displayedPageIndex = pageIndex;
    parameterSelector.setKeyboardTheme (loadKeyboardThemePreference (pageIndex));
    const auto rememberedIndex = lastParameterIndexByPage.empty() ? 0
        : lastParameterIndexByPage[static_cast<std::size_t> (pageIndex)];

    auto targetIndex = -1;
    if (selectedParameterId.isNotEmpty())
    {
        for (int index = 0; index < static_cast<int> (visibleParameterIndices.size()); ++index)
        {
            const auto catalogIndex = visibleParameterIndices[static_cast<std::size_t> (index)];
            if (selectedParameterId == ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)].id)
            {
                targetIndex = index;
                break;
            }
        }
    }

    if (targetIndex < 0)
        targetIndex = juce::jlimit (
            0, std::max (0, static_cast<int> (visibleParameterIndices.size()) - 1),
            rememberedIndex);

    parameterSelector.setSelectedItemIndex (targetIndex, juce::dontSendNotification);
    selectParameter();
}

// Matches LR-608 TEST36.3: physical APVTS parameter of the selected grid row.
juce::AudioProcessorParameter* LJuno116AudioProcessorEditor::selectedAutomationParameter() const
{
    const int row = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (row, static_cast<int> (visibleParameterIndices.size())))
        return nullptr;
    const int catalog = visibleParameterIndices[static_cast<size_t> (row)];
    return processor.parameters.getParameter (
        ljuno::generated::parameters[static_cast<size_t> (catalog)].id);
}

int LJuno116AudioProcessorEditor::getHostAutomationEnvelopeState (juce::AudioProcessorParameter* param) const
{
    if (param == nullptr) return -1;
    if (processor.hasReaperEnvelopeApi())
        return processor.getReaperEnvelopeActive (param);
    auto* host = getHostContext();
    if (host == nullptr) return -1;
    auto contextMenu = host->getContextMenuForParameter (param);
    if (contextMenu == nullptr) return -1;
    const auto menu = contextMenu->getEquivalentPopupMenu();
    juce::PopupMenu::MenuItemIterator iterator (menu, true);
    int matches = 0, state = -1;
    while (iterator.next())
    {
        const auto& item = iterator.getItem();
        if (! item.isEnabled || ! item.action || item.isSeparator || item.isSectionHeader) continue;
        const auto kind = classifyHostEnvelopeItem (item.text);
        if (kind == HostEnvelopeCommand::none) continue;
        if (++matches > 1) return -1;
        state = kind == HostEnvelopeCommand::deactivate ? 1
              : kind == HostEnvelopeCommand::activate ? 0 : -1;
    }
    return matches == 1 ? state : -1;
}

bool LJuno116AudioProcessorEditor::syncAutomationIndicator (bool forceQuery)
{
    auto* param = selectedAutomationParameter();
    if (! forceQuery && param == observedAutomationParameter) return false;
    const int state = getHostAutomationEnvelopeState (param);
    if (param == observedAutomationParameter && state == observedAutomationState) return false;
    observedAutomationParameter = param;
    observedAutomationState = state;
    return true;
}

void LJuno116AudioProcessorEditor::pollAutomationIndicator()
{
    releaseKeyboardThemeKeys();
    if (! isShowing() || shortcutEditor.isVisible() || aboutOpen || sequencerEditorOpen || presetBrowserOpen || presetSaveOpen
        || presetOverwriteConfirmationOpen || presetDeleteConfirmationOpen)
        return;
    if (syncAutomationIndicator (true))
    {
        updateCurrentParameterLabel();
        const int row = parameterSelector.getSelectedItemIndex();
        if (juce::isPositiveAndBelow (row, static_cast<int> (visibleParameterNames.size())))
            parameterValue.setParameterAccessibilityName (
                visibleParameterNames[static_cast<size_t> (row)]
                + (observedAutomationState == 1 ? ", Auto" : ""));
    }
}

bool LJuno116AudioProcessorEditor::toggleHostAutomationEnvelope (
    juce::AudioProcessorParameter* param, juce::Component& focused)
{
    if (param == nullptr) return false;
    bool success = false;
    if (processor.hasReaperEnvelopeApi())
    {
        success = processor.toggleReaperEnvelopeActive (param);
        if (! success)
        {
            announceMessageFrom (focused, "Automation unavailable for this FX");
            return true; // Never substitute Hide: a hidden envelope remains ACTIVE.
        }
    }
    else
    {
        auto* host = getHostContext();
        if (host == nullptr) return false;
        auto menuContext = host->getContextMenuForParameter (param);
        if (menuContext == nullptr) return false;
        const auto menu = menuContext->getEquivalentPopupMenu();
        juce::PopupMenu::MenuItemIterator iterator (menu, true);
        std::function<void()> command;
        int matches = 0;
        while (iterator.next())
        {
            const auto& item = iterator.getItem();
            if (! item.isEnabled || ! item.action || item.isSeparator || item.isSectionHeader) continue;
            const auto kind = classifyHostEnvelopeItem (item.text);
            if (kind != HostEnvelopeCommand::activate && kind != HostEnvelopeCommand::deactivate)
                continue;
            if (++matches > 1) break;
            command = item.action;
        }
        if (matches != 1 || ! command) return false;
        command(); // The context menu remains alive for the action callback.
        success = true;
    }
    if (success)
    {
        syncAutomationIndicator (true);
        updateCurrentParameterLabel();
        const int row = parameterSelector.getSelectedItemIndex();
        if (juce::isPositiveAndBelow (row, static_cast<int> (visibleParameterNames.size())))
        {
            const auto name = visibleParameterNames[static_cast<size_t> (row)]
                + (observedAutomationState == 1 ? ", Auto" : "");
            parameterValue.setParameterAccessibilityName (name);
        }
        announceMessageFrom (focused, parameterSelector.getText());
    }
    return success;
}

bool LJuno116AudioProcessorEditor::handleAutomationShortcut (
    const juce::KeyPress& key, juce::Component& source)
{
    const auto mods = key.getModifiers();
    const auto code = key.getKeyCode();
    // On Windows JUCE Command aliases Ctrl. Do NOT require !isCommandDown().
    const bool chord = mods.isCtrlDown() && mods.isShiftDown() && ! mods.isAltDown()
        && (juce::CharacterFunctions::toLowerCase (juce::juce_wchar (code)) == 'a'
            || juce::CharacterFunctions::toLowerCase (key.getTextCharacter()) == 'a');
    if (! chord) return false;
    if (aboutOpen || sequencerEditorOpen || presetBrowserOpen || presetSaveOpen
        || shortcutEditor.isVisible() || presetOverwriteConfirmationOpen || presetDeleteConfirmationOpen
        || presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
        return false;
    auto* param = selectedAutomationParameter();
    if (param == nullptr)
    {
        announceMessageFrom (source, "No automatable parameter selected");
        return true;
    }
    if (toggleHostAutomationEnvelope (param, source)) return true;
    announceMessageFrom (source, "Direct automation toggle unavailable. Last touched: "
        + param->getName (160));
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->getValue());
    param->endChangeGesture();
    return true;
}

void LJuno116AudioProcessorEditor::selectParameter()
{
    const auto index = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
        return;

    if (juce::isPositiveAndBelow (displayedPageIndex,
                                  static_cast<int> (lastParameterIndexByPage.size())))
    {
        lastParameterIndexByPage[static_cast<std::size_t> (displayedPageIndex)] = index;
        processor.parameters.state.setProperty (
            selectedParameterState (displayedPageIndex), index, nullptr);
    }

    const auto catalogIndex = visibleParameterIndices[static_cast<size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];
    const auto& displayName = visibleParameterNames[static_cast<size_t> (index)];
    valueAttachment.reset();

    syncAutomationIndicator (true);
    parameterValue.setParameterAccessibilityName (
        displayName + (observedAutomationState == 1 ? ", Auto" : ""));
    valueAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, descriptor.id, parameterValue);

    parameterSelector.setDescription (juce::String());
    updateCurrentParameterLabel();
}

void LJuno116AudioProcessorEditor::resetSelectedParameter()
{
    const auto index = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
        return;

    const auto catalogIndex = visibleParameterIndices[static_cast<size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];
    if (auto* parameter = processor.parameters.getParameter (descriptor.id))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (
            ljuno::initialPatchValue (descriptor.sliderNumber, descriptor.defaultValue)));
        parameter->endChangeGesture();

        updateCurrentParameterLabel();
        notifySelectedValueChanged();
    }
}

void LJuno116AudioProcessorEditor::initializeAllParameters()
{
    auto* returnFocus = normaliseFocusTarget (juce::Component::getCurrentlyFocusedComponent());
    valueAttachment.reset();
    for (const auto& descriptor : ljuno::generated::parameters)
    {
        if (descriptor.sliderNumber == 466) // derived from LP/HP
            continue;
        if (auto* parameter = processor.parameters.getParameter (descriptor.id))
        {
            const auto initial = ljuno::initialPatchValue (descriptor.sliderNumber,
                                                           descriptor.defaultValue);
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (initial));
            parameter->endChangeGesture();
        }
    }

    processor.resetSequencerState();
    selectParameter();
    updateCurrentParameterLabel();
    announceMessage ("Synth and sequencer initialized");
    if (returnFocus != nullptr)
        requestShortcutFocus (*returnFocus);
}

void LJuno116AudioProcessorEditor::updateCurrentParameterLabel()
{
    const auto index = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
        return;

    const auto catalogIndex = visibleParameterIndices[static_cast<size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];
    syncAutomationIndicator();
    auto label = visibleParameterNames[static_cast<size_t> (index)];
    if (auto* parameter = processor.parameters.getParameter (descriptor.id))
        label += ", " + parameter->getCurrentValueAsText();
    if (observedAutomationState == 1)
        label += ", Auto";

    // changeItemText updates only the popup-menu item. JUCE deliberately regards
    // the ComboBox as unselected when the visible label and the selected item text
    // differ, so refresh the visible label as well without firing onChange.
    parameterSelector.changeItemText (index + 1, label);
    parameterSelector.setSelectedId (index + 1, juce::dontSendNotification);
}

void LJuno116AudioProcessorEditor::notifySelectedValueChanged()
{
    const auto index = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
        return;

    const auto catalogIndex = visibleParameterIndices[static_cast<size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];

    if (valueTextEditorShortcutActive && valueTextEditorAnnouncementSource != nullptr)
    {
        if (auto* parameter = processor.parameters.getParameter (descriptor.id))
            announceMessageFrom (*valueTextEditorAnnouncementSource,
                                 parameter->getCurrentValueAsText());
        return;
    }

    if (parameterValue.hasKeyboardFocus (true))
    {
        if (auto* handler = parameterValue.getAccessibilityHandler())
            handler->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
        return;
    }

    if (auto* parameter = processor.parameters.getParameter (descriptor.id))
        announceMessage (parameter->getCurrentValueAsText());
}

void LJuno116AudioProcessorEditor::setParameterListIndex (int target)
{
    if (visibleParameterIndices.empty())
        return;
    parameterSelector.setSelectedItemIndex (
        juce::jlimit (0, static_cast<int> (visibleParameterIndices.size()) - 1, target),
        juce::sendNotificationSync);
}

void LJuno116AudioProcessorEditor::changeStepWidth (int direction)
{
    const auto next = juce::jlimit (
        0, static_cast<int> (std::size (stepWidths)) - 1,
        stepWidthIndex + direction);
    if (next == stepWidthIndex)
        return;
    stepWidthIndex = next;
    processor.parameters.state.setProperty (stepWidthState, stepWidthIndex, nullptr);
    const auto message = "Step " + juce::String (stepWidths[stepWidthIndex]);
    if (valueTextEditorShortcutActive && valueTextEditorAnnouncementSource != nullptr)
        announceMessageFrom (*valueTextEditorAnnouncementSource, message);
    else
        announceMessage (message);
}

void LJuno116AudioProcessorEditor::changeSelectedValue (int direction, bool pageStep)
{
    const auto index = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
        return;

    const auto catalogIndex = visibleParameterIndices[static_cast<size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];
    const auto isChoice = juce::String (descriptor.choices).isNotEmpty();
    const auto multiplier = isChoice ? 1.0
                                     : static_cast<double> (stepWidths[stepWidthIndex]
                                         * (pageStep ? valuePageStep : 1));
    if (auto* parameter = processor.parameters.getParameter (descriptor.id))
    {
        const auto current = static_cast<double> (
            parameter->convertFrom0to1 (parameter->getValue()));
        const auto delta = descriptor.step * multiplier * direction;
        auto next = juce::jlimit (static_cast<double> (descriptor.minimum),
                                  static_cast<double> (descriptor.maximum),
                                  current + delta);
        next = descriptor.minimum
             + std::round ((next - descriptor.minimum) / descriptor.step) * descriptor.step;
        next = juce::jlimit (static_cast<double> (descriptor.minimum),
                             static_cast<double> (descriptor.maximum), next);

        if (std::abs (next - current) < descriptor.step * 0.25)
            return;

        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (
            parameter->convertTo0to1 (static_cast<float> (next)));
        parameter->endChangeGesture();

        updateCurrentParameterLabel();
        notifySelectedValueChanged();
    }
}

void LJuno116AudioProcessorEditor::setSelectedValueToBoundary (bool maximum)
{
    const auto index = parameterSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (visibleParameterIndices.size())))
        return;
    const auto catalogIndex = visibleParameterIndices[static_cast<size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<size_t> (catalogIndex)];
    if (auto* parameter = processor.parameters.getParameter (descriptor.id))
    {
        const auto target = maximum ? descriptor.maximum : descriptor.minimum;
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (target));
        parameter->endChangeGesture();

        updateCurrentParameterLabel();
        notifySelectedValueChanged();
    }
}

void LJuno116AudioProcessorEditor::adjustGridRows (int delta)
{
    const auto activeCount = sequencerParameterPickerOpen
        ? static_cast<int> (sequencerParameterCatalogIndices.size())
        : static_cast<int> (visibleParameterIndices.size());
    const auto count = juce::jmax (1, activeCount);
    gridRowsPerColumn = juce::jlimit (1, count, gridRowsPerColumn + delta);
    saveGridRowsPreference (gridRowsPerColumn);
    announceMessage ("Grid " + juce::String (gridRowsPerColumn));
}

void LJuno116AudioProcessorEditor::announceMessage (const juce::String& message)
{
    if (valueTextEditorShortcutActive && valueTextEditorAnnouncementSource != nullptr)
    {
        announceMessageFrom (*valueTextEditorAnnouncementSource, message);
        return;
    }

    status.setText (message, juce::dontSendNotification);
    ljuno::announceToActiveScreenReader (status, message);
}

void LJuno116AudioProcessorEditor::announceMessageFrom (juce::Component& source,
                                                         const juce::String& message,
                                                         bool preserveOrder)
{
    status.setText (message, juce::dontSendNotification);
    source.setDescription (message);
    if (! valueTextEditorShortcutActive)
        ljuno::announceToActiveScreenReader (source, message, preserveOrder);
}

void LJuno116AudioProcessorEditor::scheduleInitialFocusTransfer()
{
    if (initialFocusTransferPending)
        return;

    initialFocusTransferPending = true;
    juce::Timer::callAfterDelay (150, [safeThis = juce::Component::SafePointer (this)]
    {
        if (safeThis == nullptr)
            return;
        safeThis->initialFocusTransferPending = false;
        safeThis->performInitialFocusTransfer();
    });
}

void LJuno116AudioProcessorEditor::performInitialFocusTransfer()
{
    if (! isShowing() || shortcutEditor.isVisible() || presetBrowserOpen || presetSaveOpen)
        return;

    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    if (focused != nullptr && focused != this && focused != &pageSelector
        && focused != &parameterSelector && isParentOf (focused))
        return; // The user has already moved to another editor control.

    auto* peer = getPeer();
    auto* handler = parameterSelector.getAccessibilityHandler();
    const auto nativeAccessibilityReady = handler != nullptr
        && handler->getNativeImplementation() != nullptr;
    if (peer == nullptr || ! peer->isFocused() || ! nativeAccessibilityReady)
    {
        if (++initialFocusTransferAttempts < 8)
            scheduleInitialFocusTransfer();
        return;
    }

    initialFocusTransferAttempts = 0;

    // If focus was assigned before the native accessibility tree existed,
    // JUCE would otherwise treat the next grab as a no-op. A real logical focus
    // loss/gain recreates the native UIA focus event without synthesising Tab.
    if (pageSelector.hasKeyboardFocus (false))
        pageSelector.giveAwayKeyboardFocus();
    if (parameterSelector.hasKeyboardFocus (false))
        parameterSelector.giveAwayKeyboardFocus();

    parameterSelector.setEntryAccessibility();
    juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
    parameterSelector.grabKeyboardFocus();
    if (parameterSelector.hasKeyboardFocus (false) && handler != nullptr)
        handler->grabFocus();

    if (! parameterSelector.hasKeyboardFocus (false)
        && ++initialFocusTransferAttempts < 8)
    {
        scheduleInitialFocusTransfer();
    }
}

void LJuno116AudioProcessorEditor::moveParameterInGrid (int rowDelta, int columnDelta)
{
    const auto current = parameterSelector.getSelectedItemIndex();
    const auto count = static_cast<int> (visibleParameterIndices.size());
    if (! juce::isPositiveAndBelow (current, count))
        return;

    const auto row = current % gridRowsPerColumn;
    auto target = current;

    if (rowDelta < 0 && row > 0)
        --target;
    else if (rowDelta > 0 && row < gridRowsPerColumn - 1 && current + 1 < count)
        ++target;
    else if (columnDelta < 0 && current >= gridRowsPerColumn)
        target -= gridRowsPerColumn;
    else if (columnDelta > 0 && current + gridRowsPerColumn < count)
        target += gridRowsPerColumn;

    if (target != current)
        parameterSelector.setSelectedItemIndex (target, juce::sendNotificationSync);
}

bool LJuno116AudioProcessorEditor::selectNextParameterStartingWith (juce::juce_wchar character,
                                                                     bool backwards)
{
    if (visibleParameterNames.empty())
        return true;

    const auto current = parameterSelector.getSelectedItemIndex();
    const int found = mainParameterSearch.next (
        static_cast<wchar_t> (character), current < 0 ? 0 : current,
        static_cast<int> (visibleParameterNames.size()), backwards ? -1 : 1,
        juce::Time::getMillisecondCounter(),
        [this] (int index)
        {
            return std::wstring (visibleParameterNames[static_cast<std::size_t> (index)]
                                    .trimStart().toWideCharPointer());
        });
    if (found >= 0 && found != current)
        setParameterListIndex (found);
    // The focused ComboBox must not fall back to JUCE's native one-letter
    // search when the incremental prefix has no result.
    return true;
}

void LJuno116AudioProcessorEditor::buildSequencerParameterPickerList()
{
    sequencerParameterCatalogIndices.clear();
    sequencerParameterNames.clear();
    sequencerParameterPicker.clear (juce::dontSendNotification);

    const auto isExcludedPage = [] (const juce::String& name)
    {
        return name == "Global" || name == "Sequencer"
            || name == "Arp" || name == "Arp Modulation";
    };

    // Exclude pages rather than globally excluding their parameter IDs. If a
    // parameter is intentionally exposed on an allowed synth page as well as an
    // excluded page, it remains available from the allowed page.
    juce::StringArray includedIds;
    for (const auto& page : ljuno::generated::pages)
    {
        if (isExcludedPage (page.name))
            continue;
        for (std::size_t i = 0; i < page.parameterCount; ++i)
        {
            const juce::String id (page.parameterIds[i]);
            if (includedIds.contains (id))
                continue;

            for (std::size_t catalogIndex = 0;
                 catalogIndex < std::size (ljuno::generated::parameters); ++catalogIndex)
            {
                const auto& descriptor = ljuno::generated::parameters[catalogIndex];
                if (id != descriptor.id)
                    continue;
                includedIds.add (id);
                sequencerParameterCatalogIndices.push_back (static_cast<int> (catalogIndex));
                sequencerParameterNames.emplace_back (descriptor.displayName);
                sequencerParameterPicker.addItem (descriptor.displayName,
                                                  static_cast<int> (sequencerParameterCatalogIndices.size()));
                break;
            }
        }
    }
}

void LJuno116AudioProcessorEditor::refreshSequencerParameterPickerLabels()
{
    const auto selectedIndex = sequencerParameterPicker.getSelectedItemIndex();
    const auto sequence = processor.getSelectedSequencerIndex();
    sequencerParameterPicker.clear (juce::dontSendNotification);

    for (int i = 0; i < static_cast<int> (sequencerParameterCatalogIndices.size()); ++i)
    {
        const auto catalogIndex = sequencerParameterCatalogIndices[static_cast<std::size_t> (i)];
        const auto& descriptor = ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)];
        const auto selected = processor.findSequencerStepParameterLock (
            sequence, sequencerEditorCurrentStep, descriptor.sliderNumber) >= 0;
        const auto label = juce::String (selected ? "selected " : "")
                         + sequencerParameterNames[static_cast<std::size_t> (i)];
        sequencerParameterPicker.addItem (label, i + 1);
    }

    if (juce::isPositiveAndBelow (selectedIndex,
                                  static_cast<int> (sequencerParameterCatalogIndices.size())))
        sequencerParameterPicker.setSelectedItemIndex (selectedIndex, juce::dontSendNotification);
}

void LJuno116AudioProcessorEditor::setSequencerParameterPickerIndex (int index)
{
    if (sequencerParameterCatalogIndices.empty())
        return;
    index = juce::jlimit (0, static_cast<int> (sequencerParameterCatalogIndices.size()) - 1, index);
    sequencerParameterPicker.setSelectedItemIndex (index, juce::dontSendNotification);
    const auto& name = sequencerParameterNames[static_cast<std::size_t> (index)];
    const auto catalogIndex = sequencerParameterCatalogIndices[static_cast<std::size_t> (index)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)];
    const auto selected = processor.findSequencerStepParameterLock (
        processor.getSelectedSequencerIndex(), sequencerEditorCurrentStep, descriptor.sliderNumber) >= 0;
    const auto accessibleName = juce::String (selected ? "selected " : "") + name;
    sequencerParameterPicker.setDescription (accessibleName);
    announceMessageFrom (sequencerParameterPicker, accessibleName);
}

void LJuno116AudioProcessorEditor::moveSequencerParameterPicker (int rowDelta, int columnDelta)
{
    const auto count = static_cast<int> (sequencerParameterCatalogIndices.size());
    const auto current = sequencerParameterPicker.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (current, count))
        return;
    const auto row = current % gridRowsPerColumn;
    auto target = current;
    if (rowDelta < 0 && row > 0)
        --target;
    else if (rowDelta > 0 && row < gridRowsPerColumn - 1 && current + 1 < count)
        ++target;
    else if (columnDelta < 0 && current >= gridRowsPerColumn)
        target -= gridRowsPerColumn;
    else if (columnDelta > 0 && current + gridRowsPerColumn < count)
        target += gridRowsPerColumn;
    if (target != current)
        setSequencerParameterPickerIndex (target);
}

bool LJuno116AudioProcessorEditor::selectSequencerParameterStartingWith (juce::juce_wchar character,
                                                                         bool backwards)
{
    if (sequencerParameterNames.empty())
        return true;

    const auto current = sequencerParameterPicker.getSelectedItemIndex();
    const int found = sequencerParameterSearch.next (
        static_cast<wchar_t> (character), current < 0 ? 0 : current,
        static_cast<int> (sequencerParameterNames.size()), backwards ? -1 : 1,
        juce::Time::getMillisecondCounter(),
        // Search the actual parameter name, not the temporary "selected "
        // prefix that marks an existing Step Parameter Lock.
        [this] (int index)
        {
            return std::wstring (sequencerParameterNames[static_cast<std::size_t> (index)]
                                    .trimStart().toWideCharPointer());
        });
    if (found >= 0 && found != current)
        setSequencerParameterPickerIndex (found);
    return true;
}

void LJuno116AudioProcessorEditor::openSequencerParameterPicker()
{
    if (! sequencerEditorOpen || sequencerEditorLayer != ljuno::SequencerLayer::parameters
        || sequencerParameterPickerOpen || sequencerParameterCatalogIndices.empty())
        return;

    const auto sequence = processor.getSelectedSequencerIndex();
    const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
    auto pickerIndex = 0;
    if (count > 0)
    {
        sequencerEditorParameterIndex = juce::jlimit (0, count - 1, sequencerEditorParameterIndex);
        const auto lock = processor.getSequencerStepParameterLock (
            sequence, sequencerEditorCurrentStep, sequencerEditorParameterIndex);
        for (int i = 0; i < static_cast<int> (sequencerParameterCatalogIndices.size()); ++i)
            if (ljuno::generated::parameters[static_cast<std::size_t> (
                    sequencerParameterCatalogIndices[static_cast<std::size_t> (i)])].sliderNumber
                == lock.sliderNumber)
            {
                pickerIndex = i;
                break;
            }
    }

    sequencerParameterSearch.reset();
    sequencerParameterPickerOpen = true;
    sequencerParameterPickerPanel.setVisible (true);
    sequencerParameterPicker.setVisible (true);
    sequencerParameterPickerPanel.toFront (true);
    sequencerParameterPicker.toFront (true);
    sequencerParameterPickerPanel.setText (
        juce::String ("SEQUENCER PARAMETER GRID\n\nAdd: ") + ljuno::shortcuts::name (shortcutSettings.get ("picker.add"))
        + ". Toggle: " + ljuno::shortcuts::name (shortcutSettings.get ("picker.toggle"))
        + ". Close: " + ljuno::shortcuts::name (shortcutSettings.get ("picker.close"))
        + ". Incremental search: type letters or digits; Shift searches backward.",
        juce::dontSendNotification);
    refreshSequencerParameterPickerLabels();
    sequencerParameterPicker.setSelectedItemIndex (pickerIndex, juce::dontSendNotification);
    sequencerParameterPicker.grabKeyboardFocus();
    juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
    if (auto* handler = sequencerParameterPicker.getAccessibilityHandler())
        handler->grabFocus();
    setSequencerParameterPickerIndex (pickerIndex);
}

void LJuno116AudioProcessorEditor::closeSequencerParameterPicker (bool returnToEditor)
{
    if (! sequencerParameterPickerOpen)
        return;
    sequencerParameterPickerOpen = false;
    sequencerParameterSearch.reset();
    sequencerParameterPicker.setVisible (false);
    sequencerParameterPickerPanel.setVisible (false);
    if (returnToEditor && sequencerEditorOpen)
    {
        refreshSequencerEditorPanel (false);
        sequencerEditorPanel.grabKeyboardFocus();
        juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
        if (auto* handler = sequencerEditorPanel.getAccessibilityHandler())
            handler->grabFocus();
    }
}

void LJuno116AudioProcessorEditor::addSelectedSequencerParameter (bool keepPickerOpen)
{
    const auto pickerIndex = sequencerParameterPicker.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (pickerIndex,
                                    static_cast<int> (sequencerParameterCatalogIndices.size())))
        return;
    const auto catalogIndex = sequencerParameterCatalogIndices[static_cast<std::size_t> (pickerIndex)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)];
    const auto sequence = processor.getSelectedSequencerIndex();
    auto lockIndex = processor.findSequencerStepParameterLock (
        sequence, sequencerEditorCurrentStep, descriptor.sliderNumber);
    const auto alreadyPresent = lockIndex >= 0;
    if (! alreadyPresent)
        lockIndex = processor.addSequencerStepParameterLock (
            sequence, sequencerEditorCurrentStep, descriptor.sliderNumber,
            processor.getPlainParameterValue (descriptor.id));
    if (lockIndex < 0)
    {
        announceMessageFrom (sequencerParameterPicker,
                             "Parameter limit reached for this step");
        return;
    }
    sequencerEditorParameterIndex = lockIndex;
    const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
    const auto message = juce::String (alreadyPresent ? "Selected " : "Added ")
                       + descriptor.displayName + ", " + juce::String (count) + " parameters";
    if (keepPickerOpen)
        announceMessageFrom (sequencerParameterPicker, message);
    else
    {
        closeSequencerParameterPicker (true);
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel, currentSequencerParameterText());
    }
}

void LJuno116AudioProcessorEditor::toggleSelectedSequencerParameter()
{
    const auto pickerIndex = sequencerParameterPicker.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (pickerIndex,
                                    static_cast<int> (sequencerParameterCatalogIndices.size())))
        return;

    const auto catalogIndex = sequencerParameterCatalogIndices[static_cast<std::size_t> (pickerIndex)];
    const auto& descriptor = ljuno::generated::parameters[static_cast<std::size_t> (catalogIndex)];
    const auto sequence = processor.getSelectedSequencerIndex();
    auto lockIndex = processor.findSequencerStepParameterLock (
        sequence, sequencerEditorCurrentStep, descriptor.sliderNumber);

    if (lockIndex >= 0)
    {
        processor.removeSequencerStepParameterLock (sequence, sequencerEditorCurrentStep, lockIndex);
        const auto remaining = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
        sequencerEditorParameterIndex = remaining > 0
            ? juce::jlimit (0, remaining - 1, sequencerEditorParameterIndex) : 0;
    }
    else
    {
        lockIndex = processor.addSequencerStepParameterLock (
            sequence, sequencerEditorCurrentStep, descriptor.sliderNumber,
            processor.getPlainParameterValue (descriptor.id));
        if (lockIndex < 0)
        {
            announceMessageFrom (sequencerParameterPicker, "Parameter limit reached for this step");
            return;
        }
        sequencerEditorParameterIndex = lockIndex;
    }

    refreshSequencerParameterPickerLabels();
    sequencerParameterPicker.setSelectedItemIndex (pickerIndex, juce::dontSendNotification);
    setSequencerParameterPickerIndex (pickerIndex);
}

bool LJuno116AudioProcessorEditor::handleSequencerParameterPickerKey (const juce::KeyPress& key)
{
    // Arrow/Enter navigation ends the current incremental word, as in TEST165.
    if (ljunoParameterSearchCharacter (key) == 0)
        sequencerParameterSearch.reset();
    const auto keyCode = key.getKeyCode();
    if (keyCode == juce::KeyPress::escapeKey)
    {
        closeSequencerParameterPicker (true);
        return true;
    }
    if (keyCode == juce::KeyPress::returnKey)
    {
        if (key.getModifiers().isAltDown())
            toggleSelectedSequencerParameter();
        else
            addSelectedSequencerParameter (false);
        return true;
    }
    if (key.getModifiers().isCtrlDown() && keyCode == juce::KeyPress::homeKey)
    {
        const auto current = sequencerParameterPicker.getSelectedItemIndex();
        if (current != 0)
            setSequencerParameterPickerIndex (0);
        return true;
    }
    if (key.getModifiers().isCtrlDown() && keyCode == juce::KeyPress::endKey)
    {
        const auto current = sequencerParameterPicker.getSelectedItemIndex();
        const auto target = static_cast<int> (sequencerParameterCatalogIndices.size()) - 1;
        if (current != target)
            setSequencerParameterPickerIndex (target);
        return true;
    }
    if (keyCode == juce::KeyPress::homeKey)
    {
        const auto current = sequencerParameterPicker.getSelectedItemIndex();
        setSequencerParameterPickerIndex ((current / gridRowsPerColumn) * gridRowsPerColumn);
        return true;
    }
    if (keyCode == juce::KeyPress::endKey)
    {
        const auto current = sequencerParameterPicker.getSelectedItemIndex();
        const auto columnStart = (current / gridRowsPerColumn) * gridRowsPerColumn;
        setSequencerParameterPickerIndex (juce::jmin (
            columnStart + gridRowsPerColumn - 1,
            static_cast<int> (sequencerParameterCatalogIndices.size()) - 1));
        return true;
    }
    if (keyCode == juce::KeyPress::pageUpKey || keyCode == juce::KeyPress::pageDownKey)
    {
        const auto current = sequencerParameterPicker.getSelectedItemIndex();
        const auto columnStart = (current / gridRowsPerColumn) * gridRowsPerColumn;
        const auto columnEnd = juce::jmin (columnStart + gridRowsPerColumn - 1,
                                           static_cast<int> (sequencerParameterCatalogIndices.size()) - 1);
        const auto target = keyCode == juce::KeyPress::pageUpKey
            ? juce::jmax (columnStart, current - parameterListPageStep)
            : juce::jmin (columnEnd, current + parameterListPageStep);
        if (target != current)
            setSequencerParameterPickerIndex (target);
        return true;
    }
    if (keyCode == juce::KeyPress::upKey) { moveSequencerParameterPicker (-1, 0); return true; }
    if (keyCode == juce::KeyPress::downKey) { moveSequencerParameterPicker (1, 0); return true; }
    if (keyCode == juce::KeyPress::leftKey) { moveSequencerParameterPicker (0, -1); return true; }
    if (keyCode == juce::KeyPress::rightKey) { moveSequencerParameterPicker (0, 1); return true; }

    if (const auto character = ljunoParameterSearchCharacter (key); character != 0)
        return selectSequencerParameterStartingWith (character,
                                                      key.getModifiers().isShiftDown());
    return true;
}


void LJuno116AudioProcessorEditor::setMainControlsEnabled (bool enabled)
{
    for (auto* control : std::array<juce::Component*, 13> {
             &pageSelector,
             &parameterSelector, &parameterValue, &sequencerButton, &resetParameter, &initializeSynth,
             &previousPreset, &nextPreset, &loadPreset, &savePreset, &help, &aboutButton, &editShortcutsButton })
        control->setEnabled (enabled);
}

void LJuno116AudioProcessorEditor::openAbout()
{
    if (aboutOpen)
        return;

    rememberOverlayReturnFocus();
    aboutOpen = true;
    setMainControlsEnabled (false);
    aboutInfo.setVisible (true);
    aboutProject.setVisible (true);
    aboutContact.setVisible (true);
    aboutClose.setVisible (true);
    aboutInfo.toFront (false);
    aboutProject.toFront (false);
    aboutContact.toFront (false);
    aboutClose.toFront (false);
    repaint();

    aboutInfo.setCaretPosition (0);
    juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
    aboutInfo.grabKeyboardFocus();
    if (auto* handler = aboutInfo.getAccessibilityHandler())
        handler->grabFocus();
}

void LJuno116AudioProcessorEditor::closeAbout()
{
    if (! aboutOpen)
        return;

    aboutOpen = false;
    aboutInfo.setVisible (false);
    aboutProject.setVisible (false);
    aboutContact.setVisible (false);
    aboutClose.setVisible (false);
    setMainControlsEnabled (true);
    repaint();
    restoreOverlayReturnFocus (aboutButton);
}

void LJuno116AudioProcessorEditor::openProjectPage()
{
    if (juce::URL (ljunoProjectUrl).launchInDefaultBrowser())
        announceMessageFrom (aboutProject, "Opening LJuno-116 GitHub project page");
    else
        announceMessageFrom (aboutProject, "Cannot open the LJuno-116 GitHub project page");
}

void LJuno116AudioProcessorEditor::openContactEmail()
{
    const auto mailUrl = juce::String ("mailto:") + ljunoContactEmail;
    if (juce::URL (mailUrl).launchInDefaultBrowser())
        announceMessageFrom (aboutContact, "Opening email to " + juce::String (ljunoContactEmail));
    else
        announceMessageFrom (aboutContact, "Cannot open the email application");
}

bool LJuno116AudioProcessorEditor::navigateAboutText (const juce::KeyPress& key)
{
    const auto keyCode = key.getKeyCode();
    const auto modifiers = key.getModifiers();
    const bool selecting = modifiers.isShiftDown();
    const bool byWordOrDocument = modifiers.isCtrlDown() || modifiers.isCommandDown();

    // TextEditor caret/selection methods already emit the accessibility
    // selection events used by NVDA, JAWS and Narrator.  Do not add a manual
    // spoken announcement here: doing both is what caused each character to be
    // spoken twice in the About panel.
    if (keyCode == juce::KeyPress::leftKey)
    {
        aboutInfo.moveCaretLeft (byWordOrDocument, selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::rightKey)
    {
        aboutInfo.moveCaretRight (byWordOrDocument, selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::upKey)
    {
        if (byWordOrDocument && selecting)
            aboutInfo.moveCaretToTop (true);
        else
            aboutInfo.moveCaretUp (selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::downKey)
    {
        if (byWordOrDocument && selecting)
            aboutInfo.moveCaretToEnd (true);
        else
            aboutInfo.moveCaretDown (selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::homeKey)
    {
        if (byWordOrDocument)
            aboutInfo.moveCaretToTop (selecting);
        else
            aboutInfo.moveCaretToStartOfLine (selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::endKey)
    {
        if (byWordOrDocument)
            aboutInfo.moveCaretToEnd (selecting);
        else
            aboutInfo.moveCaretToEndOfLine (selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::pageUpKey)
    {
        aboutInfo.pageUp (selecting);
        return true;
    }

    if (keyCode == juce::KeyPress::pageDownKey)
    {
        aboutInfo.pageDown (selecting);
        return true;
    }

    const auto lowerKeyCode = juce::CharacterFunctions::toLowerCase (
        static_cast<juce::juce_wchar> (keyCode));

    if (byWordOrDocument && lowerKeyCode == 'a')
    {
        aboutInfo.selectAll();
        return true;
    }

    if (byWordOrDocument && lowerKeyCode == 'c')
    {
        aboutInfo.copyToClipboard();
        return true;
    }

    return false;
}

void LJuno116AudioProcessorEditor::showHelpLanguageMenu()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (helpMenuLookAndFeel.get());
    menu.addSectionHeader ("Help language");
    menu.addItem (1, "English");
    menu.addItem (2, "Italiano");
    menu.addItem (3, juce::String::fromUTF8 ("Español"));
    menu.addItem (4, juce::String::fromUTF8 ("Português"));
    menu.addItem (5, juce::String::fromUTF8 ("Français"));
    menu.addItem (6, juce::String::fromUTF8 ("Русский"));
    menu.addItem (7, juce::String::fromUTF8 ("中文"));
    menu.addItem (8, juce::String::fromUTF8 ("日本語"));

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&help),
        [safeThis = juce::Component::SafePointer (this)] (int result)
        {
            if (safeThis == nullptr)
                return;
            if (result == 0)
            {
                // PopupMenu temporarily owns the native/UIA focus. Restore it
                // only after the popup has fully closed, then use the normal
                // shortcut-focus path to force a fresh accessibility event.
                juce::Timer::callAfterDelay (50,
                    [safeThis]
                    {
                        if (safeThis != nullptr)
                            safeThis->requestShortcutFocus (safeThis->help);
                    });
                return;
            }
            static constexpr const char* codes[] {
                "en", "it", "es", "pt", "fr", "ru", "zh", "ja"
            };
            if (juce::isPositiveAndBelow (result - 1, static_cast<int> (std::size (codes))))
                safeThis->openHelp (codes[result - 1]);
        });
}

void LJuno116AudioProcessorEditor::openHelp (const juce::String& languageCode)
{
    int dataSize = 0;
    const auto* data = BinaryData::getNamedResource ("LJuno116Help_html", dataSize);
    if (data == nullptr || dataSize <= 0)
    {
        announceMessage ("Help file unavailable");
        return;
    }

    auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                      .getChildFile ("LJuno-116 Help");
    if (folder.createDirectory().failed())
    {
        announceMessage ("Cannot create help folder");
        return;
    }

    auto html = juce::String::fromUTF8 (data, dataSize);
    const auto safeLanguage = juce::StringArray {
        "en", "it", "es", "pt", "fr", "ru", "zh", "ja"
    }
                                  .contains (languageCode) ? languageCode : "en";
    html = html.replace ("const supported=",
                         "const requestedLanguage='" + safeLanguage
                             + "';const supported=");
    html = html.replace (":'en';document.querySelectorAll",
                         ":requestedLanguage;document.querySelectorAll");

    const auto file = folder.getChildFile ("LJuno-116 Help " + safeLanguage + ".html");
    if (! file.replaceWithText (html, false, false, "\n"))
    {
        announceMessage ("Cannot write help file");
        return;
    }

    // Match the reliable CF_ShellExecute approach used by the original Lua:
    // pass Windows a real .html file, not a file:// URL containing an anchor.
    if (! file.startAsProcess())
        announceMessage ("Cannot open help in the default browser");
}

void LJuno116AudioProcessorEditor::refreshAfterPresetChange()
{
    const auto selectedParameter = parameterSelector.getSelectedItemIndex();
    updateParameterList();
    if (! visibleParameterIndices.empty())
        parameterSelector.setSelectedItemIndex (juce::jlimit (
            0, static_cast<int> (visibleParameterIndices.size()) - 1, selectedParameter),
            juce::sendNotificationSync);
}


juce::String LJuno116AudioProcessorEditor::sequencerLayerName() const
{
    switch (sequencerEditorLayer)
    {
        case ljuno::SequencerLayer::note:     return "Note";
        case ljuno::SequencerLayer::length:   return "Length";
        case ljuno::SequencerLayer::velocity: return "Velocity";
        case ljuno::SequencerLayer::repeat:   return "Repeat";
        case ljuno::SequencerLayer::shift:      return "Shift";
        case ljuno::SequencerLayer::parameters: return "Parameters";
        default:                                return "Note";
    }
}

juce::String LJuno116AudioProcessorEditor::sequencerStepValueText (int sequence,
                                                                    int step) const
{
    const auto value = processor.getSequencerStepValue (sequence, step,
                                                         sequencerEditorLayer);
    if (sequencerEditorLayer == ljuno::SequencerLayer::note
        && juce::roundToInt (value) == 0)
        return "Pause";
    if (sequencerEditorLayer == ljuno::SequencerLayer::length
        && juce::roundToInt (value) == 101)
        return "101 Legato";
    if (sequencerEditorLayer == ljuno::SequencerLayer::shift)
    {
        const auto signedShift = (value - 0.5f) * 2.0f;
        return juce::String (signedShift, 2);
    }
    if (sequencerEditorLayer == ljuno::SequencerLayer::parameters)
    {
        const auto count = processor.getSequencerStepParameterCount (sequence, step);
        return juce::String (count) + (count == 1 ? " param" : " params");
    }
    return juce::String (juce::roundToInt (value));
}

juce::String LJuno116AudioProcessorEditor::currentSequencerParameterText() const
{
    const auto sequence = processor.getSelectedSequencerIndex();
    const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
    if (count <= 0)
        return "0 parameters. Press Enter to add a synth parameter";

    const auto index = juce::jlimit (0, count - 1, sequencerEditorParameterIndex);
    const auto lock = processor.getSequencerStepParameterLock (
        sequence, sequencerEditorCurrentStep, index);
    juce::String name = "Unknown parameter";
    juce::String valueText (lock.value, 4);
    for (const auto& descriptor : ljuno::generated::parameters)
    {
        if (descriptor.sliderNumber != lock.sliderNumber)
            continue;
        name = descriptor.displayName;
        valueText = ljuno::valueToText (descriptor.sliderNumber, lock.value);
        break;
    }
    return juce::String (index + 1) + " of " + juce::String (count)
         + ", " + name + ", " + valueText;
}

void LJuno116AudioProcessorEditor::changeSequencerEditorParameterSelection (int direction)
{
    const auto sequence = processor.getSelectedSequencerIndex();
    const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
    if (count <= 0)
    {
        sequencerEditorParameterIndex = 0;
        announceMessageFrom (sequencerEditorPanel, currentSequencerParameterText());
        return;
    }
    sequencerEditorParameterIndex = juce::jlimit (0, count - 1,
                                                  sequencerEditorParameterIndex + direction);
    refreshSequencerEditorPanel (false);
    announceMessageFrom (sequencerEditorPanel, currentSequencerParameterText());
}

void LJuno116AudioProcessorEditor::removeSequencerEditorParameter()
{
    const auto sequence = processor.getSelectedSequencerIndex();
    const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
    if (count <= 0)
        return;
    sequencerEditorParameterIndex = juce::jlimit (0, count - 1, sequencerEditorParameterIndex);
    const auto lock = processor.getSequencerStepParameterLock (
        sequence, sequencerEditorCurrentStep, sequencerEditorParameterIndex);
    juce::String removedName = "Parameter";
    for (const auto& descriptor : ljuno::generated::parameters)
        if (descriptor.sliderNumber == lock.sliderNumber)
        {
            removedName = descriptor.displayName;
            break;
        }
    if (! processor.removeSequencerStepParameterLock (
            sequence, sequencerEditorCurrentStep, sequencerEditorParameterIndex))
        return;
    const auto remaining = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
    sequencerEditorParameterIndex = remaining > 0
        ? juce::jlimit (0, remaining - 1, sequencerEditorParameterIndex) : 0;
    refreshSequencerEditorPanel (false);
    announceMessageFrom (sequencerEditorPanel,
                         "Removed " + removedName + ". " + currentSequencerParameterText());
}

void LJuno116AudioProcessorEditor::refreshSequencerEditorPanel (bool announce)
{
    if (! sequencerEditorOpen)
        return;
    if (songView)
    {
        refreshSongEditor();
        if (announce) announceSongRow (true);
        return;
    }

    const auto sequence = processor.getSelectedSequencerIndex();
    const auto maximum = processor.getAvailableSequencerCount();
    const auto first = sequencerEditorBlock * 16;
    const auto config = processor.getSequencerConfig (sequence);
    const auto destination = sequence == 0 ? juce::String ("Layer 1")
                           : sequence == 1 ? juce::String ("Layer 2")
                                           : juce::String ("Noise");
    juce::String text;
    text << "SEQUENCER  " << (sequence + 1) << " OF " << maximum
         << "    " << destination.toUpperCase()
         << "    PATTERN " << processor.getSequencerPattern (sequence)
         << "/" << ljuno::SequencerState::patternsPerTrack << "    STEPS " << (first + 1) << "-" << (first + 16)
         << "    PAGE " << sequencerLayerName() << "\n\n";

    // Launch and Note Source are parameters, not step pages. Keep the
    // previously selected Note/Length/Velocity/Repeat/Shift/Parameters grid.
    if (sequencerEditorSourcePage >= 0)
        text << "Focused parameter: " << sequencerSourcePageName (sequencerEditorSourcePage)
             << ", " << sequencerSourceModeName (sequencerEditorSourcePage) << "\n";
    else if (sequencerEditorLaunchPage)
        text << "Focused parameter: Launch Step, " << config.launchStep << "\n";

    for (int row = 0; row < 2; ++row)
    {
        for (int column = 0; column < 8; ++column)
        {
            const auto step = first + row * 8 + column;
            const auto current = step == sequencerEditorCurrentStep;
            const auto selected = sequencerEditorSelectedSteps[static_cast<std::size_t> (step)];
            if (current) text << ">";
            else if (selected) text << "*";
            else text << " ";
            text << (step + 1) << ":" << sequencerStepValueText (sequence, step);
            if (column != 7) text << "   ";
        }
        text << "\n";
    }

    static constexpr std::array<int, 9> valueSteps { 1, 5, 10, 15, 20, 25, 30, 35, 40 };
    text << "\nStart " << config.startStep << "   End " << config.endStep
         << "   Launch " << config.launchStep << "   Offset "
         << juce::String (config.launchOffsetMs, 0) << " ms"
         << "   BPM " << juce::String (config.bpmDivision, 4)
         << "   Value Step "
         << valueSteps[static_cast<std::size_t> (sequencerEditorValueStepIndex)]
         << "\nSelect visible: " << ljuno::shortcuts::name (shortcutSettings.get ("seq.selectAll"))
         << "   Deselect: " << ljuno::shortcuts::name (shortcutSettings.get ("seq.delete"))
         << "   Undo: " << ljuno::shortcuts::name (shortcutSettings.get ("seq.undo"))
         << "   Redo: " << ljuno::shortcuts::name (shortcutSettings.get ("seq.redo"));
    sequencerEditorPanel.setText (text, juce::dontSendNotification);
    repaint();

    if (announce)
    {
        juce::String message;
        message << "Sequence " << (sequence + 1) << " of " << maximum
                << ", " << destination
                << ", Pattern " << processor.getSequencerPattern (sequence)
                << ", steps " << (sequencerEditorCurrentStep + 1)
                << " of " << (first + 16);
        announceMessageFrom (sequencerEditorPanel, message);
    }
}

void LJuno116AudioProcessorEditor::announceSequencerStep()
{
    const auto sequence = processor.getSelectedSequencerIndex();
    if (sequencerEditorSourcePage >= 0)
    {
        announceMessageFrom (sequencerEditorPanel,
                             sequencerSourcePageName (sequencerEditorSourcePage) + ", "
                             + sequencerSourceModeName (sequencerEditorSourcePage));
        return;
    }
    if (sequencerEditorLaunchPage)
    {
        const auto config = processor.getSequencerConfig (sequence);
        announceMessageFrom (sequencerEditorPanel,
                             "Launch Step " + juce::String (config.launchStep));
        return;
    }
    juce::String message;
    message << "Step " << (sequencerEditorCurrentStep + 1);
    if (sequencerEditorSelectedSteps[static_cast<std::size_t> (sequencerEditorCurrentStep)])
        message << ", selected";
    if (sequencerEditorLayer == ljuno::SequencerLayer::parameters)
        message << ", Parameters, " << currentSequencerParameterText();
    else
        message << ", " << sequencerLayerName() << " "
                << sequencerStepValueText (sequence, sequencerEditorCurrentStep);
    announceMessageFrom (sequencerEditorPanel, message);
}

void LJuno116AudioProcessorEditor::clampSequencerEditorToActiveRange()
{
    // Start/End are inclusive 1-based step numbers and belong to the
    // currently selected sequencer (Layer 1, Layer 2 or Noise).
    const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
    const auto first = juce::jlimit (0, ljuno::SequencerState::stepsPerSequence - 1,
                                   config.startStep - 1);
    const auto last = juce::jlimit (first, ljuno::SequencerState::stepsPerSequence - 1,
                                  config.endStep - 1);
    sequencerEditorCurrentStep = juce::jlimit (first, last, sequencerEditorCurrentStep);
    sequencerEditorBlock = sequencerEditorCurrentStep / 16;
}

void LJuno116AudioProcessorEditor::stopMidiEntry() noexcept
{
    midiEntryActive = false;
    ++midiEntryGeneration;
    processor.midiStepEntry.finish();
    stopTimer();
    midiEntrySpeak = false;
}
void LJuno116AudioProcessorEditor::finishMidiEntry (bool cancel)
{
    if (! midiEntryActive) return;
    stopMidiEntry(); // Disconnect MIDI before applying any restoration.
    if (cancel)
    {
        for (const auto& original : midiEntryOriginals)
            processor.replaceSequencerStep (midiEntryLane, original.index, original.step);
        refreshSequencerEditorPanel (false);
    }
    else if (midiEntryUndoBefore)
        processor.commitSequencerEditSnapshot (std::move (*midiEntryUndoBefore));
    midiEntryUndoBefore.reset();
    midiEntryOriginals.clear();
}
void LJuno116AudioProcessorEditor::timerCallback() { drainMidiEntry(); }
void LJuno116AudioProcessorEditor::drainMidiEntry()
{
    if (! midiEntryActive) return;
    MidiStepEntryQueue::Note note;
    while (midiEntryActive && processor.midiStepEntry.pop (note))
        writeMidiStep (note.pitch, note.velocity, false);
}
void LJuno116AudioProcessorEditor::writeMidiStep (int pitch, int velocity, bool pause)
{
    if (! midiEntryActive) return;
    const int lane = processor.getSelectedSequencerIndex();
    const auto config = processor.getSequencerConfig (lane);
    const int first = juce::jlimit (0, 127, config.startStep - 1);
    const int last = juce::jlimit (first, 127, config.endStep - 1);
    sequencerEditorCurrentStep = juce::jlimit (first, last, sequencerEditorCurrentStep);
    const auto prior = processor.getSequencerStep (lane, sequencerEditorCurrentStep);
    auto changed = prior;
    if (pause)
        changed.note = 0; // Pause remembers the most recent active note.
    else
    {
        // LJuno's step format reserves MIDI note 0 as Pause.
        changed.note = juce::jlimit (1, 127, pitch);
        changed.lastActiveNote = changed.note;
        changed.velocity = juce::jlimit (1, 127, velocity);
    }
    if (changed.note != prior.note || changed.lastActiveNote != prior.lastActiveNote
        || changed.velocity != prior.velocity)
    {
        const auto original = std::find_if (midiEntryOriginals.begin(), midiEntryOriginals.end(),
            [this] (const MidiEntryOriginalStep& s) { return s.index == sequencerEditorCurrentStep; });
        if (original == midiEntryOriginals.end())
            midiEntryOriginals.push_back ({ sequencerEditorCurrentStep, prior });
        processor.replaceSequencerStep (lane, sequencerEditorCurrentStep, changed);
    }
    if (sequencerEditorCurrentStep >= last)
    {
        finishMidiEntry (false);
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel, "End of Pattern. MIDI Step Entry Off", true);
    }
    else
    {
        ++sequencerEditorCurrentStep;
        sequencerEditorBlock = sequencerEditorCurrentStep / 16;
        sequencerEditorLastStepKey = -1;
        sequencerEditorLastStepTimeMs = 0.0;
        refreshSequencerEditorPanel (false);
        if (pause)
            announceMessageFrom (sequencerEditorPanel,
                                 "Step " + juce::String (sequencerEditorCurrentStep + 1), true);
        else if (midiEntrySpeak)
        {
            // Deliver MIDI-driven speech after UIA has finished the input
            // dispatch. Computer-keyboard navigation is handled separately.
            const int stepToSpeak = sequencerEditorCurrentStep + 1;
            const auto generation = midiEntryGeneration;
            juce::Component::SafePointer<LJuno116AudioProcessorEditor> safe (this);
            juce::Timer::callAfterDelay (75, [safe, generation, stepToSpeak]()
            {
                if (safe != nullptr && safe->midiEntryActive && safe->midiEntrySpeak
                    && safe->midiEntryGeneration == generation)
                    safe->announceMessageFrom (safe->sequencerEditorPanel,
                                               "Step " + juce::String (stepToSpeak), true);
            });
        }
    }
}

void LJuno116AudioProcessorEditor::openSequencerEditor()
{
    if (presetBrowserOpen || presetSaveOpen || presetOverwriteConfirmationOpen
        || presetDeleteConfirmationOpen)
        return;
    if (sequencerEditorOpen)
        return;

    rememberOverlayReturnFocus();
    finishMidiEntry (false);
    sequencerEditorOpen = true;
    // Opening the Steps editor selects Pattern preview. Alt+M can override.
    songView = false;
    processor.songs.setSongMode (false);
    if (sequencerPreviewActive)
        processor.requestSequencerPreview (processor.getSelectedSequencerIndex(), true);
    // Global controls are transient parameter focus, never a reopened step page.
    sequencerEditorSourcePage = -1;
    sequencerEditorLaunchPage = false;
    clampSequencerEditorToActiveRange();
    sequencerEditorPanel.setVisible (true);
    sequencerEditorPanel.toFront (true);
    refreshSequencerEditorPanel (false);
    sequencerEditorPanel.grabKeyboardFocus();
    juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
    if (auto* handler = sequencerEditorPanel.getAccessibilityHandler())
        handler->grabFocus();
    refreshSequencerEditorPanel (true);
    syncMidiShortcutMode();
}

juce::String LJuno116AudioProcessorEditor::sequencerSourcePageName (int source) const
{
    switch (juce::jlimit (0, 2, source))
    {
        case 0:  return "Layer 1 Note Source";
        case 1:  return "Layer 2 Note Source";
        default: return "Noise Note Source";
    }
}

juce::String LJuno116AudioProcessorEditor::sequencerSourceModeName (int source) const
{
    static constexpr std::array<const char*, 3> parameterIds { "slider392", "slider393", "slider394" };
    static constexpr std::array<const char*, 3> modeNames { "Direct", "Sequencer", "LArp" };
    source = juce::jlimit (0, 2, source);
    const auto mode = juce::jlimit (0, 2, juce::roundToInt (
        processor.getPlainParameterValue (parameterIds[static_cast<std::size_t> (source)])));
    return modeNames[static_cast<std::size_t> (mode)];
}

void LJuno116AudioProcessorEditor::selectSequencerSourcePage (int source)
{
    sequencerEditorSourcePage = juce::jlimit (0, 2, source);
    sequencerEditorLaunchPage = false;
    refreshSequencerEditorPanel (false);
    announceMessageFrom (sequencerEditorPanel,
                         sequencerSourcePageName (sequencerEditorSourcePage) + ", "
                         + sequencerSourceModeName (sequencerEditorSourcePage));
}

void LJuno116AudioProcessorEditor::changeSequencerSourceMode (int direction)
{
    if (sequencerEditorSourcePage < 0)
        return;

    static constexpr std::array<const char*, 3> parameterIds { "slider392", "slider393", "slider394" };
    const auto source = juce::jlimit (0, 2, sequencerEditorSourcePage);
    const auto* id = parameterIds[static_cast<std::size_t> (source)];
    const auto current = juce::jlimit (0, 2, juce::roundToInt (processor.getPlainParameterValue (id)));
    const auto target = juce::jlimit (0, 2, current + direction);
    if (target == current)
        return;

    if (auto* parameter = processor.parameters.getParameter (id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (static_cast<float> (target)));

    // Preview remains audible regardless of this source's Note Source.
    refreshSequencerEditorPanel (false);
    announceMessageFrom (sequencerEditorPanel,
                         sequencerSourcePageName (source) + ", " + sequencerSourceModeName (source));
}

void LJuno116AudioProcessorEditor::changePreviewMode (juce::Component& announcer)
{
    const bool next = ! processor.songs.songMode();
    processor.songs.setSongMode (next);
    // Reuse LJuno's existing sequencer preview, keeping the DAW transport out
    // of this command. Playback restarts only if already previewing.
    if (sequencerPreviewActive)
        processor.requestSequencerPreview (processor.getSelectedSequencerIndex(), true);
    if (sequencerEditorOpen) refreshSequencerEditorPanel (false);
    announceMessageFrom (announcer, next ? "Song playback" : "Pattern playback");
}

void LJuno116AudioProcessorEditor::changeFocusedPattern (int direction,
                                                          juce::Component& announcer)
{
    const int track = processor.getSelectedSequencerIndex();
    const int previous = processor.getSequencerPattern (track);
    const int next = juce::jlimit (1, ljuno::SequencerState::patternsPerTrack, previous + direction);
    if (next == previous) return; // Silent at P1/P64.
    processor.selectSequencerPatternFromEditor (track, next);
    if (sequencerEditorOpen && ! songView)
    {
        sequencerEditorSelectedSteps.fill (false);
        clampSequencerEditorToActiveRange();
        refreshSequencerEditorPanel (false);
    }
    announceMessageFrom (announcer,
        (track == 0 ? juce::String ("Layer 1") : track == 1 ? juce::String ("Layer 2")
                                                        : juce::String ("Noise"))
        + ", Pattern " + juce::String (next));
}

void LJuno116AudioProcessorEditor::switchSpaceTransport (juce::Component& announcer)
{
    spaceControlsSequencerPreview = ! spaceControlsSequencerPreview;
    // The stop key must never be delegated to the DAW while preview remains on.
    if (! spaceControlsSequencerPreview && sequencerPreviewActive)
    {
        processor.requestSequencerPreview (processor.getSelectedSequencerIndex(), false);
        sequencerPreviewActive = false;
    }
    announceMessageFrom (announcer, spaceControlsSequencerPreview
                                    ? "Space: Sequencer preview" : "Space: DAW");
}

void LJuno116AudioProcessorEditor::toggleSequencerPreview (juce::Component& announcer)
{
    const auto sequence = processor.getSelectedSequencerIndex();
    sequencerPreviewActive = ! sequencerPreviewActive;
    processor.requestSequencerPreview (sequence, sequencerPreviewActive);
    // Space is deliberately silent. Alt+P and Alt+M still announce their choices.
    juce::ignoreUnused (announcer);
}

void LJuno116AudioProcessorEditor::auditionSequencerStep (bool followPreviewMode)
{
    if (! sequencerEditorOpen || songView || midiEntryActive || sequencerPreviewActive
        || processor.isHostTransportPlaying())
        return; // Do not interrupt live transport, MIDI recording or full preview.
    const int lane = processor.getSelectedSequencerIndex();
    const auto config = processor.getSequencerConfig (lane);
    const auto mode = followPreviewMode
        ? static_cast<ljuno::StepAuditionMode> (sequencerStepAuditionMode + 1)
        : ljuno::StepAuditionMode::current;
    processor.requestSequencerStepAudition (lane,
        ljuno::makeStepAuditionRange (config.startStep, config.endStep,
                                      sequencerEditorCurrentStep, mode));
}

void LJuno116AudioProcessorEditor::cycleSequencerStepAuditionMode()
{
    // Current step is played directly by pressing its key, not a Ctrl+P mode.
    // The two displayed modes still map to the existing 1 and 2 DSP ranges.
    sequencerStepAuditionMode = (sequencerStepAuditionMode + 1) % 2;
    const char* names[] = { "Start to current step", "Current step to end" };
    announceMessageFrom (sequencerEditorPanel,
                         juce::String ("Step preview: ") + names[sequencerStepAuditionMode]);
}

void LJuno116AudioProcessorEditor::closeSequencerEditor()
{
    if (! sequencerEditorOpen)
        return;
    finishMidiEntry (false);
    if (sequencerParameterPickerOpen)
        closeSequencerParameterPicker (false);
    // Do NOT stop playback here: the user may edit synth parameters or browse
    // presets while the same sequencer preview continues in this instance.
    sequencerEditorOpen = false;
    sequencerEditorPanel.setVisible (false);
    updateParameterList();
    restoreOverlayReturnFocus (parameterSelector);
    syncMidiShortcutMode();
}

void LJuno116AudioProcessorEditor::selectVisibleSequencerSteps()
{
    // Ctrl+A selects only Q..I and A..K on the CURRENT 16-step page, not
    // every step of the 128-step pattern or selections on older pages.
    clampSequencerEditorToActiveRange();
    const auto sequence = processor.getSelectedSequencerIndex();
    const auto config = processor.getSequencerConfig (sequence);
    const int firstActive = juce::jlimit (0, ljuno::SequencerState::stepsPerSequence - 1,
                                         config.startStep - 1);
    const int lastActive = juce::jlimit (firstActive, ljuno::SequencerState::stepsPerSequence - 1,
                                        config.endStep - 1);
    const int first = juce::jmax (firstActive, sequencerEditorBlock * 16);
    const int last = juce::jmin (lastActive, sequencerEditorBlock * 16 + 15);
    sequencerEditorSelectedSteps.fill (false);
    for (int step = first; step <= last; ++step)
        sequencerEditorSelectedSteps[static_cast<std::size_t> (step)] = true;
    sequencerEditorLastStepKey = -1;
    sequencerEditorLastStepTimeMs = 0.0;
    refreshSequencerEditorPanel (false);
    const int count = juce::jmax (0, last - first + 1);
    announceMessageFrom (sequencerEditorPanel,
                         juce::String (count) + " steps selected, "
                         + juce::String (first + 1) + " to " + juce::String (last + 1));
}

std::vector<int> LJuno116AudioProcessorEditor::selectedSequencerStepIndices() const
{
    const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
    const int first = juce::jlimit (0, ljuno::SequencerState::stepsPerSequence - 1,
                                   config.startStep - 1);
    const int last = juce::jlimit (first, ljuno::SequencerState::stepsPerSequence - 1,
                                  config.endStep - 1);
    std::vector<int> result;
    for (int i = first; i <= last; ++i)
        if (sequencerEditorSelectedSteps[static_cast<std::size_t> (i)])
            result.push_back (i);
    // Selection is authoritative, including non-contiguous selected steps.
    // Focus alone is implicit only when there is NO explicit selection.
    if (result.empty())
        result.push_back (juce::jlimit (first, last, sequencerEditorCurrentStep));
    return result;
}

void LJuno116AudioProcessorEditor::copySequencerSteps (bool cut)
{
    const auto lane = processor.getSelectedSequencerIndex();
    const auto indices = selectedSequencerStepIndices();
    sequencerStepClipboard.clear();
    sequencerStepClipboard.reserve (indices.size());
    for (const int index : indices)
        sequencerStepClipboard.push_back (processor.getSequencerStep (lane, index));

    if (cut)
    {
        auto before = processor.captureSequencerEditSnapshot();
        for (const int index : indices)
            processor.resetSequencerStep (lane, index);
        processor.commitSequencerEditSnapshot (std::move (before));
        sequencerEditorParameterIndex = 0;
        refreshSequencerEditorPanel (false);
    }
    announceMessageFrom (sequencerEditorPanel, juce::String (indices.size())
                         + (cut ? " steps cut" : " steps copied"));
}

void LJuno116AudioProcessorEditor::pasteSequencerSteps()
{
    if (sequencerStepClipboard.empty())
    {
        announceMessageFrom (sequencerEditorPanel, "Step clipboard empty");
        return;
    }

    const auto lane = processor.getSelectedSequencerIndex();
    const auto config = processor.getSequencerConfig (lane);
    const int first = juce::jlimit (0, ljuno::SequencerState::stepsPerSequence - 1,
                                   config.startStep - 1);
    const int last = juce::jlimit (first, ljuno::SequencerState::stepsPerSequence - 1,
                                  config.endStep - 1);
    const int insertion = juce::jlimit (first, last, sequencerEditorCurrentStep);
    const int count = juce::jmin (static_cast<int> (sequencerStepClipboard.size()),
                                  last - insertion + 1);
    auto before = processor.captureSequencerEditSnapshot();
    for (int i = 0; i < count; ++i)
        processor.replaceSequencerStep (lane, insertion + i,
                                       sequencerStepClipboard[static_cast<std::size_t> (i)]);
    processor.commitSequencerEditSnapshot (std::move (before));
    sequencerEditorParameterIndex = 0;
    refreshSequencerEditorPanel (false);
    announceMessageFrom (sequencerEditorPanel, juce::String (count) + " steps pasted");
}

void LJuno116AudioProcessorEditor::selectSequencerEditorStep (int localStep)
{
    localStep = juce::jlimit (0, 15, localStep);
    const auto step = sequencerEditorBlock * 16 + localStep;
    const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
    if (step < config.startStep - 1 || step >= config.endStep)
        return; // Inactive step: no selection, announcement or editing.
    const auto now = juce::Time::getMillisecondCounterHiRes();
    const auto doublePress = step == sequencerEditorLastStepKey
                          && now - sequencerEditorLastStepTimeMs <= 300.0;
    sequencerEditorCurrentStep = step;
    // Physical step keys immediately audition the focused lane and step.
    // The audio guard suppresses auditions during full playback and MIDI entry;
    // a second press may still toggle step selection as before.
    auditionSequencerStep (false);
    if (midiEntryActive)
    {
        sequencerEditorBlock = step / 16;
        sequencerEditorLastStepKey = -1;
        sequencerEditorLastStepTimeMs = 0.0;
        refreshSequencerEditorPanel (false);
        // Computer keyboard always speaks, regardless of Ctrl+M.
        announceMessageFrom (sequencerEditorPanel, "Step " + juce::String (step + 1), true);
        return; // No double-press selection or other step editing during MIDI entry.
    }

    // A step key returns focus from a global parameter to the STEP page
    // that was active before selecting Launch Step or a Note Source.
    if (sequencerEditorSourcePage >= 0 || sequencerEditorLaunchPage)
    {
        sequencerEditorSourcePage = -1;
        sequencerEditorLaunchPage = false;
        sequencerEditorLastStepKey = -1;
        sequencerEditorLastStepTimeMs = 0.0;
        if (sequencerEditorLayer == ljuno::SequencerLayer::parameters)
        {
            const auto count = processor.getSequencerStepParameterCount (
                processor.getSelectedSequencerIndex(), sequencerEditorCurrentStep);
            sequencerEditorParameterIndex = count > 0
                ? juce::jlimit (0, count - 1, sequencerEditorParameterIndex) : 0;
        }
        refreshSequencerEditorPanel (false);
        announceSequencerStep();
        return;
    }

    if (sequencerEditorLayer == ljuno::SequencerLayer::parameters)
    {
        const auto count = processor.getSequencerStepParameterCount (
            processor.getSelectedSequencerIndex(), sequencerEditorCurrentStep);
        sequencerEditorParameterIndex = count > 0
            ? juce::jlimit (0, count - 1, sequencerEditorParameterIndex) : 0;
    }

    if (doublePress)
    {
        auto& selected = sequencerEditorSelectedSteps[static_cast<std::size_t> (step)];
        selected = ! selected;
        sequencerEditorLastStepKey = -1;
        sequencerEditorLastStepTimeMs = 0.0;
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel,
            "Step " + juce::String (step + 1) + (selected ? ", selected" : ", deselected"));
        return;
    }

    sequencerEditorLastStepKey = step;
    sequencerEditorLastStepTimeMs = now;
    refreshSequencerEditorPanel (false);
    announceSequencerStep();
}

void LJuno116AudioProcessorEditor::changeSequencerEditorStepValue (int direction, int amount)
{
    amount = juce::jmax (1, amount);
    if (sequencerEditorSourcePage >= 0)
    {
        changeSequencerSourceMode (direction);
        return;
    }
    const auto sequence = processor.getSelectedSequencerIndex();
    if (sequencerEditorLaunchPage)
    {
        if (processor.nudgeSequencerPageParameter ("slider334", static_cast<float> (direction * amount)))
        {
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                "Launch Step "
                + juce::String (processor.getSequencerConfig (sequence).launchStep));
        }
        return;
    }
    if (sequencerEditorLayer == ljuno::SequencerLayer::parameters)
    {
        const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);
        if (count <= 0)
        {
            announceMessageFrom (sequencerEditorPanel,
                                 "Step " + juce::String (sequencerEditorCurrentStep + 1)
                                 + ", Parameters, " + currentSequencerParameterText());
            return;
        }
        sequencerEditorParameterIndex = juce::jlimit (0, count - 1, sequencerEditorParameterIndex);
        const auto lock = processor.getSequencerStepParameterLock (
            sequence, sequencerEditorCurrentStep, sequencerEditorParameterIndex);
        for (const auto& descriptor : ljuno::generated::parameters)
        {
            if (descriptor.sliderNumber != lock.sliderNumber)
                continue;
            const auto unit = descriptor.step > 0.0f ? descriptor.step
                                                     : (descriptor.maximum - descriptor.minimum) / 100.0f;
            const auto target = juce::jlimit (descriptor.minimum, descriptor.maximum,
                                               lock.value + direction * amount * unit);
            if (processor.setSequencerStepParameterLockValue (
                    sequence, sequencerEditorCurrentStep, sequencerEditorParameterIndex, target))
            {
                refreshSequencerEditorPanel (false);
                announceMessageFrom (sequencerEditorPanel,
                    "Step " + juce::String (sequencerEditorCurrentStep + 1)
                    + ", Parameters, " + juce::String (descriptor.displayName) + " "
                    + ljuno::valueToText (descriptor.sliderNumber, target));
            }
            return;
        }
        return;
    }

    const auto indices = selectedSequencerStepIndices();
    const bool multiple = indices.size() > 1;
    const auto focusedBefore = processor.getSequencerStepValue (
        sequence, sequencerEditorCurrentStep, sequencerEditorLayer);
    auto undoBefore = processor.captureSequencerEditSnapshot();
    float delta = static_cast<float> (direction * amount);
    if (sequencerEditorLayer == ljuno::SequencerLayer::shift)
        delta *= 0.01f;

    int changed = 0;
    for (int step : indices)
    {
        const auto old = processor.getSequencerStepValue (sequence, step, sequencerEditorLayer);
        // In a group transpose, never turn a Pause into a tiny MIDI note.
        // The Note-page Enter command handles Pause independently per step.
        if (multiple && sequencerEditorLayer == ljuno::SequencerLayer::note
            && juce::roundToInt (old) == 0)
            continue;
        processor.addSequencerStepDelta (sequence, step, sequencerEditorLayer, delta);
        if (std::abs (processor.getSequencerStepValue (sequence, step, sequencerEditorLayer) - old) > 1.0e-7f)
            ++changed;
    }
    processor.commitSequencerEditSnapshot (std::move (undoBefore));
    if (changed <= 0) return;
    refreshSequencerEditorPanel (false);
    if (multiple)
        announceMessageFrom (sequencerEditorPanel,
            juce::String (changed) + " selected steps changed, " + sequencerLayerName());
    else if (std::abs (processor.getSequencerStepValue (
                 sequence, sequencerEditorCurrentStep, sequencerEditorLayer) - focusedBefore) > 1.0e-7f)
        announceMessageFrom (sequencerEditorPanel,
                             "Step " + juce::String (sequencerEditorCurrentStep + 1)
                             + ", " + sequencerLayerName() + " "
                             + sequencerStepValueText (sequence, sequencerEditorCurrentStep));
}

void LJuno116AudioProcessorEditor::changeSequencerEditorLayer (int direction)
{
    constexpr auto count = static_cast<int> (ljuno::SequencerLayer::count);
    auto layer = static_cast<int> (sequencerEditorLayer);
    layer = (layer + direction + count) % count;
    sequencerEditorLayer = static_cast<ljuno::SequencerLayer> (layer);
    refreshSequencerEditorPanel (false);
    announceMessageFrom (sequencerEditorPanel, "Layer " + sequencerLayerName());
}

void LJuno116AudioProcessorEditor::changeSequencerEditorBlock (int direction)
{
    // Tab navigates only the blocks intersecting the active Z/X/C/V range.
    // Each sequence has its own Start Step and End Step.
    const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
    const auto firstStep = juce::jlimit (0, ljuno::SequencerState::stepsPerSequence - 1,
                                       config.startStep - 1);
    const auto lastStep = juce::jlimit (firstStep, ljuno::SequencerState::stepsPerSequence - 1,
                                      config.endStep - 1);
    const auto firstBlock = firstStep / 16;
    const auto lastBlock = lastStep / 16;
    const auto currentBlock = juce::jlimit (firstBlock, lastBlock, sequencerEditorBlock);
    const auto target = juce::jlimit (firstBlock, lastBlock, currentBlock + direction);
    if (target == currentBlock && currentBlock == sequencerEditorBlock)
        return; // Silent at either limit.
    const auto local = sequencerEditorCurrentStep % 16;
    sequencerEditorBlock = target;
    sequencerEditorCurrentStep = juce::jlimit (firstStep, lastStep,
                                              sequencerEditorBlock * 16 + local);
    refreshSequencerEditorPanel (false);
    const auto sequence = processor.getSelectedSequencerIndex();
    const auto destination = sequence == 0 ? juce::String ("Layer 1")
                           : sequence == 1 ? juce::String ("Layer 2")
                                           : juce::String ("Noise");
    juce::String message;
    message << "Sequence " << (sequence + 1) << " of "
            << processor.getAvailableSequencerCount()
            << ", " << destination
            << ", Pattern " << processor.getSequencerPattern (sequence)
            << ", steps " << (sequencerEditorCurrentStep + 1)
            << " of " << (sequencerEditorBlock * 16 + 16);
    announceMessageFrom (sequencerEditorPanel, message);
}

void LJuno116AudioProcessorEditor::changeSequencerEditorSequence (int direction)
{
    const auto old = processor.getSelectedSequencerIndex();
    const auto target = juce::jlimit (0, processor.getAvailableSequencerCount() - 1,
                                      old + direction);
    if (target == old)
        return;
    // Changing the selected sequence is only an editor/navigation action.
    // Keep an already-running Alt+Q preview alive; the preview engine auditions
    // all three sequencer lanes together and must not be restarted or stopped
    // merely because the user moves between Sequence 1, 2 and 3.
    processor.selectSequencerFromEditor (target);
    sequencerEditorSelectedSteps.fill (false); // Selection never leaks to another lane.
    clampSequencerEditorToActiveRange();
    refreshSequencerEditorPanel (false);
    const auto destination = target == 0 ? juce::String ("Layer 1")
                           : target == 1 ? juce::String ("Layer 2")
                                         : juce::String ("Noise");
    juce::String message;
    message << "Sequence " << (target + 1) << " of "
            << processor.getAvailableSequencerCount()
            << ", " << destination
            << ", Pattern " << processor.getSequencerPattern (target)
            << ", steps " << (sequencerEditorCurrentStep + 1)
            << " of " << (sequencerEditorBlock * 16 + 16);
    announceMessageFrom (sequencerEditorPanel, message);
}

bool LJuno116AudioProcessorEditor::handleSequencerEditorKey (const juce::KeyPress& key)
{
    const auto keyCode = key.getKeyCode();
    const auto character = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());

    const bool ctrlOnly = key.getModifiers().isCtrlDown()
                       && ! key.getModifiers().isAltDown()
                       && ! key.getModifiers().isShiftDown();
    // The selected sequencer lane owns its BPM Division. Use the existing
    // slider317 host parameter (which is remapped on Layer/Noise changes) and
    // never switch the current Note/Length/Velocity/etc. step page.
    // This also works while Ctrl+K MIDI Step Entry is active.
    if (! songView && ! sequencerParameterPickerOpen && ctrlOnly
        && (keyCode == juce::KeyPress::pageUpKey || keyCode == juce::KeyPress::pageDownKey))
    {
        const auto delta = keyCode == juce::KeyPress::pageUpKey ? 0.0625f : -0.0625f;
        if (processor.nudgeSequencerPageParameter ("slider317", delta))
        {
            const auto lane = processor.getSelectedSequencerIndex();
            const auto config = processor.getSequencerConfig (lane);
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                (lane == 0 ? juce::String ("Layer 1")
                 : lane == 1 ? juce::String ("Layer 2") : juce::String ("Noise"))
                + ", BPM Division " + juce::String (config.bpmDivision, 4));
        }
        return true;
    }
    if (! songView && ! sequencerParameterPickerOpen && ctrlOnly
        && (character == 'k' || keyCode == 'K' || keyCode == 'k'
            || key.getTextCharacter() == 11))
    {
        if (midiEntryActive)
        {
            drainMidiEntry();
            if (midiEntryActive)
            {
                finishMidiEntry (false);
                announceMessageFrom (sequencerEditorPanel, "MIDI Step Entry Off", true);
            }
        }
        else
        {
            midiEntryLane = processor.getSelectedSequencerIndex();
            midiEntryOriginals.clear();
            midiEntryUndoBefore = processor.captureSequencerEditSnapshot();
            midiEntryActive = true;
            midiEntrySpeak = false;
            ++midiEntryGeneration;
            processor.midiStepEntry.begin();
            startTimerHz (60);
            // Speak the start after Ctrl+K has been released to Windows.
            const auto generation = midiEntryGeneration;
            const int startStep = sequencerEditorCurrentStep + 1;
            juce::Component::SafePointer<LJuno116AudioProcessorEditor> safe (this);
            juce::Timer::callAfterDelay (90, [safe, generation, startStep]()
            {
                if (safe != nullptr && safe->midiEntryActive
                    && safe->midiEntryGeneration == generation)
                    safe->announceMessageFrom (safe->sequencerEditorPanel,
                                               "MIDI Step Entry On. Step " + juce::String (startStep), true);
            });
        }
        return true;
    }
    if (midiEntryActive)
    {
        drainMidiEntry();
        if (! midiEntryActive) return true;
        // Escape cancels every MIDI-written note and pause in this Ctrl+K session.
        if (keyCode == juce::KeyPress::escapeKey
            && ! key.getModifiers().isAnyModifierKeyDown())
        {
            finishMidiEntry (true);
            announceMessageFrom (sequencerEditorPanel, "MIDI Step Entry Cancelled", true);
            return true;
        }
        if (ctrlOnly && (character == 'm' || keyCode == 'M' || keyCode == 'm'
                         || key.getTextCharacter() == 13))
        {
            midiEntrySpeak = ! midiEntrySpeak;
            announceMessageFrom (sequencerEditorPanel,
                                 midiEntrySpeak ? "Step announcements On. Step " + juce::String (sequencerEditorCurrentStep + 1)
                                                : "Step announcements Off", true);
            return true;
        }
        if (keyCode == juce::KeyPress::spaceKey
            && ! key.getModifiers().isAnyModifierKeyDown())
        { writeMidiStep (0, 0, true); return true; }
        if (keyCode == juce::KeyPress::tabKey
            && ! key.getModifiers().isAltDown())
        {
            if (! key.getModifiers().isCtrlDown() && ! key.getModifiers().isShiftDown())
            {
                const int lane = processor.getSelectedSequencerIndex();
                const auto name = lane == 0 ? juce::String ("Layer 1")
                    : lane == 1 ? juce::String ("Layer 2") : juce::String ("Noise");
                announceMessageFrom (sequencerEditorPanel,
                    name + ", Pattern " + juce::String (processor.getSequencerPattern (lane))
                    + ", Step " + juce::String (sequencerEditorCurrentStep + 1), true);
                return true;
            }
            const auto cfg = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
            const int first = juce::jlimit (0, 127, cfg.startStep - 1);
            const int last = juce::jlimit (first, 127, cfg.endStep - 1);
            const int change = key.getModifiers().isShiftDown() ? -1 : 1;
            const int block = juce::jlimit (first / 16, last / 16,
                                            sequencerEditorCurrentStep / 16 + change);
            sequencerEditorCurrentStep = juce::jlimit (first, last,
                block * 16 + sequencerEditorCurrentStep % 16);
            sequencerEditorBlock = sequencerEditorCurrentStep / 16;
            refreshSequencerEditorPanel (false);
            // Tab / Shift+Tab always announce keyboard navigation.
            announceMessageFrom (sequencerEditorPanel,
                                 "Step " + juce::String (sequencerEditorCurrentStep + 1), true);
            return true;
        }
        if (! key.getModifiers().isAnyModifierKeyDown())
        {
            static constexpr std::array<char, 8> top { 'q','w','e','r','t','y','u','i' };
            static constexpr std::array<char, 8> bottom { 'a','s','d','f','g','h','j','k' };
            for (int i = 0; i < 8; ++i)
            {
                if (character == top[static_cast<std::size_t> (i)])
                { drainMidiEntry(); if (midiEntryActive) selectSequencerEditorStep (i); return true; }
                if (character == bottom[static_cast<std::size_t> (i)])
                { drainMidiEntry(); if (midiEntryActive) selectSequencerEditorStep (i + 8); return true; }
            }
        }
        return true;
    }

    if (keyCode == juce::KeyPress::escapeKey)
    {
        closeSequencerEditor();
        return true;
    }
    // TEST106: Delete cancels the selected steps only; it must never erase
    // their notes or other musical values. The Song editor and Parameter Lock
    // picker have separate keyboard handlers. With no selected steps, Delete
    // still removes a Parameter Lock on the Parameters page as before.
    if (keyCode == juce::KeyPress::deleteKey
        && ! key.getModifiers().isAnyModifierKeyDown())
    {
        const bool anySelected = std::any_of (sequencerEditorSelectedSteps.begin(),
                                              sequencerEditorSelectedSteps.end(),
                                              [] (bool selected) { return selected; });
        if (anySelected)
        {
            sequencerEditorSelectedSteps.fill (false);
            sequencerEditorLastStepKey = -1;
            sequencerEditorLastStepTimeMs = 0.0;
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel, "All steps deselected");
            return true;
        }
        if (sequencerEditorSourcePage >= 0 || sequencerEditorLaunchPage
            || sequencerEditorLayer != ljuno::SequencerLayer::parameters)
            return true; // Silent when no explicit step selection exists.
    }
    if (keyCode == juce::KeyPress::returnKey
        && sequencerEditorSourcePage < 0
        && ! sequencerEditorLaunchPage
        && sequencerEditorLayer == ljuno::SequencerLayer::parameters)
    {
        openSequencerParameterPicker();
        return true;
    }
    if (keyCode == juce::KeyPress::returnKey
        && ! key.getModifiers().isAnyModifierKeyDown()
        && sequencerEditorSourcePage < 0
        && ! sequencerEditorLaunchPage
        && sequencerEditorLayer == ljuno::SequencerLayer::note)
    {
        const auto sequence = processor.getSelectedSequencerIndex();
        const auto indices = selectedSequencerStepIndices();
        auto before = processor.captureSequencerEditSnapshot();
        for (int step : indices)
        {
            const auto current = processor.getSequencerStep (sequence, step);
            // Toggle only sounding status. Each step recalls its own previous
            // pitch; a never-edited Pause still starts with C4 (60).
            processor.setSequencerStepValue (sequence, step,
                ljuno::SequencerLayer::note,
                static_cast<float> (current.note == 0 ? current.lastActiveNote : 0));
        }
        processor.commitSequencerEditSnapshot (std::move (before));
        refreshSequencerEditorPanel (false);
        if (indices.size() > 1)
            announceMessageFrom (sequencerEditorPanel,
                juce::String (indices.size()) + " selected notes toggled");
        else
            announceSequencerStep();
        return true;
    }
    if (keyCode == juce::KeyPress::returnKey
        && ! key.getModifiers().isAnyModifierKeyDown()
        && sequencerEditorSourcePage < 0
        && ! sequencerEditorLaunchPage
        && sequencerEditorLayer == ljuno::SequencerLayer::length)
    {
        const auto sequence = processor.getSelectedSequencerIndex();
        const auto indices = selectedSequencerStepIndices();
        auto before = processor.captureSequencerEditSnapshot();
        for (int stepIndex : indices)
        {
            const auto step = processor.getSequencerStep (sequence, stepIndex);
            const auto target = step.length == 101 ? step.lastNormalLength : 101;
            processor.setSequencerStepValue (sequence, stepIndex,
                ljuno::SequencerLayer::length, static_cast<float> (target));
        }
        processor.commitSequencerEditSnapshot (std::move (before));
        refreshSequencerEditorPanel (false);
        if (indices.size() > 1)
            announceMessageFrom (sequencerEditorPanel,
                juce::String (indices.size()) + " selected lengths toggled");
        else
            announceSequencerStep();
        return true;
    }
    if (keyCode == juce::KeyPress::deleteKey
        && key.getModifiers().isAltDown()
        && sequencerEditorSourcePage < 0
        && ! sequencerEditorLaunchPage
        && sequencerEditorLayer == ljuno::SequencerLayer::parameters)
    {
        const auto sequence = processor.getSelectedSequencerIndex();
        while (processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep) > 0)
            processor.removeSequencerStepParameterLock (sequence, sequencerEditorCurrentStep, 0);
        sequencerEditorParameterIndex = 0;
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel,
                             "Removed all Parameters, Step "
                             + juce::String (sequencerEditorCurrentStep + 1) + ", Parameters 0");
        return true;
    }
    if (keyCode == juce::KeyPress::deleteKey
        && sequencerEditorSourcePage < 0
        && ! sequencerEditorLaunchPage
        && sequencerEditorLayer == ljuno::SequencerLayer::parameters)
    {
        removeSequencerEditorParameter();
        return true;
    }
    if (keyCode == juce::KeyPress::backspaceKey)
    {
        const auto sequence = processor.getSelectedSequencerIndex();

        if (sequencerEditorSourcePage >= 0)
        {
            static constexpr std::array<const char*, 3> parameterIds { "slider392", "slider393", "slider394" };
            const auto source = juce::jlimit (0, 2, sequencerEditorSourcePage);
            const auto* id = parameterIds[static_cast<std::size_t> (source)];
            if (auto* parameter = processor.parameters.getParameter (id))
                parameter->setValueNotifyingHost (parameter->convertTo0to1 (0.0f));
            // Direct resets this source without stopping an existing preview.
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                                 "reset, " + sequencerSourcePageName (source) + ", Direct");
            return true;
        }

        if (sequencerEditorLaunchPage)
        {
            const auto current = processor.getSequencerConfig (sequence).launchStep;
            if (current != 1)
                processor.nudgeSequencerPageParameter ("slider334", static_cast<float> (1 - current));
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel, "Launch Step, 1");
            return true;
        }

        if (sequencerEditorLayer == ljuno::SequencerLayer::parameters)
        {
            const auto now = juce::Time::getMillisecondCounterHiRes();
            const auto backspaceIntervalMs = now - sequencerEditorLastBackspaceTimeMs;
            const auto doubleBackspace = sequence == sequencerEditorLastBackspaceSequence
                                      && sequencerEditorCurrentStep == sequencerEditorLastBackspaceStep
                                      && backspaceIntervalMs >= 60.0
                                      && backspaceIntervalMs <= 450.0;
            const auto count = processor.getSequencerStepParameterCount (sequence, sequencerEditorCurrentStep);

            if (count <= 0)
            {
                announceMessageFrom (sequencerEditorPanel,
                                     "reset, Step " + juce::String (sequencerEditorCurrentStep + 1)
                                     + ", Parameters 0");
                sequencerEditorLastBackspaceSequence = sequence;
                sequencerEditorLastBackspaceStep = sequencerEditorCurrentStep;
                sequencerEditorLastBackspaceTimeMs = now;
                return true;
            }

            auto resetLockToInit = [this, sequence] (int lockIndex)
            {
                const auto lock = processor.getSequencerStepParameterLock (
                    sequence, sequencerEditorCurrentStep, lockIndex);
                for (const auto& descriptor : ljuno::generated::parameters)
                {
                    if (descriptor.sliderNumber != lock.sliderNumber)
                        continue;
                    const auto initial = ljuno::initialPatchValue (descriptor.sliderNumber,
                                                                   descriptor.defaultValue);
                    processor.setSequencerStepParameterLockValue (
                        sequence, sequencerEditorCurrentStep, lockIndex, initial);
                    return;
                }
            };

            if (doubleBackspace)
            {
                for (int i = 0; i < count; ++i)
                    resetLockToInit (i);

                sequencerEditorLastBackspaceSequence = -1;
                sequencerEditorLastBackspaceStep = -1;
                sequencerEditorLastBackspaceTimeMs = 0.0;
                refreshSequencerEditorPanel (false);
                announceMessageFrom (sequencerEditorPanel,
                                     "reset, Step " + juce::String (sequencerEditorCurrentStep + 1)
                                     + ", all Parameters");
                return true;
            }

            sequencerEditorParameterIndex = juce::jlimit (0, count - 1, sequencerEditorParameterIndex);
            resetLockToInit (sequencerEditorParameterIndex);
            refreshSequencerEditorPanel (false);

            const auto lock = processor.getSequencerStepParameterLock (
                sequence, sequencerEditorCurrentStep, sequencerEditorParameterIndex);
            juce::String parameterName = "Parameter";
            juce::String valueText (lock.value, 4);
            for (const auto& descriptor : ljuno::generated::parameters)
            {
                if (descriptor.sliderNumber != lock.sliderNumber)
                    continue;
                parameterName = descriptor.displayName;
                valueText = ljuno::valueToText (descriptor.sliderNumber, lock.value);
                break;
            }
            announceMessageFrom (sequencerEditorPanel,
                                 "reset, Step " + juce::String (sequencerEditorCurrentStep + 1)
                                 + ", Parameters, " + parameterName + " " + valueText);

            sequencerEditorLastBackspaceSequence = sequence;
            sequencerEditorLastBackspaceStep = sequencerEditorCurrentStep;
            sequencerEditorLastBackspaceTimeMs = now;
            return true;
        }

        // Reset musical fields of selected steps, never their Parameter Locks.
        // Treat a multi-step reset as a single undo action.
        const auto indices = selectedSequencerStepIndices();
        auto before = processor.captureSequencerEditSnapshot();
        for (int step : indices)
        {
            processor.setSequencerStepValue (sequence, step, ljuno::SequencerLayer::note, 0.0f); // Backspace restores Pause.
            processor.setSequencerStepValue (sequence, step, ljuno::SequencerLayer::length, 50.0f);
            processor.setSequencerStepValue (sequence, step, ljuno::SequencerLayer::velocity, 100.0f);
            processor.setSequencerStepValue (sequence, step, ljuno::SequencerLayer::repeat, 1.0f);
            processor.setSequencerStepValue (sequence, step, ljuno::SequencerLayer::shift, 0.5f);
        }
        processor.commitSequencerEditSnapshot (std::move (before));
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel,
            indices.size() > 1 ? juce::String (indices.size()) + " selected steps reset"
            : "reset, Step " + juce::String (sequencerEditorCurrentStep + 1)
                + ", " + sequencerLayerName() + " "
                + sequencerStepValueText (sequence, sequencerEditorCurrentStep));
        return true;
    }
    if (key.getModifiers().isAltDown())
    {
        if (character == 'i')
        {
            refreshSequencerEditorPanel (true);
            return true;
        }
        if (character == 'r' && key.getModifiers().isShiftDown())
        {
            const auto count = processor.getAvailableSequencerCount();
            for (int sequence = 0; sequence < count; ++sequence)
                processor.resetSequencerSequence (sequence);
            sequencerEditorParameterIndex = 0;
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                                 "All " + juce::String (count) + " sequences reset");
            return true;
        }
        if (character == 'r')
        {
            const auto sequence = processor.getSelectedSequencerIndex();
            processor.resetSequencerSequence (sequence);
            sequencerEditorParameterIndex = 0;
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                                 "Sequence " + juce::String (sequence + 1) + " reset");
            return true;
        }
        const bool increaseBpm = character == '+' || keyCode == juce::KeyPress::numberPadAdd
                              || (keyCode == '=' && key.getModifiers().isShiftDown());
        const bool decreaseBpm = character == '-' || keyCode == '-'
                              || keyCode == juce::KeyPress::numberPadSubtract;
        if (increaseBpm || decreaseBpm)
        {
            const auto delta = increaseBpm ? 0.0625f : -0.0625f;
            if (processor.nudgeSequencerPageParameter ("slider317", delta))
            {
                refreshSequencerEditorPanel (false);
                const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
                announceMessageFrom (sequencerEditorPanel,
                                     "BPM Division " + juce::String (config.bpmDivision, 4));
            }
            return true;
        }
    }

    if (sequencerEditorSourcePage >= 0
        && ! key.getModifiers().isAnyModifierKeyDown()
        && (keyCode == juce::KeyPress::upKey || keyCode == juce::KeyPress::downKey
            || keyCode == juce::KeyPress::leftKey || keyCode == juce::KeyPress::rightKey))
    {
        const auto direction = (keyCode == juce::KeyPress::upKey || keyCode == juce::KeyPress::rightKey) ? 1 : -1;
        changeSequencerSourceMode (direction);
        return true;
    }
    if (key.getModifiers().isCtrlDown() && ! key.getModifiers().isAltDown()
        && (keyCode == juce::KeyPress::upKey || keyCode == juce::KeyPress::downKey))
    {
        const auto track = processor.getSelectedSequencerIndex();
        const auto oldPattern = processor.getSequencerPattern (track);
        const auto newPattern = juce::jlimit (1, ljuno::SequencerState::patternsPerTrack, oldPattern
            + (keyCode == juce::KeyPress::upKey ? 1 : -1));
        if (newPattern != oldPattern)
        {
            processor.selectSequencerPatternFromEditor (track, newPattern);
            sequencerEditorSelectedSteps.fill (false); // Do not edit steps selected in the previous pattern.
            clampSequencerEditorToActiveRange();
            refreshSequencerEditorPanel (false);
            // Match the short announcement already used by Ctrl+Up/Down in the main grid.
            announceMessageFrom (sequencerEditorPanel,
                (track == 0 ? juce::String ("Layer 1")
                 : track == 1 ? juce::String ("Layer 2") : juce::String ("Noise"))
                + ", Pattern " + juce::String (newPattern));
        }
        return true;
    }
    if (keyCode == juce::KeyPress::upKey)   { changeSequencerEditorStepValue (1, 1); return true; }
    if (keyCode == juce::KeyPress::downKey) { changeSequencerEditorStepValue (-1, 1); return true; }
    if (keyCode == juce::KeyPress::leftKey || keyCode == juce::KeyPress::rightKey)
    {
        static constexpr std::array<int, 9> valueSteps { 1, 5, 10, 15, 20, 25, 30, 35, 40 };
        const auto direction = keyCode == juce::KeyPress::rightKey ? 1 : -1;
        const auto target = juce::jlimit (0, static_cast<int> (valueSteps.size()) - 1,
                                          sequencerEditorValueStepIndex + direction);
        if (target == sequencerEditorValueStepIndex)
            return true;
        sequencerEditorValueStepIndex = target;
        announceMessageFrom (sequencerEditorPanel,
                             "Value Step " + juce::String (valueSteps[static_cast<std::size_t> (target)]));
        return true;
    }
    if (keyCode == juce::KeyPress::homeKey)
    {
        if (key.getModifiers().isAltDown()
            && sequencerEditorSourcePage < 0
            && ! sequencerEditorLaunchPage
            && sequencerEditorLayer == ljuno::SequencerLayer::parameters)
            changeSequencerEditorParameterSelection (-1);
        else if (! key.getModifiers().isAltDown())
            changeSequencerEditorSequence (-1);
        return true;
    }
    if (keyCode == juce::KeyPress::endKey)
    {
        if (key.getModifiers().isAltDown()
            && sequencerEditorSourcePage < 0
            && ! sequencerEditorLaunchPage
            && sequencerEditorLayer == ljuno::SequencerLayer::parameters)
            changeSequencerEditorParameterSelection (1);
        else if (! key.getModifiers().isAltDown())
            changeSequencerEditorSequence (1);
        return true;
    }
    if (keyCode == juce::KeyPress::pageUpKey || keyCode == juce::KeyPress::pageDownKey)
    {
        if (sequencerEditorSourcePage >= 0)
            return true;
        static constexpr std::array<int, 9> coarseSteps { 1, 5, 10, 15, 20, 25, 30, 35, 40 };
        const auto amount = coarseSteps[static_cast<std::size_t> (sequencerEditorValueStepIndex)];
        changeSequencerEditorStepValue (keyCode == juce::KeyPress::pageUpKey ? 1 : -1, amount);
        return true;
    }
    if (keyCode == juce::KeyPress::tabKey)
    {
        if (key.getModifiers().isCtrlDown() && ! key.getModifiers().isAltDown())
        {
            sequencerEditorSourcePage = -1;
            sequencerEditorLaunchPage = false;
            changeSequencerEditorBlock (key.getModifiers().isShiftDown() ? -1 : 1);
        }
        else if (key.getModifiers().isShiftDown())
            changeSequencerEditorBlock (-1); // Retain backwards block navigation.
        else if (! key.getModifiers().isAltDown())
        {
            const int lane = processor.getSelectedSequencerIndex();
            const auto name = lane == 0 ? juce::String ("Layer 1")
                            : lane == 1 ? juce::String ("Layer 2") : juce::String ("Noise");
            announceMessageFrom (sequencerEditorPanel,
                name + ", Pattern " + juce::String (processor.getSequencerPattern (lane))
                + ", Step " + juce::String (sequencerEditorCurrentStep + 1));
        }
        return true;
    }

    if (character >= '1' && character <= '5')
    {
        sequencerEditorSourcePage = -1;
        sequencerEditorLaunchPage = false;
        sequencerEditorLayer = static_cast<ljuno::SequencerLayer> (character - '1');
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel, "Page " + sequencerLayerName());
        return true;
    }
    if (character == '6')
    {
        sequencerEditorSourcePage = -1;
        sequencerEditorLaunchPage = false;
        sequencerEditorLayer = ljuno::SequencerLayer::parameters;
        const auto count = processor.getSequencerStepParameterCount (
            processor.getSelectedSequencerIndex(), sequencerEditorCurrentStep);
        sequencerEditorParameterIndex = count > 0
            ? juce::jlimit (0, count - 1, sequencerEditorParameterIndex) : 0;
        refreshSequencerEditorPanel (false);
        announceMessageFrom (sequencerEditorPanel,
                             count == 1
                                 ? juce::String ("Page Parameter 1")
                                 : juce::String ("Page Parameters ") + juce::String (count));
        return true;
    }
    if (character == '7')
    {
        // Select a global parameter while retaining the current STEP page.
        sequencerEditorSourcePage = -1;
        sequencerEditorLaunchPage = true;
        refreshSequencerEditorPanel (false);
        const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
        announceMessageFrom (sequencerEditorPanel,
                             "Launch Step, " + juce::String (config.launchStep));
        return true;
    }
    if (character == '8')
    {
        selectSequencerSourcePage (0);
        return true;
    }
    if (character == '9')
    {
        selectSequencerSourcePage (1);
        return true;
    }
    if (character == '0')
    {
        selectSequencerSourcePage (2);
        return true;
    }
    if (character == 'm')
    {
        const auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
        const auto next = config.legato ? 0.0f : 1.0f;
        if (processor.nudgeSequencerPageParameter ("slider322",
                                                   next - (config.legato ? 1.0f : 0.0f)))
        {
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                                 juce::String ("Legato ") + juce::String (next > 0.5f ? "On" : "Off"));
        }
        return true;
    }
    if (character == 'p')
    {
        auto config = processor.getSequencerConfig (processor.getSelectedSequencerIndex());
        const auto next = (config.playbackMode + 1) % 5;
        if (processor.nudgeSequencerPageParameter ("slider318",
                                                   static_cast<float> (next - config.playbackMode)))
        {
            static constexpr std::array<const char*, 5> names {
                "Cyclic", "Free", "Reverse", "Pendulum", "Random" };
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                                 "Playback Mode " + juce::String (names[static_cast<std::size_t> (next)]));
        }
        return true;
    }
    if (character == 'z')
    {
        if (processor.nudgeSequencerPageParameter ("slider315", -1.0f))
        {
            clampSequencerEditorToActiveRange();
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                "Start Step " + juce::String (processor.getSequencerConfig (
                    processor.getSelectedSequencerIndex()).startStep));
        }
        return true;
    }
    if (character == 'x')
    {
        if (processor.nudgeSequencerPageParameter ("slider315", 1.0f))
        {
            clampSequencerEditorToActiveRange();
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                "Start Step " + juce::String (processor.getSequencerConfig (
                    processor.getSelectedSequencerIndex()).startStep));
        }
        return true;
    }
    if (character == 'c')
    {
        if (processor.nudgeSequencerPageParameter ("slider316", -1.0f))
        {
            clampSequencerEditorToActiveRange();
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                "End Step " + juce::String (processor.getSequencerConfig (
                    processor.getSelectedSequencerIndex()).endStep));
        }
        return true;
    }
    if (character == 'v')
    {
        if (processor.nudgeSequencerPageParameter ("slider316", 1.0f))
        {
            clampSequencerEditorToActiveRange();
            refreshSequencerEditorPanel (false);
            announceMessageFrom (sequencerEditorPanel,
                "End Step " + juce::String (processor.getSequencerConfig (
                    processor.getSelectedSequencerIndex()).endStep));
        }
        return true;
    }

    static constexpr std::array<char, 8> firstRow { 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i' };
    static constexpr std::array<char, 8> secondRow { 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k' };
    for (int i = 0; i < 8; ++i)
    {
        if (character == firstRow[static_cast<std::size_t> (i)])
        {
            selectSequencerEditorStep (i);
            return true;
        }
        if (character == secondRow[static_cast<std::size_t> (i)])
        {
            selectSequencerEditorStep (8 + i);
            return true;
        }
    }
    return true; // dedicated editor deliberately swallows every other key
}

void LJuno116AudioProcessorEditor::changePreset (int direction)
{
    juce::String name;
    auto number = 0;
    const auto result = processor.presetManager.loadRelativePreset (direction, name, number);
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return;
    }
    refreshAfterPresetChange();
    if (presetBrowserOpen)
        closePresetBrowser (false);
    if (presetSaveOpen)
        closePresetSave();
    announceMessage ((number > 0 ? juce::String (number) + ": " : juce::String()) + name);
}

void LJuno116AudioProcessorEditor::togglePresetBrowser()
{
    if (presetBrowserOpen)
        closePresetBrowser();
    else
        openPresetBrowser();
}

void LJuno116AudioProcessorEditor::openPresetBrowser()
{
    if (presetBrowserOpen)
        return;

    const auto result = processor.presetManager.ensureLibraryExists();
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return;
    }
    if (presetSaveOpen)
        closePresetSave (false);
    else
        rememberOverlayReturnFocus();
    presetBrowserOriginalPatch = processor.presetManager.capturePatchSnapshot();
    presetBrowserPreviewFile = {};
    presetBrowserHasPreview = false;
    const auto root = processor.presetManager.getLibraryRoot();
    presetBrowserDirectory = root;
    const auto lastLoaded = processor.presetManager.lastLoadedPresetAcrossSessions();
    // Browsing is anchored strictly to the last CONFIRMED preset load.
    // Neither an unconfirmed highlighted row nor a Save-As location count.
    if (lastLoaded.existsAsFile())
        presetBrowserDirectory = lastLoaded.getParentDirectory();
    if (! processor.presetManager.isFactoryProtected (presetBrowserDirectory))
        rememberWritablePresetDirectory (presetBrowserDirectory);
    presetBrowserOpen = true;
    setMainControlsEnabled (false);
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    refreshPresetBrowser (0);
    const auto rememberedFile = lastLoaded;
    if (rememberedFile.existsAsFile()
        && processor.presetManager.isInsideLibrary (rememberedFile))
    {
        for (int row = 0; row < static_cast<int> (presetBrowserEntries.size()); ++row)
            if (presetBrowserEntries[static_cast<std::size_t> (row)].file == rememberedFile)
            {
                const juce::ScopedValueSetter suppressAnnouncements (
                    suppressPresetBrowserAnnouncement, true);
                presetBrowser.selectRow (row);
                presetBrowser.scrollToEnsureRowIsOnscreen (row);
                break;
            }
    }
    repaint();
    juce::MessageManager::callAsync ([safeThis = juce::Component::SafePointer (this)]
    {
        if (safeThis != nullptr && safeThis->presetBrowserOpen)
            safeThis->focusPresetBrowserAndAnnounce();
    });
}

void LJuno116AudioProcessorEditor::closePresetBrowser (bool restoreOriginalPatch,
                                                        bool restoreFocus)
{
    if (! presetBrowserOpen)
        return;

    if (presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
        closePresetBrowserNameEdit (false);

    const auto root = processor.presetManager.getLibraryRoot();
    if (! processor.presetManager.isFactoryProtected (presetBrowserDirectory))
        rememberWritablePresetDirectory (presetBrowserDirectory);
    // Clear legacy (pre-TEST106C) navigation history: only Enter / actual
    // preset loading is allowed to change the recalled browser location.
    processor.parameters.state.removeProperty (presetBrowserDirectoryState, nullptr);
    processor.parameters.state.removeProperty (presetBrowserRowState, nullptr);
    processor.parameters.state.removeProperty (presetBrowserSelectionState, nullptr);

    if (restoreOriginalPatch && presetBrowserHasPreview
        && presetBrowserOriginalPatch.isValid())
        processor.presetManager.restorePatchSnapshot (presetBrowserOriginalPatch);

    presetDeleteConfirmationOpen = false;
    presetDeleteFile = {};
    presetDeleteRow = -1;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
        component->setVisible (false);
    presetBrowserOriginalPatch = {};
    presetBrowserPreviewFile = {};
    presetBrowserHasPreview = false;
    presetBrowserOpen = false;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
    {
        component->setEnabled (true);
        component->setVisible (false);
    }
    setMainControlsEnabled (true);
    refreshAfterPresetChange();
    repaint();
    if (restoreFocus)
        restoreOverlayReturnFocus (loadPreset);
}

void LJuno116AudioProcessorEditor::refreshPresetBrowser (int selectedRow)
{
    const juce::ScopedValueSetter suppressAnnouncements (
        suppressPresetBrowserAnnouncement, true);
    presetBrowserEntries = processor.presetManager.listDirectory (presetBrowserDirectory);
    const auto relative = presetBrowserDirectory.getRelativePathFrom (
        processor.presetManager.getLibraryRoot());
    presetBrowserPath.setText (relative == "."
        ? "Preset browser. LJuno-116"
        : "Preset browser. Folder " + relative,
        juce::dontSendNotification);
    presetBrowser.updateContent();
    if (presetBrowserEntries.empty())
    {
        presetBrowser.deselectAllRows();
        announceMessage ("Empty folder");
    }
    else
    {
        presetBrowser.selectRow (juce::jlimit (
            0, static_cast<int> (presetBrowserEntries.size()) - 1, selectedRow));
        presetBrowser.scrollToEnsureRowIsOnscreen (presetBrowser.getSelectedRow());
    }
}

void LJuno116AudioProcessorEditor::focusPresetBrowserAndAnnounce()
{
    if (! presetBrowserOpen)
        return;
    presetBrowser.grabKeyboardFocus();
    const auto row = presetBrowser.getSelectedRow();
    if (previewPresetBrowserRow (row))
        announcePresetBrowserRow (row, true);
}

void LJuno116AudioProcessorEditor::selectPresetBrowserRow (int row)
{
    const auto count = static_cast<int> (presetBrowserEntries.size());
    if (count <= 0)
        return;
    const auto target = juce::jlimit (0, count - 1, row);
    presetBrowser.grabKeyboardFocus();
    presetBrowser.selectRow (target);
    presetBrowser.scrollToEnsureRowIsOnscreen (target);
}

bool LJuno116AudioProcessorEditor::selectNextPresetStartingWith (juce::juce_wchar character,
                                                                  bool backwards)
{
    if (! juce::CharacterFunctions::isLetterOrDigit (character) || presetBrowserEntries.empty())
        return false;

    const auto wanted = juce::CharacterFunctions::toLowerCase (character);
    const auto count = static_cast<int> (presetBrowserEntries.size());
    auto row = presetBrowser.getSelectedRow();
    if (! juce::isPositiveAndBelow (row, count))
        row = backwards ? 0 : count - 1;

    for (int offset = 1; offset <= count; ++offset)
    {
        const auto candidate = (row + (backwards ? -offset : offset) + count * 2) % count;
        const auto& entry = presetBrowserEntries[static_cast<std::size_t> (candidate)];
        if (entry.isDirectory)
            continue;
        const auto name = entry.name.trimStart();
        if (name.isNotEmpty()
            && juce::CharacterFunctions::toLowerCase (name[0]) == wanted)
        {
            selectPresetBrowserRow (candidate);
            return true;
        }
    }

    announceMessage ("No preset starting with " + juce::String::charToString (character));
    return true;
}

void LJuno116AudioProcessorEditor::announcePresetBrowserRow (int row, bool includeFolder)
{
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
        return;
    auto message = getNameForRow (row);
    if (includeFolder)
    {
        const auto relative = presetBrowserDirectory.getRelativePathFrom (
            processor.presetManager.getLibraryRoot());
        message = (relative == "." ? juce::String ("Preset browser. LJuno-116")
                                    : juce::String ("Preset browser. Folder ") + relative)
                + ". " + message;
    }
    announceMessage (message);
}

bool LJuno116AudioProcessorEditor::previewPresetBrowserRow (int row)
{
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
        return false;

    const auto& entry = presetBrowserEntries[static_cast<std::size_t> (row)];
    if (entry.isDirectory || entry.file == presetBrowserPreviewFile)
        return true;

    const auto result = processor.presetManager.previewPreset (entry.file);
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return false;
    }

    presetBrowserPreviewFile = entry.file;
    presetBrowserHasPreview = true;
    return true;
}

void LJuno116AudioProcessorEditor::activatePresetBrowserRow (int row)
{
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
        return;
    const auto& entry = presetBrowserEntries[static_cast<std::size_t> (row)];
    if (entry.isDirectory)
    {
        presetBrowserDirectory = entry.file;
        if (! processor.presetManager.isFactoryProtected (presetBrowserDirectory))
            rememberWritablePresetDirectory (presetBrowserDirectory);
        refreshPresetBrowser();
        focusPresetBrowserAndAnnounce();
        return;
    }
    if (! previewPresetBrowserRow (row))
        return;

    const auto result = processor.presetManager.commitPresetPreview (entry.file);
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return;
    }

    closePresetBrowser (false);
    announcePage();
}

void LJuno116AudioProcessorEditor::goToParentPresetFolder()
{
    const auto root = processor.presetManager.getLibraryRoot();
    if (presetBrowserDirectory == root)
        return;
    const auto parent = presetBrowserDirectory.getParentDirectory();
    if (! processor.presetManager.isInsideLibrary (parent))
        return;
    const auto previousDirectoryName = presetBrowserDirectory.getFileName();
    presetBrowserDirectory = parent;
    if (! processor.presetManager.isFactoryProtected (presetBrowserDirectory))
        rememberWritablePresetDirectory (presetBrowserDirectory);
    {
        const juce::ScopedValueSetter suppressAnnouncements (
            suppressPresetBrowserAnnouncement, true);
        refreshPresetBrowser();
        for (int row = 0; row < static_cast<int> (presetBrowserEntries.size()); ++row)
            if (presetBrowserEntries[static_cast<std::size_t> (row)].isDirectory
                && presetBrowserEntries[static_cast<std::size_t> (row)].name == previousDirectoryName)
            {
                presetBrowser.selectRow (row);
                break;
            }
    }
    focusPresetBrowserAndAnnounce();
}

void LJuno116AudioProcessorEditor::rememberWritablePresetDirectory (const juce::File& directory)
{
    const auto root = processor.presetManager.getLibraryRoot();
    if (! directory.isDirectory() || ! processor.presetManager.isInsideLibrary (directory)
        || processor.presetManager.isFactoryProtected (directory))
        return;

    processor.parameters.state.setProperty (
        presetWritableDirectoryState,
        directory == root ? juce::String (".") : directory.getRelativePathFrom (root), nullptr);
}

juce::File LJuno116AudioProcessorEditor::getRememberedWritablePresetDirectory() const
{
    if (! processor.parameters.state.hasProperty (presetWritableDirectoryState))
        return {};

    const auto root = processor.presetManager.getLibraryRoot();
    const auto relative = processor.parameters.state.getProperty (
        presetWritableDirectoryState).toString();
    const auto candidate = relative.isEmpty() || relative == "."
                         ? root : root.getChildFile (relative);
    if (candidate.isDirectory() && processor.presetManager.isInsideLibrary (candidate)
        && ! processor.presetManager.isFactoryProtected (candidate))
        return candidate;
    return {};
}

void LJuno116AudioProcessorEditor::showPresetBrowserContextMenu()
{
    if (! presetBrowserOpen || presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
        return;

    const auto row = presetBrowser.getSelectedRow();
    const auto hasSelection = juce::isPositiveAndBelow (
        row, static_cast<int> (presetBrowserEntries.size()));
    const auto canRename = hasSelection
                        && ! processor.presetManager.isFactoryProtected (
                               presetBrowserEntries[static_cast<std::size_t> (row)].file);
    const auto canCreateFolder = ! processor.presetManager.isFactoryProtected (presetBrowserDirectory);

    juce::PopupMenu menu;
    menu.setLookAndFeel (presetMenuLookAndFeel.get());
    menu.addItem (1, "New folder", canCreateFolder);
    menu.addItem (2, "Rename", canRename);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBrowser),
        [safeThis = juce::Component::SafePointer (this)] (int result)
        {
            if (safeThis == nullptr)
                return;
            if (result == 1)
            {
                safeThis->showPresetBrowserNewFolder();
                return;
            }
            if (result == 2)
            {
                safeThis->showPresetBrowserRename();
                return;
            }

            juce::Timer::callAfterDelay (50, [safeThis]
            {
                if (safeThis != nullptr && safeThis->presetBrowserOpen)
                    safeThis->presetBrowser.grabKeyboardFocus();
            });
        });
}

void LJuno116AudioProcessorEditor::showPresetBrowserRename()
{
    if (! presetBrowserOpen || presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
        return;
    const auto row = presetBrowser.getSelectedRow();
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
    {
        announceMessage ("Select a preset or folder to rename");
        return;
    }

    const auto& entry = presetBrowserEntries[static_cast<std::size_t> (row)];
    if (processor.presetManager.isFactoryProtected (entry.file))
    {
        announceMessage ("Factory is read only");
        return;
    }

    presetBrowserNameEditMode = PresetBrowserNameEditMode::rename;
    presetBrowserNameEditTarget = entry.file;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
        component->setEnabled (false);

    presetSaveLabel.setTitle (entry.isDirectory ? "Rename folder" : "Rename preset");
    presetSaveLabel.setText ("New name", juce::dontSendNotification);
    presetSaveName.setTitle (entry.isDirectory ? "Folder name" : "Preset name");
    presetSaveName.setDescription ("Type the new name");
    presetSaveConfirm.setButtonText ("Rename");
    presetSaveCancel.setDescription ("Cancels rename. Shortcut Alt+C");
    for (auto* component : std::array<juce::Component*, 4> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    presetSaveName.setText (entry.name, false);
    repaint();
    focusPresetNameEditor (true);
}

void LJuno116AudioProcessorEditor::showPresetBrowserNewFolder()
{
    if (! presetBrowserOpen || presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
        return;
    if (processor.presetManager.isFactoryProtected (presetBrowserDirectory))
    {
        announceMessage ("Factory is read only");
        return;
    }

    presetBrowserNameEditMode = PresetBrowserNameEditMode::newFolder;
    presetBrowserNameEditTarget = presetBrowserDirectory;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
        component->setEnabled (false);

    presetSaveLabel.setTitle ("New folder");
    presetSaveLabel.setText ("Folder name", juce::dontSendNotification);
    presetSaveName.setTitle ("Folder name");
    presetSaveName.setDescription ("Type a name for the new folder");
    presetSaveConfirm.setButtonText ("Create");
    presetSaveCancel.setDescription ("Cancels new folder. Shortcut Alt+C");
    for (auto* component : std::array<juce::Component*, 4> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    presetSaveName.clear();
    repaint();
    focusPresetNameEditor (false);
}

void LJuno116AudioProcessorEditor::closePresetBrowserNameEdit (bool announceCurrentRow)
{
    if (presetBrowserNameEditMode == PresetBrowserNameEditMode::none)
        return;

    presetBrowserNameEditMode = PresetBrowserNameEditMode::none;
    presetBrowserNameEditTarget = {};
    for (auto* component : std::array<juce::Component*, 4> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel })
        component->setVisible (false);
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
        component->setEnabled (true);

    presetSaveLabel.setTitle ("Save preset");
    presetSaveLabel.setText ("Preset name", juce::dontSendNotification);
    presetSaveName.setTitle ("Preset name");
    presetSaveName.setDescription ("Type a name for the current patch");
    presetSaveConfirm.setButtonText ("Save");
    presetSaveCancel.setDescription ("Closes Save preset without saving. Shortcut Alt C");
    repaint();

    if (! presetBrowserOpen || ! announceCurrentRow)
        return;
    presetBrowser.grabKeyboardFocus();
    const auto row = presetBrowser.getSelectedRow();
    if (juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
        announcePresetBrowserRow (row, false);
}

void LJuno116AudioProcessorEditor::commitPresetBrowserNameEdit()
{
    if (presetBrowserNameEditMode == PresetBrowserNameEditMode::none)
        return;

    if (presetBrowserNameEditMode == PresetBrowserNameEditMode::newFolder)
    {
        juce::File createdFolder;
        const auto result = processor.presetManager.createUserFolder (
            presetBrowserNameEditTarget, presetSaveName.getText(), createdFolder);
        if (result.failed())
        {
            announceMessage (result.getErrorMessage());
            presetSaveName.grabKeyboardFocus();
            return;
        }

        closePresetBrowserNameEdit (false);
        presetBrowserDirectory = createdFolder;
        rememberWritablePresetDirectory (presetBrowserDirectory);
        refreshPresetBrowser();
        presetBrowser.grabKeyboardFocus();
        announceMessage ("Folder created. " + createdFolder.getFileName());
        return;
    }

    const auto originalEntry = presetBrowserNameEditTarget;
    const auto originalWasDirectory = originalEntry.isDirectory();
    const auto oldPreview = presetBrowserPreviewFile;
    const auto root = processor.presetManager.getLibraryRoot();
    const auto originalSnapshotPreset = presetBrowserOriginalPatch.hadCurrentPreset
        ? root.getChildFile (presetBrowserOriginalPatch.currentPresetRelativePath)
        : juce::File {};
    juce::File renamedEntry;
    const auto result = processor.presetManager.renameLibraryEntry (
        originalEntry, presetSaveName.getText(), renamedEntry);
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        presetSaveName.grabKeyboardFocus();
        return;
    }

    if (oldPreview == originalEntry)
        presetBrowserPreviewFile = renamedEntry;
    else if (originalWasDirectory && oldPreview.isAChildOf (originalEntry))
        presetBrowserPreviewFile = renamedEntry.getChildFile (
            oldPreview.getRelativePathFrom (originalEntry));

    if (presetBrowserOriginalPatch.hadCurrentPreset)
    {
        if (originalSnapshotPreset == originalEntry)
            presetBrowserOriginalPatch.currentPresetRelativePath = renamedEntry.getRelativePathFrom (root);
        else if (originalWasDirectory && originalSnapshotPreset.isAChildOf (originalEntry))
            presetBrowserOriginalPatch.currentPresetRelativePath = renamedEntry.getChildFile (
                originalSnapshotPreset.getRelativePathFrom (originalEntry)).getRelativePathFrom (root);
    }

    closePresetBrowserNameEdit (false);
    refreshPresetBrowser();
    int renamedRow = -1;
    for (int row = 0; row < static_cast<int> (presetBrowserEntries.size()); ++row)
    {
        if (presetBrowserEntries[static_cast<std::size_t> (row)].file == renamedEntry)
        {
            renamedRow = row;
            break;
        }
    }
    if (renamedRow >= 0)
    {
        const juce::ScopedValueSetter suppressAnnouncements (
            suppressPresetBrowserAnnouncement, true);
        presetBrowser.selectRow (renamedRow);
        presetBrowser.scrollToEnsureRowIsOnscreen (renamedRow);
    }
    presetBrowser.grabKeyboardFocus();
    announceMessage ("Renamed. " + (renamedRow >= 0
        ? getNameForRow (renamedRow) : renamedEntry.getFileNameWithoutExtension()));
}

void LJuno116AudioProcessorEditor::focusPresetNameEditor (bool selectAllText)
{
    // The editor may have just been made visible as part of an overlay.  Wait
    // until the message loop has rebuilt the native accessibility tree, then
    // move accessibility focus as well as keyboard focus.  AccessibilityHandler
    //::grabFocus() notifies UIA clients (NVDA/JAWS/Narrator), unlike relying on
    // Component::grabKeyboardFocus() alone.
    const juce::Component::SafePointer<LJuno116AudioProcessorEditor> safeThis (this);
    juce::MessageManager::callAsync ([safeThis, selectAllText]
    {
        if (safeThis == nullptr || ! safeThis->presetSaveName.isShowing()
            || ! safeThis->presetSaveName.isEnabled())
            return;

        auto& editor = safeThis->presetSaveName;
        editor.setAccessible (true);
        editor.setWantsKeyboardFocus (true);

        // Recreate the handler after visibility/title changes so the native UIA
        // element has the current editable-text role, title and description.
        editor.invalidateAccessibilityHandler();
        if (auto* handler = editor.getAccessibilityHandler())
            handler->grabFocus();
        else
            editor.grabKeyboardFocus();

        if (selectAllText)
            editor.selectAll();
    });
}

void LJuno116AudioProcessorEditor::showPresetSave()
{
    if (presetSaveOpen)
        return;
    const auto result = processor.presetManager.ensureLibraryExists();
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return;
    }
    if (presetBrowserOpen)
        closePresetBrowser (true, false);
    else
        rememberOverlayReturnFocus();
    presetSaveOpen = true;
    presetOverwriteConfirmationOpen = false;
    presetOverwriteFile = {};
    const auto currentPreset = processor.presetManager.getCurrentPresetFile();
    presetSaveDirectory = getRememberedWritablePresetDirectory();
    if (! presetSaveDirectory.isDirectory())
    {
        const auto currentDirectory = currentPreset.existsAsFile()
                                    ? currentPreset.getParentDirectory() : juce::File {};
        presetSaveDirectory = currentDirectory.isDirectory()
                           && processor.presetManager.isInsideLibrary (currentDirectory)
                           && ! processor.presetManager.isFactoryProtected (currentDirectory)
                         ? currentDirectory : processor.presetManager.getLibraryRoot();
    }
    if (processor.presetManager.isFactoryProtected (presetSaveDirectory))
        presetSaveDirectory = processor.presetManager.getLibraryRoot();
    rememberWritablePresetDirectory (presetSaveDirectory);
    setMainControlsEnabled (false);
    for (auto* component : std::array<juce::Component*, 4> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    auto saveName = currentPreset.existsAsFile()
                  ? currentPreset.getFileNameWithoutExtension().trim() : juce::String();
    if (saveName.length() > 6 && saveName.substring (0, 3).containsOnly ("0123456789")
        && saveName.substring (3, 6) == " - ")
        saveName = saveName.substring (6).trim();
    presetSaveName.setText (saveName, false);
    repaint();
    focusPresetNameEditor (true);
}

void LJuno116AudioProcessorEditor::closePresetSave (bool restoreFocus)
{
    if (! presetSaveOpen)
        return;
    presetSaveOpen = false;
    presetOverwriteConfirmationOpen = false;
    presetOverwriteFile = {};
    presetSaveDirectory = {};
    for (auto* component : std::array<juce::Component*, 8> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel,
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
        component->setVisible (false);
    setMainControlsEnabled (true);
    repaint();
    if (restoreFocus)
        restoreOverlayReturnFocus (savePreset);
}

void LJuno116AudioProcessorEditor::commitPresetSave()
{
    if (presetOverwriteConfirmationOpen)
        return;

    juce::File savedFile;
    const auto result = processor.presetManager.savePreset (
        presetSaveName.getText(), presetSaveDirectory, savedFile);
    if (result.failed())
    {
        if (savedFile.existsAsFile())
        {
            showPresetOverwriteConfirmation (savedFile);
            return;
        }
        announceMessage (result.getErrorMessage());
        presetSaveName.grabKeyboardFocus();
        return;
    }
    const auto name = savedFile.getFileNameWithoutExtension();
    closePresetSave();
    announceMessage ("Preset saved. " + name);
}

void LJuno116AudioProcessorEditor::showPresetOverwriteConfirmation (
    const juce::File& existingFile)
{
    presetOverwriteConfirmationOpen = true;
    presetOverwriteFile = existingFile;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel })
        component->setVisible (false);

    const auto name = existingFile.getFileNameWithoutExtension();
    presetOverwriteLabel.setText (
        "Preset " + name + " already exists. Overwrite?",
        juce::dontSendNotification);
    presetOverwriteLabel.setTitle ("Overwrite preset confirmation");
    presetOverwriteYes.setDescription ("Overwrites the existing preset");
    presetOverwriteNo.setDescription (
        "Does not overwrite and returns to the preset name. Default choice");
    presetOverwriteClose.setDescription (
        "Closes Save preset and cancels the save. Shortcut Alt C");
    for (auto* component : std::array<juce::Component*, 4> {
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    repaint();

    // No is deliberately the default. Moving focus after the accessibility
    // tree has updated lets NVDA, JAWS and Narrator announce the question and
    // its safe choice reliably.
    juce::MessageManager::callAsync ([safeThis = juce::Component::SafePointer (this)]
    {
        if (safeThis != nullptr && safeThis->presetOverwriteConfirmationOpen)
        {
            safeThis->presetOverwriteNo.grabKeyboardFocus();
            safeThis->announceMessage (
                safeThis->presetOverwriteLabel.getText() + " No");
        }
    });
}

void LJuno116AudioProcessorEditor::dismissPresetOverwriteConfirmation()
{
    if (! presetOverwriteConfirmationOpen)
        return;
    presetOverwriteConfirmationOpen = false;
    presetOverwriteFile = {};
    for (auto* component : std::array<juce::Component*, 4> {
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
        component->setVisible (false);
    for (auto* component : std::array<juce::Component*, 4> {
             &presetSaveLabel, &presetSaveName, &presetSaveConfirm, &presetSaveCancel })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    repaint();
    focusPresetNameEditor (true);
    announceMessage ("Preset not overwritten. Enter another name");
}

void LJuno116AudioProcessorEditor::confirmPresetOverwrite()
{
    if (! presetOverwriteConfirmationOpen || ! presetOverwriteFile.existsAsFile())
    {
        dismissPresetOverwriteConfirmation();
        return;
    }

    juce::File savedFile;
    const auto result = processor.presetManager.savePreset (
        presetSaveName.getText(), presetSaveDirectory, savedFile, true);
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return;
    }
    const auto name = savedFile.getFileNameWithoutExtension();
    closePresetSave();
    announceMessage ("Preset overwritten. " + name);
}

void LJuno116AudioProcessorEditor::showPresetDeleteConfirmation()
{
    if (! presetBrowserOpen || presetDeleteConfirmationOpen)
        return;

    const auto row = presetBrowser.getSelectedRow();
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size()))
        || presetBrowserEntries[static_cast<std::size_t> (row)].isDirectory)
    {
        announceMessage ("Select a preset to delete");
        return;
    }
    if (processor.presetManager.isFactoryProtected (
            presetBrowserEntries[static_cast<std::size_t> (row)].file))
    {
        announceMessage ("Factory is read only");
        return;
    }

    presetDeleteConfirmationOpen = true;
    presetDeleteFile = presetBrowserEntries[static_cast<std::size_t> (row)].file;
    presetDeleteRow = row;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
        component->setEnabled (false);

    const auto name = presetBrowserEntries[static_cast<std::size_t> (row)].name;
    presetOverwriteLabel.setTitle ("Delete preset confirmation");
    presetOverwriteLabel.setText (
        "Delete preset " + name + "?", juce::dontSendNotification);
    presetOverwriteYes.setDescription ("Deletes the selected preset");
    presetOverwriteNo.setDescription (
        "Does not delete and returns to the preset browser. Default choice");
    presetOverwriteClose.setDescription (
        "Cancels deletion and returns to the preset browser. Shortcut Alt C");
    for (auto* component : std::array<juce::Component*, 4> {
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
    {
        component->setVisible (true);
        component->toFront (false);
    }
    repaint();

    juce::MessageManager::callAsync ([safeThis = juce::Component::SafePointer (this)]
    {
        if (safeThis != nullptr && safeThis->presetDeleteConfirmationOpen)
        {
            safeThis->presetOverwriteNo.grabKeyboardFocus();
            safeThis->announceMessage (
                safeThis->presetOverwriteLabel.getText() + " No");
        }
    });
}

void LJuno116AudioProcessorEditor::dismissPresetDeleteConfirmation()
{
    if (! presetDeleteConfirmationOpen)
        return;

    presetDeleteConfirmationOpen = false;
    presetDeleteFile = {};
    presetDeleteRow = -1;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
        component->setVisible (false);
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
        component->setEnabled (true);
    repaint();
    presetBrowser.grabKeyboardFocus();
    const auto row = presetBrowser.getSelectedRow();
    announceMessage ("Preset not deleted. " + getNameForRow (row));
}

void LJuno116AudioProcessorEditor::confirmPresetDelete()
{
    if (! presetDeleteConfirmationOpen)
        return;

    const auto file = presetDeleteFile;
    const auto deletedRow = presetDeleteRow;
    const auto name = juce::isPositiveAndBelow (
        deletedRow, static_cast<int> (presetBrowserEntries.size()))
        ? presetBrowserEntries[static_cast<std::size_t> (deletedRow)].name
        : file.getFileNameWithoutExtension();
    const auto result = processor.presetManager.deletePreset (file);
    if (result.failed())
    {
        announceMessage (result.getErrorMessage());
        return;
    }

    const auto root = processor.presetManager.getLibraryRoot();
    if (presetBrowserOriginalPatch.hadCurrentPreset
        && root.getChildFile (presetBrowserOriginalPatch.currentPresetRelativePath) == file)
    {
        presetBrowserOriginalPatch.hadCurrentPreset = false;
        presetBrowserOriginalPatch.currentPresetRelativePath.clear();
    }
    if (presetBrowserPreviewFile == file)
        presetBrowserPreviewFile = {};

    presetDeleteConfirmationOpen = false;
    presetDeleteFile = {};
    presetDeleteRow = -1;
    for (auto* component : std::array<juce::Component*, 4> {
             &presetOverwriteLabel, &presetOverwriteYes, &presetOverwriteNo,
             &presetOverwriteClose })
        component->setVisible (false);
    for (auto* component : std::array<juce::Component*, 4> {
             &presetBrowserPath, &presetBrowser, &presetBrowserBack, &presetBrowserClose })
        component->setEnabled (true);

    refreshPresetBrowser (deletedRow);
    const auto row = presetBrowser.getSelectedRow();
    if (row >= 0)
        previewPresetBrowserRow (row);
    repaint();
    presetBrowser.grabKeyboardFocus();
    announceMessage ("Preset deleted. " + name
        + (row >= 0 ? ". " + getNameForRow (row) : ". Empty folder"));
}

int LJuno116AudioProcessorEditor::getNumRows()
{
    return static_cast<int> (presetBrowserEntries.size());
}

void LJuno116AudioProcessorEditor::paintListBoxItem (int row, juce::Graphics& g,
                                                      int width, int height,
                                                      bool selected)
{
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
        return;
    if (selected)
        g.fillAll (c64LightBlue);
    g.setFont (c64Font (16.0f, true));
    g.setColour (selected ? c64Blue : c64LightBlue);
    g.drawText (getNameForRow (row), 8, 0, width - 16, height,
                juce::Justification::centredLeft, true);
}

juce::String LJuno116AudioProcessorEditor::getNameForRow (int row)
{
    if (! juce::isPositiveAndBelow (row, static_cast<int> (presetBrowserEntries.size())))
        return {};
    const auto& entry = presetBrowserEntries[static_cast<std::size_t> (row)];
    return juce::String (row + 1) + ". "
         + (entry.isDirectory ? "Category " : "") + entry.name;
}

void LJuno116AudioProcessorEditor::selectedRowsChanged (int row)
{
    if (! presetBrowserOpen || suppressPresetBrowserAnnouncement)
        return;

    if (previewPresetBrowserRow (row) && presetBrowser.hasKeyboardFocus (true))
        announcePresetBrowserRow (row, false);
}

void LJuno116AudioProcessorEditor::returnKeyPressed (int row)
{
    activatePresetBrowserRow (row);
}

void LJuno116AudioProcessorEditor::releaseKeyboardThemeKeys()
{
    if (keyboardThemeShortcutDown && (shortcutSettings.get ("theme") == ljuno::shortcuts::disabledChord
        || ! juce::KeyPress::isKeyCurrentlyDown (shortcutSettings.get ("theme").code)))
        keyboardThemeShortcutDown = false;
}

bool LJuno116AudioProcessorEditor::keyStateChanged (bool isKeyDown, juce::Component*)
{
    if (! isKeyDown) releaseKeyboardThemeKeys();
    return false;
}

unsigned LJuno116AudioProcessorEditor::midiShortcutScope() const
{
    using namespace ljuno::shortcuts;
    if (!isShowing()) return 0;
    if (shortcutEditor.isVisible()) return shortcutEditor.isMidiLearning() ? ljuno::midiCommands::learn : 0;
    if (juce::Component::getCurrentlyModalComponent() != nullptr) return 0;
    if (sequencerEditorOpen)
    {
        if (songView && songConfirmClear) return 0;
        return midiEntryActive ? midiEntry : sequencerParameterPickerOpen ? picker : songView ? song : steps;
    }
    return mainShortcutContext() ? general : 0;
}
void LJuno116AudioProcessorEditor::syncMidiShortcutMode (bool force)
{
    const auto scope = midiShortcutScope();
    processor.midiCommandRouter.setMode (scope, force);
    // With no MIDI assignments or learn session, there is no UI polling.
    if (shortcutSettings.hasMidiBindings() || scope == ljuno::midiCommands::learn)
    {
        if (!midiShortcutTimer.isTimerRunning()) midiShortcutTimer.startTimer (20);
    }
    else midiShortcutTimer.stopTimer();
}
void LJuno116AudioProcessorEditor::drainMidiShortcuts()
{
    auto& router = processor.midiCommandRouter;
    syncMidiShortcutMode();
    ljuno::midiCommands::Action action;
    // Bound the amount of UI work per timer tick even with dense CC streams.
    for (int count = 0; count < 32 && router.pop (action); ++count)
    {
        if (action.token != router.token()) continue;
        if (action.row < 0) shortcutEditor.acceptMidi (action.event);
        else dispatchMidiShortcut (action.row);
        syncMidiShortcutMode();
    }
}
void LJuno116AudioProcessorEditor::dispatchMidiShortcut (int row)
{
    using namespace ljuno::shortcuts;
    if (!juce::isPositiveAndBelow (row, static_cast<int> (definitions.size()))) return;
    const auto& definition = definitions[static_cast<size_t> (row)];
    const unsigned scope = midiShortcutScope();
    if ((definition.scopes & scope) == 0) return;
    const auto id = juce::String (definition.id);
    if (id == "editShortcuts") { openShortcutEditor(); return; }
    if (definition.section != nullptr)
    {
        for (int page = 0; page < static_cast<int> (std::size (ljuno::generated::pages)); ++page)
        {
            if (juce::String (ljuno::generated::pages[static_cast<size_t> (page)].name) != definition.section) continue;
            pageSelector.setSelectedId (page + 1, juce::dontSendNotification);
            updateParameterList(); announcePage(); requestShortcutFocus (parameterSelector); break;
        }
        return;
    }
    if (id == "sequencer" && sequencerEditorOpen) { closeSequencerEditor(); return; }
    // Dispatch by stable command ID/default, not the current keyboard binding.
    // An unassigned or disabled keyboard shortcut must remain usable by MIDI.
    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    if (focused == nullptr || !isParentOf (focused))
        focused = sequencerEditorOpen ? static_cast<juce::Component*> (&sequencerEditorPanel) : static_cast<juce::Component*> (&parameterSelector);
    if (id == "theme") keyboardThemeShortcutDown = false;
    dispatchKeyPressed (toKey (definition.original), focused);
    if (id == "theme") keyboardThemeShortcutDown = false;
}

bool LJuno116AudioProcessorEditor::mainShortcutContext() const
{
    return ! shortcutEditor.isVisible() && ! aboutOpen && ! sequencerEditorOpen
        && ! presetBrowserOpen && ! presetSaveOpen && ! presetOverwriteConfirmationOpen
        && ! presetDeleteConfirmationOpen && presetBrowserNameEditMode == PresetBrowserNameEditMode::none;
}

void LJuno116AudioProcessorEditor::updateShortcutHints()
{
    const auto hint = [this] (const char* id)
    {
        auto text = shortcutSettings.hint (id);
        const auto row = ljuno::shortcuts::indexOf (id);
        if (row >= 0)
        {
            const auto binding = shortcutSettings.getMidi (row);
            if (binding.kind != ljuno::midiCommands::none)
            {
                if (text.isNotEmpty()) text += ", ";
                text += "MIDI: " + ljuno::shortcuts::midiName (binding);
            }
        }
        return text;
    };
    pageSelector.shortcutHint = hint ("section");
    parameterSelector.shortcutHint = hint ("grid");
    parameterValue.shortcutHint = hint ("value");
    // Remove stale focus hints; next entry exposes the current binding.
    pageSelector.setLineReadingMode();
    parameterSelector.setLineReadingMode();
    parameterValue.setLineReadingMode();
    sequencerButton.setDescription (hint ("sequencer"));
    resetParameter.setDescription (hint ("reset"));
    initializeSynth.setDescription (hint ("initialize"));
    loadPreset.setDescription (hint ("browser"));
    savePreset.setDescription (hint ("save"));
    help.setDescription (hint ("help"));
    aboutButton.setDescription (hint ("about"));
    editShortcutsButton.setDescription (hint ("editShortcuts"));
}

void LJuno116AudioProcessorEditor::openShortcutEditor()
{
    if (! mainShortcutContext()) return;
    rememberOverlayReturnFocus();
    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    shortcutReturnToNumeric = focused != nullptr && parameterValue.isParentOf (focused)
        && dynamic_cast<juce::TextEditor*> (focused) != nullptr;
    cancelPendingUpdate();
    pendingShortcutFocusTarget = nullptr;
    parameterValue.hideTextBox (false);
    shortcutSettings = ljuno::shortcuts::Settings::load();
    shortcutSettings.publishMidi (processor.midiCommandRouter);
    updateShortcutHints();
    setMainControlsEnabled (false);
    shortcutEditor.open (shortcutSettings);
    syncMidiShortcutMode (true);
}

void LJuno116AudioProcessorEditor::closeShortcutEditor()
{
    if (! shortcutEditor.isVisible()) return;
    shortcutEditor.setVisible (false);
    syncMidiShortcutMode (true);
    setMainControlsEnabled (true);
    if (shortcutReturnToNumeric)
    {
        shortcutReturnToNumeric = false;
        overlayReturnFocusTarget = nullptr;
        parameterValue.showTextBox();
    }
    else restoreOverlayReturnFocus (parameterSelector);
}

bool LJuno116AudioProcessorEditor::handleMappedControlShortcut (const juce::KeyPress& key, juce::Component& source)
{
    if (! mainShortcutContext()) return false;
    const auto chord = ljuno::shortcuts::fromKey (key);
    const bool directKeyboardKey = &source == &parameterSelector && parameterSelector.isKeyboardTheme()
        && chord.mods == 0 && ljuno::parameterKeyboard::keyOffset (chord.code) >= 0;
    const bool cyclicSectionKey = chord.mods == (ljuno::shortcuts::alt | ljuno::shortcuts::shift)
        && chord.code >= 'A' && chord.code <= 'Z';
    if (directKeyboardKey || cyclicSectionKey || shortcutSettings.assigned (chord) >= 0
        || shortcutSettings.original (chord) >= 0)
        return keyPressed (key, &source);
    return false;
}

bool LJuno116AudioProcessorEditor::keyPressed (const juce::KeyPress& physicalKey,
                                                juce::Component* originatingComponent)
{
    struct ScopeRefresh
    {
        LJuno116AudioProcessorEditor& owner;
        ~ScopeRefresh() { owner.syncMidiShortcutMode(); }
    } refreshScope {*this};
    if (shortcutEditor.isVisible()) return false;
    if (sequencerEditorOpen)
    {
        using namespace ljuno::shortcuts;
        // Confirmation gestures are fixed, local safety controls, not commands
        // that may accidentally be redirected to another destructive action.
        if (songView && songConfirmClear) return handleSongEditorKey (physicalKey);
        const unsigned scope = midiEntryActive ? midiEntry : sequencerParameterPickerOpen ? picker : songView ? song : steps;
        const auto chord = fromKey (physicalKey);
        if (const auto row = shortcutSettings.assigned (chord, scope); row >= 0)
        {
            const auto& definition = definitions[static_cast<size_t> (row)];
            if (juce::String (definition.id) == "sequencer")
            {
                closeSequencerEditor();
                return true;
            }
            // Run the established command path, including transactions,
            // step audition, MIDI entry and undo. Never recurse into remapping.
            const auto original = definition.original;
            const auto handled = dispatchKeyPressed (toKey (original), originatingComponent);
            return handled || chord != original;
        }
        // An explicit assignment always wins. If every exit was disabled,
        // retain an emergency Escape rather than trapping keyboard users.
        if (chord == ljuno::shortcuts::Chord {K::escapeKey, 0})
        {
            const char* localExit = scope == picker ? "picker.close" : scope == midiEntry ? "midi.cancel" : "seq.close";
            if (shortcutSettings.get (localExit) == disabledChord && shortcutSettings.get ("sequencer") == disabledChord)
                return dispatchKeyPressed (physicalKey, originatingComponent);
        }
        // Space in DAW transport mode is a host gesture, not a synthetic key
        // we can forward as another chord. Leave physical Space to the host.
        if (scope != midiEntry && chord == ljuno::shortcuts::Chord {K::spaceKey, 0} && ! spaceControlsSequencerPreview) return false;
        if (shortcutSettings.original (chord, scope) >= 0) return true;
        // The picker retains free incremental search, including Shift search.
        // Other undocumented modifier aliases cannot revive disabled commands.
        if (scope == picker && ljunoParameterSearchCharacter (physicalKey) != 0)
            return dispatchKeyPressed (physicalKey, originatingComponent);
        return true;
    }
    if (mainShortcutContext())
    {
        const auto chord = ljuno::shortcuts::fromKey (physicalKey);
        // A focused button uses native activation keys, not a global shortcut.
        // Consume Space here before the main transport handler can see it.
        if (originatingComponent == &editShortcutsButton && chord.mods == 0
            && (chord.code == juce::KeyPress::returnKey || chord.code == juce::KeyPress::spaceKey))
        {
            editShortcutsButton.triggerClick();
            return true;
        }
        if (const auto row = shortcutSettings.assigned (chord); row >= 0)
        {
            const auto& definition = ljuno::shortcuts::definitions[static_cast<size_t> (row)];
            if (juce::String (definition.id) == "editShortcuts")
            {
                openShortcutEditor();
                return true;
            }
            if (definition.section != nullptr)
            {
                for (int page = 0; page < static_cast<int> (std::size (ljuno::generated::pages)); ++page)
                {
                    if (juce::String (ljuno::generated::pages[static_cast<size_t> (page)].name) != definition.section)
                        continue;
                    pageSelector.setSelectedId (page + 1, juce::dontSendNotification);
                    updateParameterList();
                    announcePage();
                    requestShortcutFocus (parameterSelector);
                    break;
                }
                return true;
            }
            const auto original = definition.original;
            const auto handled = dispatchKeyPressed (ljuno::shortcuts::toKey (original), originatingComponent);
            return handled || chord != original;
        }
        // A reassigned default is no longer an active alias.
        if (shortcutSettings.original (chord) >= 0) return true;
    }
    return dispatchKeyPressed (physicalKey, originatingComponent);
}

bool LJuno116AudioProcessorEditor::dispatchKeyPressed (const juce::KeyPress& key,
                                                juce::Component* originatingComponent)
{
    const auto keyCode = key.getKeyCode();
    const auto gridCharacter = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
    if (! aboutOpen)
    {
        // Grid, Value, Alt+D page selector and numeric Value's temporary TextEditor.
        // Native JUCE controls may consume Ctrl+Shift+A; this KeyListener path
        // and each main control's keyPressed override cover both routes.
        juce::Component& source = originatingComponent != nullptr
            ? *originatingComponent : static_cast<juce::Component&> (parameterSelector);
        if (handleAutomationShortcut (key, source)) return true;
    }

    if (key.getModifiers().isAltDown() && (gridCharacter == '.' || keyCode == '.'))
    {
        adjustGridRows (1);
        return true;
    }
    if (key.getModifiers().isAltDown() && (gridCharacter == ',' || keyCode == ','))
    {
        adjustGridRows (-1);
        return true;
    }

    if (aboutOpen)
    {
        const auto aboutCharacter = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        if (keyCode == juce::KeyPress::escapeKey
            || (key.getModifiers().isAltDown() && aboutCharacter == 'c'))
        {
            closeAbout();
            return true;
        }

        if (keyCode == juce::KeyPress::tabKey)
        {
            const bool backwards = key.getModifiers().isShiftDown();
            juce::Component* target = nullptr;
            if (! backwards)
            {
                if (originatingComponent == &aboutInfo) target = &aboutProject;
                else if (originatingComponent == &aboutProject) target = &aboutContact;
                else if (originatingComponent == &aboutContact) target = &aboutClose;
                else target = &aboutInfo;
            }
            else
            {
                if (originatingComponent == &aboutInfo) target = &aboutClose;
                else if (originatingComponent == &aboutClose) target = &aboutContact;
                else if (originatingComponent == &aboutContact) target = &aboutProject;
                else target = &aboutInfo;
            }

            if (target != nullptr)
            {
                juce::AccessibilityHandler::clearCurrentlyFocusedHandler();
                target->grabKeyboardFocus();
                if (auto* handler = target->getAccessibilityHandler())
                    handler->grabFocus();
            }
            return true;
        }

        if (originatingComponent == &aboutInfo && navigateAboutText (key))
            return true;

        if (keyCode == juce::KeyPress::returnKey && originatingComponent == &aboutInfo)
        {
            closeAbout();
            return true;
        }

        if (keyCode == juce::KeyPress::returnKey || key.getTextCharacter() == ' ')
        {
            if (originatingComponent == &aboutProject)
            {
                openProjectPage();
                return true;
            }
            if (originatingComponent == &aboutContact)
            {
                openContactEmail();
                return true;
            }
            if (originatingComponent == &aboutClose)
            {
                closeAbout();
                return true;
            }
        }

        // About is modal. Alt shortcuts and unrelated keys are swallowed so
        // they cannot act on the controls behind the About panel.
        if (key.getModifiers().isAltDown())
            return true;

        return true;
    }

    // Alt+P controls Space consistently from parameter pages, Alt+Q (including
    // the Parameters picker) and the preset browser. Do not hijack modal
    // confirmations, preset name editing or numeric/text input fields.
    const auto altP = key.getModifiers().isAltDown()
        && ! key.getModifiers().isCtrlDown() && ! key.getModifiers().isCommandDown()
        && ! key.getModifiers().isShiftDown()
        && (gridCharacter == 'p' || keyCode == 'p' || keyCode == 'P');
    const auto modalInput = presetSaveOpen || presetOverwriteConfirmationOpen
        || presetDeleteConfirmationOpen
        || presetBrowserNameEditMode != PresetBrowserNameEditMode::none;
    // Local micro-preview is never delegated to REAPER, unlike ordinary Space.
    // Ctrl+P chooses its duration; Ctrl+Space always auditions that range.
    if (sequencerEditorOpen && ! songView && ! modalInput)
    {
        const bool ctrl = key.getModifiers().isCtrlDown();
        const bool alt = key.getModifiers().isAltDown();
        const bool shift = key.getModifiers().isShiftDown();
        if (ctrl && ! alt && ! shift
            && (gridCharacter == 'p' || keyCode == 'p' || keyCode == 'P'
                || key.getTextCharacter() == 16))
        {
            cycleSequencerStepAuditionMode();
            return true;
        }
        if (ctrl && ! alt && ! shift && keyCode == juce::KeyPress::spaceKey)
        {
            auditionSequencerStep (true);
            return true;
        }
    }

    if (sequencerEditorOpen && midiEntryActive)
    {
        // During Step Entry, Space belongs to the step editor, not the DAW;
        // unrelated host/preview shortcuts must not change the recording mode.
        if (key.getModifiers().isAltDown()
            && (gridCharacter == 'q' || keyCode == 'q' || keyCode == 'Q'))
        { closeSequencerEditor(); return true; }
        return handleSequencerEditorKey (key);
    }
    if (altP && ! modalInput)
    {
        juce::Component& announcer = sequencerParameterPickerOpen
            ? static_cast<juce::Component&> (sequencerParameterPicker)
            : sequencerEditorOpen ? static_cast<juce::Component&> (sequencerEditorPanel)
            : presetBrowserOpen ? static_cast<juce::Component&> (presetBrowser)
            : originatingComponent != nullptr ? *originatingComponent
            : static_cast<juce::Component&> (parameterSelector);
        switchSpaceTransport (announcer);
        return true;
    }
    // Global preview-mode selection works in the normal grids, Alt+Q Steps,
    // Alt+Q Song and parameter picker. Alt+P remains the transport selector.
    const bool altM = key.getModifiers().isAltDown()
        && ! key.getModifiers().isCtrlDown()
        && ! key.getModifiers().isShiftDown()
        && (gridCharacter == 'm' || keyCode == 'm' || keyCode == 'M');
    if (altM && ! modalInput && ! presetBrowserOpen)
    {
        juce::Component& announcer = sequencerParameterPickerOpen
            ? static_cast<juce::Component&> (sequencerParameterPicker)
            : sequencerEditorOpen ? static_cast<juce::Component&> (sequencerEditorPanel)
            : originatingComponent != nullptr ? *originatingComponent
            : static_cast<juce::Component&> (parameterSelector);
        changePreviewMode (announcer);
        return true;
    }
    const bool altS = key.getModifiers().isAltDown()
        && ! key.getModifiers().isCtrlDown() && ! key.getModifiers().isShiftDown()
        && (gridCharacter == 's' || keyCode == 's' || keyCode == 'S');
    if (altS && sequencerEditorOpen && ! modalInput)
    {
        if (sequencerParameterPickerOpen) closeSequencerParameterPicker (false);
        songView = ! songView;
        if (songView)
            songTrack = processor.getSelectedSequencerIndex();
        else
        {
            processor.selectSequencerFromEditor (songTrack);
            sequencerEditorSelectedSteps.fill (false);
            clampSequencerEditorToActiveRange();
        }
        // The active editor determines the preview default on every Alt+S
        // transition. Alt+M can still override this until the next switch.
        processor.songs.setSongMode (songView);
        if (sequencerPreviewActive)
            processor.requestSequencerPreview (processor.getSelectedSequencerIndex(), true);
        refreshSequencerEditorPanel (false);
        sequencerEditorPanel.grabKeyboardFocus();
        if (auto* handler = sequencerEditorPanel.getAccessibilityHandler()) handler->grabFocus();
        announceMessageFrom (sequencerEditorPanel,
            songView ? "Song editor, " + (songTrack == 0 ? juce::String ("Layer 1")
                  : songTrack == 1 ? juce::String ("Layer 2") : juce::String ("Noise"))
                  : "Steps editor");
        return true;
    }
    // Ctrl+Up/Down in the main grid navigates the current track's pattern,
    // regardless of which parameter is highlighted. JUCE's Command modifier
    // aliases Ctrl on Windows: never require !isCommandDown here.
    if (! sequencerEditorOpen && ! presetBrowserOpen && ! modalInput
        && key.getModifiers().isCtrlDown() && ! key.getModifiers().isAltDown()
        && ! key.getModifiers().isShiftDown()
        && (keyCode == juce::KeyPress::upKey || keyCode == juce::KeyPress::downKey))
    {
        juce::Component& announcer = originatingComponent != nullptr
            ? *originatingComponent : static_cast<juce::Component&> (parameterSelector);
        changeFocusedPattern (keyCode == juce::KeyPress::upKey ? 1 : -1, announcer);
        return true;
    }

    // Space is either left untouched for the REAPER transport (default), or
    // routed to LJuno's EXISTING three-lane preview, never to a second player.
    // This is handled BEFORE the preset browser and sequencer modal dispatch.
    if (keyCode == juce::KeyPress::spaceKey
        && ! key.getModifiers().isAnyModifierKeyDown() && ! modalInput)
    {
        if (! spaceControlsSequencerPreview)
            return false; // Do not consume REAPER's Space in DAW mode.
        juce::Component& announcer = sequencerParameterPickerOpen
            ? static_cast<juce::Component&> (sequencerParameterPicker)
            : sequencerEditorOpen ? static_cast<juce::Component&> (sequencerEditorPanel)
            : presetBrowserOpen ? static_cast<juce::Component&> (presetBrowser)
            : originatingComponent != nullptr ? *originatingComponent
            : static_cast<juce::Component&> (parameterSelector);
        toggleSequencerPreview (announcer);
        return true;
    }

    if (auto* editor = dynamic_cast<juce::TextEditor*> (originatingComponent);
        editor != nullptr && ! key.getModifiers().isAltDown()
        && ! key.getModifiers().isCtrlDown() && ! key.getModifiers().isCommandDown())
    {
        const auto character = key.getTextCharacter();
        if (juce::CharacterFunctions::isDigit (character) || character == '.')
        {
            // Pass punctuation verbatim. The active screen reader then chooses
            // its pronunciation from the user's language and punctuation rules.
            announceMessageFrom (*editor, juce::String::charToString (character));
            return false;
        }
    }

    if (keyCode == juce::KeyPress::backspaceKey)
        if (auto* editor = dynamic_cast<juce::TextEditor*> (originatingComponent))
        {
            const auto deleted = editor->getProperties()[deletedValueCharacter].toString();
            if (deleted.isNotEmpty())
                announceMessageFrom (*editor, deleted);
            return false;
        }

    if (auto* editor = dynamic_cast<juce::TextEditor*> (originatingComponent);
        editor != nullptr && parameterValue.isParentOf (editor))
    {
        if (keyCode == juce::KeyPress::escapeKey)
        {
            requestShortcutFocus (parameterValue);
            return true;
        }
        if (keyCode == juce::KeyPress::returnKey)
        {
            requestShortcutFocus (parameterSelector);
            return true;
        }
        // All Tab and Ctrl+Tab keys reach the common navigator below.
        // Do not send Ctrl+Tab to Sequencer or swallow the back direction.
    }

    const auto focusControl = [this, originatingComponent] (juce::Component& target)
    {
        if (dynamic_cast<juce::TextEditor*> (originatingComponent) == nullptr)
        {
            target.grabKeyboardFocus();
            return;
        }
        requestShortcutFocus (target);
    };

    const auto lowerCharacter = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());


    if (presetOverwriteConfirmationOpen || presetDeleteConfirmationOpen)
    {
        const auto character = juce::CharacterFunctions::toLowerCase (
            key.getTextCharacter());
        const auto cancelConfirmation = [this]
        {
            if (presetDeleteConfirmationOpen)
                dismissPresetDeleteConfirmation();
            else
                closePresetSave();
        };
        if (keyCode == juce::KeyPress::escapeKey
            || (key.getModifiers().isAltDown() && character == 'c'))
        {
            cancelConfirmation();
            return true;
        }
        if (keyCode == juce::KeyPress::leftKey || keyCode == juce::KeyPress::upKey
            || (! key.getModifiers().isAltDown() && character == 'y'))
        {
            presetOverwriteYes.grabKeyboardFocus();
            return true;
        }
        if (keyCode == juce::KeyPress::rightKey || keyCode == juce::KeyPress::downKey
            || (! key.getModifiers().isAltDown() && character == 'n'))
        {
            presetOverwriteNo.grabKeyboardFocus();
            return true;
        }
        if (keyCode == juce::KeyPress::returnKey)
        {
            if (originatingComponent == &presetOverwriteYes)
            {
                if (presetDeleteConfirmationOpen)
                    confirmPresetDelete();
                else
                    confirmPresetOverwrite();
            }
            else if (originatingComponent == &presetOverwriteClose)
                cancelConfirmation();
            else
            {
                if (presetDeleteConfirmationOpen)
                    dismissPresetDeleteConfirmation();
                else
                    dismissPresetOverwriteConfirmation();
            }
            return true;
        }
        return false;
    }

    if (presetBrowserNameEditMode != PresetBrowserNameEditMode::none)
    {
        const auto character = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        if (keyCode == juce::KeyPress::escapeKey
            || (key.getModifiers().isAltDown() && character == 'c'))
        {
            closePresetBrowserNameEdit();
            return true;
        }
        if (keyCode == juce::KeyPress::returnKey)
        {
            commitPresetBrowserNameEdit();
            return true;
        }
        return false;
    }

    // The preset browser is keyboard-modal. Handle it before any of the
    // plugin-wide Alt/page shortcuts so focus can never escape behind the
    // browser and leave screen-reader accessibility in an inconsistent state.
    if (presetBrowserOpen)
    {
        const auto count = static_cast<int> (presetBrowserEntries.size());
        const auto character = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());

        const auto opensContextMenu = keyCode == applicationMenuKeyCode
            || keyCode == applicationMenuExtendedKeyCode
            || (keyCode == juce::KeyPress::F10Key && key.getModifiers().isShiftDown());
        if (opensContextMenu)
        {
            showPresetBrowserContextMenu();
            return true;
        }
        if (keyCode == juce::KeyPress::F2Key)
        {
            showPresetBrowserRename();
            return true;
        }

        // Keep the historical browser close shortcuts, but suppress every
        // other Alt combination while the browser is open.
        if (key.getModifiers().isAltDown())
        {
            if (character == 'b' || character == 'c')
                closePresetBrowser();
            return true;
        }

        if (keyCode == juce::KeyPress::escapeKey) { closePresetBrowser(); return true; }
        if (keyCode == juce::KeyPress::backspaceKey) { goToParentPresetFolder(); return true; }
        if (keyCode == juce::KeyPress::deleteKey)
        { showPresetDeleteConfirmation(); return true; }
        if (keyCode == juce::KeyPress::returnKey)
        { activatePresetBrowserRow (presetBrowser.getSelectedRow()); return true; }
        if (count > 0 && keyCode == juce::KeyPress::upKey)
        { selectPresetBrowserRow (presetBrowser.getSelectedRow() - 1); return true; }
        if (count > 0 && keyCode == juce::KeyPress::downKey)
        { selectPresetBrowserRow (presetBrowser.getSelectedRow() + 1); return true; }
        if (count > 0 && keyCode == juce::KeyPress::pageUpKey)
        { selectPresetBrowserRow (presetBrowser.getSelectedRow() - 10); return true; }
        if (count > 0 && keyCode == juce::KeyPress::pageDownKey)
        { selectPresetBrowserRow (presetBrowser.getSelectedRow() + 10); return true; }
        if (count > 0 && keyCode == juce::KeyPress::homeKey)
        { selectPresetBrowserRow (0); return true; }
        if (count > 0 && keyCode == juce::KeyPress::endKey)
        { selectPresetBrowserRow (count - 1); return true; }

        if (! key.getModifiers().isAltDown()
            && ! key.getModifiers().isCtrlDown()
            && ! key.getModifiers().isCommandDown()
            && selectNextPresetStartingWith (key.getTextCharacter(),
                                             key.getModifiers().isShiftDown()))
            return true;

        // No other key is allowed to leak to the underlying editor/host while
        // the browser is open. Escape/Enter/navigation above remain active.
        return true;
    }

    if (sequencerEditorOpen && songView)
        return handleSongEditorKey (key);

    if (sequencerEditorOpen
        && (key.getModifiers().isCtrlDown() || key.getModifiers().isCommandDown())
        && ! key.getModifiers().isAltDown())
    {
        // On Windows Ctrl+letter can report an ASCII control character from
        // getTextCharacter() (Ctrl+C == 3, Ctrl+V == 22, etc.).  Prefer the
        // key code and keep both text/control-character fallbacks so these
        // shortcuts work reliably in VST hosts as well as standalone JUCE UI.
        const auto textCharacter = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        const auto normalisedKeyCode = [&key]() -> juce::juce_wchar
        {
            const auto code = key.getKeyCode();
            if (code >= 'A' && code <= 'Z')
                return static_cast<juce::juce_wchar> (code + ('a' - 'A'));
            if (code >= 'a' && code <= 'z')
                return static_cast<juce::juce_wchar> (code);
            return 0;
        }();
        const auto shortcut = normalisedKeyCode != 0 ? normalisedKeyCode
                                                     : (textCharacter >= 1 && textCharacter <= 26
                                                            ? static_cast<juce::juce_wchar> ('a' + textCharacter - 1)
                                                            : textCharacter);
        if (shortcut == 'a' && ! key.getModifiers().isShiftDown()
            && ! sequencerParameterPickerOpen)
        {
            selectVisibleSequencerSteps();
            return true;
        }
        if (shortcut == 'c' && ! sequencerParameterPickerOpen)
        {
            if (key.getModifiers().isShiftDown())
            {
                processor.copyCurrentSequencer();
                announceMessageFrom (sequencerEditorPanel,
                    "Layer " + juce::String (processor.getSelectedSequencerIndex() + 1)
                    + ", Pattern " + juce::String (processor.getSequencerPattern (
                        processor.getSelectedSequencerIndex())) + " copied");
            }
            else
                copySequencerSteps (false);
            return true;
        }
        if (shortcut == 'x' && ! sequencerParameterPickerOpen)
        {
            if (key.getModifiers().isShiftDown())
            {
                const auto lane = processor.getSelectedSequencerIndex();
                const auto pattern = processor.getSequencerPattern (lane);
                processor.cutCurrentSequencer();
                sequencerEditorSelectedSteps.fill (false);
                sequencerEditorParameterIndex = 0;
                clampSequencerEditorToActiveRange();
                refreshSequencerEditorPanel (false);
                announceMessageFrom (sequencerEditorPanel,
                    "Layer " + juce::String (lane + 1)
                    + ", Pattern " + juce::String (pattern) + " cut");
            }
            else
                copySequencerSteps (true);
            return true;
        }
        if (shortcut == 'v' && ! sequencerParameterPickerOpen)
        {
            if (key.getModifiers().isShiftDown())
            {
                const auto lane = processor.getSelectedSequencerIndex();
                const auto pattern = processor.getSequencerPattern (lane);
                if (processor.pasteCurrentSequencer())
                {
                    sequencerEditorSelectedSteps.fill (false);
                    sequencerEditorParameterIndex = 0;
                    clampSequencerEditorToActiveRange();
                    refreshSequencerEditorPanel (false);
                    announceMessageFrom (sequencerEditorPanel,
                        "Layer " + juce::String (lane + 1)
                        + ", Pattern " + juce::String (pattern) + " pasted");
                }
                else
                    announceMessageFrom (sequencerEditorPanel, "Pattern clipboard empty or invalid");
            }
            else
                pasteSequencerSteps();
            return true;
        }
        if (shortcut == 'z')
        {
            const auto redone = key.getModifiers().isShiftDown();
            const auto changed = redone ? processor.redoSequencerEdit()
                                        : processor.undoSequencerEdit();
            if (changed)
            {
                const auto count = processor.getSequencerStepParameterCount (
                    processor.getSelectedSequencerIndex(), sequencerEditorCurrentStep);
                sequencerEditorParameterIndex = count > 0
                    ? juce::jlimit (0, count - 1, sequencerEditorParameterIndex) : 0;
                refreshSequencerEditorPanel (false);
                announceMessageFrom (sequencerEditorPanel, redone ? "Redo" : "Undo");
            }
            else
                announceMessageFrom (sequencerEditorPanel,
                                     redone ? "Nothing to redo" : "Nothing to undo");
            return true;
        }
    }

    if (sequencerParameterPickerOpen)
    {
        const int lane = processor.getSelectedSequencerIndex();
        const int step = sequencerEditorCurrentStep;
        const auto previousStep = processor.getSequencerStep (lane, step);
        auto before = processor.captureSequencerEditSnapshot();
        const auto handled = handleSequencerParameterPickerKey (key);
        processor.commitSequencerEditSnapshot (std::move (before));
        if (lane == processor.getSelectedSequencerIndex()
            && step == sequencerEditorCurrentStep
            && audibleStepChanged (previousStep, processor.getSequencerStep (lane, step)))
            auditionSequencerStep (false);
        return handled;
    }

    if (key.getModifiers().isAltDown() && lowerCharacter == 'q')
    {
        if (sequencerEditorOpen)
            closeSequencerEditor();
        else
            openSequencerEditor();
        return true;
    }

    if (sequencerEditorOpen)
    {
        const int lane = processor.getSelectedSequencerIndex();
        const int step = sequencerEditorCurrentStep;
        const auto previousStep = processor.getSequencerStep (lane, step);
        auto before = processor.captureSequencerEditSnapshot();
        const auto handled = handleSequencerEditorKey (key);
        processor.commitSequencerEditSnapshot (std::move (before));
        if (lane == processor.getSelectedSequencerIndex()
            && step == sequencerEditorCurrentStep
            && audibleStepChanged (previousStep, processor.getSequencerStep (lane, step)))
            auditionSequencerStep (false);
        return handled;
    }

    // Ctrl+Alt+K changes only the current parameter section. On Windows
    // isCommandDown() aliases Ctrl, so it must not exclude this shortcut.
    const auto themeModifiers = key.getModifiers();
    if (! presetSaveOpen && themeModifiers.isCtrlDown() && themeModifiers.isAltDown()
        && ! themeModifiers.isShiftDown() && (keyCode == 'K' || keyCode == 'k'))
    {
        if (! keyboardThemeShortcutDown)
        {
            keyboardThemeShortcutDown = true;
            const int page = pageSelector.getSelectedItemIndex();
            if (juce::isPositiveAndBelow (page, static_cast<int> (std::size (ljuno::generated::pages))))
            {
                const bool keyboard = ! parameterSelector.isKeyboardTheme();
                if (saveKeyboardThemePreference (page, keyboard))
                {
                    parameterSelector.setKeyboardTheme (keyboard);
                    mainParameterSearch.reset();
                    announceMessage (keyboard ? "Keyboard" : "Standard");
                }
                else
                    announceMessage ("Could not save keyboard theme");
            }
        }
        return true;
    }

    // Alt+Up/Down in the Keyboard grid selects the first parameter of the
    // adjacent block. At the edges it must never change the value instead.
    if (originatingComponent == &parameterSelector && parameterSelector.isKeyboardTheme()
        && themeModifiers.isAltDown() && ! themeModifiers.isCtrlDown()
        && ! themeModifiers.isCommandDown() && ! themeModifiers.isShiftDown()
        && (keyCode == juce::KeyPress::upKey || keyCode == juce::KeyPress::downKey))
    {
        const int target = ljuno::parameterKeyboard::blockTarget (
            parameterSelector.getSelectedItemIndex(), keyCode == juce::KeyPress::downKey ? 1 : -1,
            static_cast<int> (visibleParameterIndices.size()));
        if (target >= 0)
        {
            parameterSelector.setLineReadingMode();
            mainParameterSearch.reset();
            setParameterListIndex (target);
        }
        return true;
    }

    // Windows JUCE reports Command as Ctrl (isCommandDown() aliases Ctrl
    // on this platform). TEST125 incorrectly required !isCommandDown(), so
    // Ctrl+Tab and Ctrl+Shift+Tab could NEVER reach selectRelativePage().
    // All three main focus contexts, including the temporary value editor,
    // use exactly the same bounded page navigation.
    if (keyCode == juce::KeyPress::tabKey
        && key.getModifiers().isCtrlDown()
        && ! key.getModifiers().isAltDown()
        && ! presetSaveOpen)
    {
        // At a boundary do not even close the numeric field: the command
        // should be a completely silent no-op, not a focus change.
        const auto delta = key.getModifiers().isShiftDown() ? -1 : 1;
        const auto currentPage = pageSelector.getSelectedId();
        const auto totalPages = static_cast<int> (std::size (ljuno::generated::pages));
        if (juce::jlimit (1, totalPages, currentPage + delta) == currentPage)
            return true;
        if (auto* numericEditor = dynamic_cast<juce::TextEditor*> (originatingComponent);
            numericEditor != nullptr && parameterValue.isParentOf (numericEditor))
        {
            // The TextEditor itself is delivering this key event. Defer both
            // commit and page change until the handler returns, otherwise
            // hideTextBox() could destroy an editor still on the call stack.
            // Deferral also restores normal NVDA announcements after the
            // temporary ValueEditor shortcut-announcement scope exits.
            juce::MessageManager::callAsync (
                [safeThis = juce::Component::SafePointer<LJuno116AudioProcessorEditor> (this), delta]
                {
                    if (safeThis == nullptr)
                        return;
                    safeThis->parameterValue.hideTextBox (false);
                    safeThis->selectRelativePage (delta);
                });
            return true;
        }
        selectRelativePage (delta);
        return true;
    }

    // Exactly four stops in the MAIN Tab cycle, in both directions:
    // Grid -> Value -> numeric Editor -> Edit Shortcuts -> Grid (reverse for Shift+Tab).
    // Page selector (Alt+D), Sequencer (Alt+Q), About (Alt+A), etc. are
    // shortcut-only and are intentionally excluded. Modal focus cycles were
    // handled above and retain their independent behavior.
    if (keyCode == juce::KeyPress::tabKey
        && ! key.getModifiers().isCtrlDown()
        && ! key.getModifiers().isAltDown()
        && ! presetSaveOpen)
    {
        const bool backwards = key.getModifiers().isShiftDown();
        if (auto* numericEditor = dynamic_cast<juce::TextEditor*> (originatingComponent);
            numericEditor != nullptr && parameterValue.isParentOf (numericEditor))
        {
            // requestShortcutFocus commits/closes the numeric editor on the
            // message loop, safely AFTER this TextEditor::keyPressed() returns.
            requestShortcutFocus (backwards ? static_cast<juce::Component&> (parameterValue)
                                            : static_cast<juce::Component&> (editShortcutsButton));
        }
        else if (originatingComponent == &parameterSelector)
        {
            if (backwards)
                requestShortcutFocus (editShortcutsButton);
            else
            {
                parameterValue.setEntryAccessibility();
                requestShortcutFocus (parameterValue);
            }
        }
        else if (originatingComponent == &parameterValue)
        {
            if (backwards)
            {
                parameterSelector.setEntryAccessibility();
                requestShortcutFocus (parameterSelector);
            }
            else
                parameterValue.showTextBox();
        }
        else if (originatingComponent == &editShortcutsButton)
        {
            if (backwards)
                parameterValue.showTextBox();
            else
            {
                parameterSelector.setEntryAccessibility();
                requestShortcutFocus (parameterSelector);
            }
        }
        else
        {
            // Also return from Alt+D's Page selector (or a mouse-focused
            // non-tab-stop button) directly to the parameter grid.
            parameterSelector.setEntryAccessibility();
            requestShortcutFocus (parameterSelector);
        }
        return true;
    }

    if (key.getModifiers().isAltDown()
        && juce::CharacterFunctions::toLowerCase (key.getTextCharacter()) == 'c'
        && presetSaveOpen)
    {
        closePresetSave();
        return true;
    }

    if (key.getModifiers().isAltDown()
        && ! key.getModifiers().isShiftDown()
        && ! key.getModifiers().isCtrlDown()
        && ! key.getModifiers().isCommandDown()
        && juce::CharacterFunctions::toLowerCase (key.getTextCharacter()) == 'a')
    {
        openAbout();
        return true;
    }

    if (key.getModifiers().isAltDown()
        && juce::CharacterFunctions::toLowerCase (key.getTextCharacter()) == 'h')
    {
        showHelpLanguageMenu();
        return true;
    }

    if (originatingComponent == &pageSelector
        && ! key.getModifiers().isAltDown()
        && ! key.getModifiers().isCtrlDown()
        && ! key.getModifiers().isCommandDown())
    {
        const auto pageCount = pageSelector.getNumItems();
        const auto currentPage = pageSelector.getSelectedItemIndex();
        auto targetPage = currentPage;

        if (keyCode == juce::KeyPress::homeKey)
            targetPage = 0;
        else if (keyCode == juce::KeyPress::endKey)
            targetPage = pageCount - 1;
        else if (keyCode == juce::KeyPress::pageUpKey)
            targetPage = juce::jmax (0, currentPage - parameterListPageStep);
        else if (keyCode == juce::KeyPress::pageDownKey)
            targetPage = juce::jmin (pageCount - 1,
                                     currentPage + parameterListPageStep);

        if (targetPage != currentPage && juce::isPositiveAndBelow (targetPage, pageCount))
        {
            // Handle these explicitly because native ComboBox implementations do
            // not agree on Home/End direction when the popup is closed. Follow
            // the same ordering as the parameter grid: Home starts, End finishes.
            pageSelector.setSelectedItemIndex (targetPage, juce::dontSendNotification);
            updateParameterList();
            announcePage();
            return true;
        }

        if (keyCode == juce::KeyPress::homeKey || keyCode == juce::KeyPress::endKey
            || keyCode == juce::KeyPress::pageUpKey || keyCode == juce::KeyPress::pageDownKey)
            return true;

        const auto character = key.getTextCharacter();
        if (juce::CharacterFunctions::isLetterOrDigit (character))
        {
            // Keep focus in the page selector so repeated initials cycle,
            // e.g. L alternates between LFO 1 and LFO 2.
            selectPageByInitial (character, false);
            return true;
        }
    }

    // Alt+P is now the transport selector; keep previous-page navigation
    // available on Alt+Shift+P, while Alt+N remains Next page.
    if (key.getModifiers().isAltDown() && key.getModifiers().isShiftDown()
        && ! key.getModifiers().isCtrlDown() && ! key.getModifiers().isCommandDown()
        && (juce::CharacterFunctions::toLowerCase (key.getTextCharacter()) == 'p'
            || keyCode == 'p' || keyCode == 'P'))
    {
        selectRelativePage (-1);
        return true;
    }

    if (key.getModifiers().isAltDown() && key.getModifiers().isShiftDown()
        && ! key.getModifiers().isCtrlDown())
    {
        const auto character = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        const auto initial = juce::CharacterFunctions::isLetter (character) ? character
            : (keyCode >= 'A' && keyCode <= 'Z') ? juce::CharacterFunctions::toLowerCase (static_cast<juce::juce_wchar> (keyCode))
            : (keyCode >= 'a' && keyCode <= 'z') ? static_cast<juce::juce_wchar> (keyCode) : 0;
        if (initial != 0)
        {
            selectPageByInitial (initial);
            return true;
        }
    }

    if (key.getModifiers().isAltDown())
    {
        const auto character = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        if (character == '+' || keyCode == juce::KeyPress::numberPadAdd
            || (keyCode == '=' && key.getModifiers().isShiftDown()))
        {
            changePreset (1);
            return true;
        }

        if (character == '-' || keyCode == '-' || keyCode == juce::KeyPress::numberPadSubtract)
        {
            changePreset (-1);
            return true;
        }

        if (character == 'b')
        {
            togglePresetBrowser();
            return true;
        }

        if (character == 'c' && presetBrowserOpen)
        {
            closePresetBrowser();
            return true;
        }

        if (character == 's')
        {
            showPresetSave();
            return true;
        }
        if (character == 'n')
        {
            selectRelativePage (1);
            return true;
        }

        if (character == 'l')
        {
            // The mapped grid command produces the same focus announcement
            // as Tab, using the current shortcut hint.
            parameterSelector.setEntryAccessibility();
            requestShortcutFocus (parameterSelector);
            return true;
        }

        if (character == 'd')
        {
            focusControl (pageSelector);
            return true;
        }

        if (character == 'v')
        {
            parameterValue.setEntryAccessibility();
            focusControl (parameterValue);
            return true;
        }

        if (character == 'e')
        {
            parameterValue.showTextBox();
            return true;
        }

        if (character == 'r')
        {
            resetSelectedParameter();
            return true;
        }

        if (character == 'i')
        {
            initializeAllParameters();
            return true;
        }

        if (keyCode == juce::KeyPress::upKey)    { changeSelectedValue (1, false); return true; }
        if (keyCode == juce::KeyPress::downKey)  { changeSelectedValue (-1, false); return true; }
        if (keyCode == juce::KeyPress::leftKey)  { changeStepWidth (-1); return true; }
        if (keyCode == juce::KeyPress::rightKey) { changeStepWidth (1); return true; }
        if (keyCode == juce::KeyPress::homeKey)  { setSelectedValueToBoundary (true); return true; }
        if (keyCode == juce::KeyPress::endKey)   { setSelectedValueToBoundary (false); return true; }
        if (keyCode == juce::KeyPress::pageUpKey)   { changeSelectedValue (1, true); return true; }
        if (keyCode == juce::KeyPress::pageDownKey) { changeSelectedValue (-1, true); return true; }

        // The Slider's temporary TextEditor would otherwise insert the letter
        // for an unassigned Alt combination into the numeric value.
        if (dynamic_cast<juce::TextEditor*> (originatingComponent) != nullptr)
            return true;
    }

    if (presetSaveOpen)
    {
        if (keyCode == juce::KeyPress::escapeKey) { closePresetSave(); return true; }
        if (keyCode == juce::KeyPress::returnKey) { commitPresetSave(); return true; }
        return false;
    }


    if (originatingComponent == &parameterSelector)
    {
        if (ljunoParameterSearchCharacter (key) == 0)
            mainParameterSearch.reset();
        // Grid/Alt+L are entry context only. Navigation and current-line
        // reading should expose just the selected parameter and value.
        parameterSelector.setLineReadingMode();

        if (keyCode == juce::KeyPress::backspaceKey)
        {
            resetSelectedParameter();
            return true;
        }
        if (keyCode == juce::KeyPress::returnKey)
        {
            parameterValue.grabKeyboardFocus();
            return true;
        }
        if (key.getModifiers().isCtrlDown() && keyCode == juce::KeyPress::homeKey)
        { setParameterListIndex (0); return true; }
        if (key.getModifiers().isCtrlDown() && keyCode == juce::KeyPress::endKey)
        { setParameterListIndex (static_cast<int> (visibleParameterIndices.size()) - 1); return true; }
        // Reuse the existing value and Step engine. Unassigned direct keys
        // are consumed silently, never falling back to native type-ahead.
        if (parameterSelector.isKeyboardTheme() && ! key.getModifiers().isAnyModifierKeyDown())
        {
            const int offset = ljuno::parameterKeyboard::keyOffset (keyCode);
            if (offset >= 0)
            {
                const int current = parameterSelector.getSelectedItemIndex();
                const int target = ljuno::parameterKeyboard::keyTarget (current, offset,
                    static_cast<int> (visibleParameterIndices.size()));
                if (target >= 0)
                {
                    mainParameterSearch.reset();
                    if (target == current)
                    {
                        updateCurrentParameterLabel();
                        announceMessage (parameterSelector.getText());
                    }
                    else setParameterListIndex (target);
                }
                return true;
            }
            if (keyCode == juce::KeyPress::upKey)       { changeSelectedValue (1, false); return true; }
            if (keyCode == juce::KeyPress::downKey)     { changeSelectedValue (-1, false); return true; }
            if (keyCode == juce::KeyPress::leftKey)     { changeStepWidth (-1); return true; }
            if (keyCode == juce::KeyPress::rightKey)    { changeStepWidth (1); return true; }
            if (keyCode == juce::KeyPress::pageUpKey)   { changeSelectedValue (1, true); return true; }
            if (keyCode == juce::KeyPress::pageDownKey) { changeSelectedValue (-1, true); return true; }
            if (keyCode == juce::KeyPress::homeKey)     { setSelectedValueToBoundary (true); return true; }
            if (keyCode == juce::KeyPress::endKey)      { setSelectedValueToBoundary (false); return true; }
        }
        if (keyCode == juce::KeyPress::homeKey)
        {
            const auto current = parameterSelector.getSelectedItemIndex();
            setParameterListIndex ((current / gridRowsPerColumn) * gridRowsPerColumn);
            return true;
        }
        if (keyCode == juce::KeyPress::endKey)
        {
            const auto current = parameterSelector.getSelectedItemIndex();
            const auto columnStart = (current / gridRowsPerColumn) * gridRowsPerColumn;
            setParameterListIndex (juce::jmin (columnStart + gridRowsPerColumn - 1,
                                               static_cast<int> (visibleParameterIndices.size()) - 1));
            return true;
        }
        if (keyCode == juce::KeyPress::pageUpKey || keyCode == juce::KeyPress::pageDownKey)
        {
            const auto current = parameterSelector.getSelectedItemIndex();
            const auto columnStart = (current / gridRowsPerColumn) * gridRowsPerColumn;
            const auto columnEnd = juce::jmin (columnStart + gridRowsPerColumn - 1,
                                               static_cast<int> (visibleParameterIndices.size()) - 1);
            const auto target = keyCode == juce::KeyPress::pageUpKey
                ? juce::jmax (columnStart, current - parameterListPageStep)
                : juce::jmin (columnEnd, current + parameterListPageStep);
            setParameterListIndex (target);
            return true;
        }

        if (const auto character = ljunoParameterSearchCharacter (key); character != 0)
            return selectNextParameterStartingWith (character,
                                                     key.getModifiers().isShiftDown());

        if (key.getKeyCode() == juce::KeyPress::upKey)
        {
            moveParameterInGrid (-1, 0);
            return true;
        }

        if (key.getKeyCode() == juce::KeyPress::downKey)
        {
            moveParameterInGrid (1, 0);
            return true;
        }

        if (key.getKeyCode() == juce::KeyPress::leftKey)
        {
            moveParameterInGrid (0, -1);
            return true;
        }

        if (key.getKeyCode() == juce::KeyPress::rightKey)
        {
            moveParameterInGrid (0, 1);
            return true;
        }
    }

    if (originatingComponent == &parameterValue)
    {
        if (keyCode == juce::KeyPress::backspaceKey)
        {
            resetSelectedParameter();
            return true;
        }
        if (keyCode == juce::KeyPress::returnKey)
        {
            parameterSelector.grabKeyboardFocus();
            return true;
        }
        if (keyCode == juce::KeyPress::leftKey)  { changeStepWidth (-1); return true; }
        if (keyCode == juce::KeyPress::rightKey) { changeStepWidth (1); return true; }
        if (keyCode == juce::KeyPress::upKey)    { changeSelectedValue (1, false); return true; }
        if (keyCode == juce::KeyPress::downKey)  { changeSelectedValue (-1, false); return true; }
        if (keyCode == juce::KeyPress::pageUpKey)   { changeSelectedValue (1, true); return true; }
        if (keyCode == juce::KeyPress::pageDownKey) { changeSelectedValue (-1, true); return true; }
        if (keyCode == juce::KeyPress::homeKey) { setSelectedValueToBoundary (true); return true; }
        if (keyCode == juce::KeyPress::endKey)  { setSelectedValueToBoundary (false); return true; }
    }

    // Arrow keys on ordinary buttons belong to the plug-in. JUCE buttons do not
    // use them, so if they are left unhandled REAPER may interpret Right/Down
    // (and depending on host state the other arrows) as host navigation and move
    // focus out of the plug-in. Modal/button-specific handlers above still win.
    if (! key.getModifiers().isAltDown()
        && ! key.getModifiers().isCtrlDown()
        && ! key.getModifiers().isCommandDown()
        && dynamic_cast<juce::Button*> (originatingComponent) != nullptr
        && (keyCode == juce::KeyPress::leftKey
            || keyCode == juce::KeyPress::rightKey
            || keyCode == juce::KeyPress::upKey
            || keyCode == juce::KeyPress::downKey))
        return true;

    return false;
}
