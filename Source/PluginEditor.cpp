#include "PluginEditor.h"

using namespace bfui;

// ---------------- Look & feel ----------------
Look::Look()
{
    setColour (juce::ComboBox::backgroundColourId, panelHi);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.25f));
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId, panelHi);
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    setColour (juce::ToggleButton::tickColourId, accent);
    setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    setColour (juce::Label::textColourId, juce::Colours::white);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    auto colour = s.findColour (juce::Slider::rotarySliderFillColourId);
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const float lw = 3.5f;

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - lw, r - lw, 0.f, start, end, true);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.strokePath (track, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (start + end) * 0.5f : start;
    juce::Path val;
    val.addCentredArc (c.x, c.y, r - lw, r - lw, 0.f, std::min (from, ang), std::max (from, ang), true);
    g.setColour (colour);
    g.strokePath (val, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (panelHi);
    g.fillEllipse (juce::Rectangle<float> (r * 1.25f, r * 1.25f).withCentre (c));
    juce::Point<float> tip (c.x + (r * 0.55f) * std::sin (ang), c.y - (r * 0.55f) * std::cos (ang));
    g.setColour (juce::Colours::white);
    g.drawLine ({ c, tip }, 2.f);
}

void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                             juce::Slider::SliderStyle, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y + h * 0.5f - 3.f, (float) w, 6.f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRoundedRectangle (b, 3.f);
    const float mid = b.getCentreX();
    const float px = pos;
    auto fill = juce::Rectangle<float>::leftTopRightBottom (std::min (mid, px), b.getY(), std::max (mid, px), b.getBottom());
    g.setColour (s.findColour (juce::Slider::trackColourId));
    g.fillRoundedRectangle (fill, 3.f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (juce::Rectangle<float> (10.f, 10.f).withCentre ({ px, b.getCentreY() }));
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    g.setColour (down ? c.brighter (0.3f) : over ? c.brighter (0.15f) : c);
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (accent.withAlpha (over ? 0.8f : 0.4f));
    g.drawRoundedRectangle (r, 5.f, 1.f);
}

// ---------------- ParamControl ----------------
ParamControl::ParamControl (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& lbl, juce::Colour col)
    : label (lbl)
{
    auto* p = s.getParameter (id);
    jassert (p != nullptr);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
    {
        kind = choice;
        combo.addItemList (c->choices, 1);
        combo.setJustificationType (juce::Justification::centred);
        combo.setWantsKeyboardFocus (false);
        addAndMakeVisible (combo);
        cAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, combo);
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (p))
    {
        kind = onoff;
        toggle.setButtonText (lbl);
        addAndMakeVisible (toggle);
        bAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, toggle);
    }
    else
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 15);
        slider.setColour (juce::Slider::rotarySliderFillColourId, col);
        slider.setPopupDisplayEnabled (false, false, nullptr);
        addAndMakeVisible (slider);
        sAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
        slider.setDoubleClickReturnValue (true, (double) p->convertFrom0to1 (p->getDefaultValue()));
    }
}

void ParamControl::paint (juce::Graphics& g)
{
    if (kind == onoff) return;
    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawFittedText (label.toUpperCase(), getLocalBounds().removeFromTop (16), juce::Justification::centred, 1);
}

void ParamControl::resized()
{
    auto r = getLocalBounds();
    if (kind == onoff) { toggle.setBounds (r.withSizeKeepingCentre (r.getWidth(), 26)); return; }
    r.removeFromTop (16);
    if (kind == choice) combo.setBounds (r.withSizeKeepingCentre (r.getWidth() - 4, 24).translated (0, -8));
    else slider.setBounds (r);
}

// ---------------- MatrixRow ----------------
MatrixRow::MatrixRow (juce::AudioProcessorValueTreeState& s, int sl) : slot (sl)
{
    src.addItemList (bf::modSrcNames, 1);
    dst.addItemList (bf::modDstNames, 1);
    for (auto* c : { &src, &dst }) { c->setWantsKeyboardFocus (false); addAndMakeVisible (*c); }
    amt.setSliderStyle (juce::Slider::LinearHorizontal);
    amt.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    amt.setTextBoxStyle (juce::Slider::TextBoxRight, false, 42, 18);
    amt.setColour (juce::Slider::trackColourId, accent2);
    addAndMakeVisible (amt);
    srcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, bf::slotId (slot, "Src"), src);
    dstAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, bf::slotId (slot, "Dst"), dst);
    amtAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, bf::slotId (slot, "Amt"), amt);
    amt.setDoubleClickReturnValue (true, 0.0);
}

void MatrixRow::paint (juce::Graphics& g)
{
    g.setColour (textDim);
    g.setFont (juce::FontOptions (12.f, juce::Font::bold));
    g.drawText (juce::String (slot + 1), getLocalBounds().removeFromLeft (16), juce::Justification::centred);
}

void MatrixRow::resized()
{
    auto r = getLocalBounds().reduced (0, 2);
    r.removeFromLeft (18);
    src.setBounds (r.removeFromLeft (92)); r.removeFromLeft (4);
    juce::Rectangle<int> arrow = r.removeFromLeft (0);
    dst.setBounds (r.removeFromLeft (92)); r.removeFromLeft (6);
    amt.setBounds (r);
    juce::ignoreUnused (arrow);
}

// ---------------- Editor ----------------
BassForgeEditor::Section& BassForgeEditor::addSection (const juce::String& title, int cols, juce::Colour c,
                                                      std::initializer_list<std::pair<const char*, const char*>> params)
{
    Section s;
    s.title = title; s.cols = cols; s.colour = c;
    for (auto& [id, lbl] : params)
    {
        auto pc = std::make_unique<ParamControl> (proc.apvts, id, lbl, c);
        addAndMakeVisible (*pc);
        s.items.push_back (pc.get());
        controls.push_back (std::move (pc));
    }
    sections.push_back (std::move (s));
    return sections.back();
}

BassForgeEditor::BassForgeEditor (BassForgeProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    sections.reserve (32);

    addSection ("OSC A", 5, accent, { { "aWave", "Wave" }, { "aWarpMode", "Warp" }, { "aWarp", "Warp Amt" }, { "aUnison", "Unison" }, { "aDetune", "Detune" },
                                      { "aOct", "Oct" }, { "aSemi", "Semi" }, { "aFine", "Fine" }, { "aLevel", "Level" } });
    addSection ("OSC B", 5, accent, { { "bWave", "Wave" }, { "bWarpMode", "Warp" }, { "bWarp", "Warp Amt" }, { "bUnison", "Unison" }, { "bDetune", "Detune" },
                                      { "bOct", "Oct" }, { "bSemi", "Semi" }, { "bFine", "Fine" }, { "bLevel", "Level" } });
    addSection ("SUB / NOISE / FM", 3, accent, { { "subLevel", "Sub" }, { "subOct", "Sub Oct" }, { "subShape", "Sub Shape" },
                                                 { "fm", "FM B>A" }, { "noise", "Noise" } });
    addSection ("VOICE", 2, textDim, { { "mode", "Mode" }, { "voices", "Voices" }, { "glide", "Glide" }, { "bend", "Bend" } });

    addSection ("FILTER", 3, juce::Colour (0xff3ad7ff), { { "fType", "Type" }, { "cutoff", "Cutoff" }, { "reso", "Reso" },
                                                          { "fDrive", "Drive" }, { "keyTrack", "Key Trk" }, { "vowel", "Vowel" } });
    addSection ("DISTORTION", 2, juce::Colour (0xffff5a3a), { { "dType", "Type" }, { "drive", "Drive" }, { "dMix", "Mix" }, { "distPost", "Post Filter" } });
    addSection ("AMP ENV", 3, juce::Colour (0xffffc53a), { { "aA", "Attack" }, { "aD", "Decay" }, { "aS", "Sustain" }, { "aR", "Release" }, { "velSens", "Velocity" } });
    addSection ("MOD ENV", 2, juce::Colour (0xffffc53a), { { "mA", "Attack" }, { "mD", "Decay" }, { "mS", "Sustain" }, { "mR", "Release" } });
    addSection ("LFO 1", 3, accent2, { { "l1Shape", "Shape" }, { "l1Div", "Division" }, { "l1Rate", "Rate (free)" }, { "l1Sync", "Sync" }, { "l1Retrig", "Retrig" } });
    addSection ("LFO 2", 3, accent2, { { "l2Shape", "Shape" }, { "l2Div", "Division" }, { "l2Rate", "Rate (free)" }, { "l2Sync", "Sync" }, { "l2Retrig", "Retrig" } });

    {
        Section s; s.title = "MOD MATRIX  (source > destination : amount)"; s.cols = 2; s.colour = accent2;
        for (int i = 0; i < bf::numSlots; ++i)
        {
            auto row = std::make_unique<MatrixRow> (proc.apvts, i);
            addAndMakeVisible (*row);
            s.items.push_back (row.get());
            matrixRows.push_back (std::move (row));
        }
        sections.push_back (std::move (s));
        matrixSection = &sections.back();
    }
    addSection ("MACROS (automate me!)", 2, accent, { { "macro1", "M1 Cutoff" }, { "macro2", "M2 Drive" }, { "macro3", "M3 Wave" }, { "macro4", "M4 FM" } });
    addSection ("FX / MASTER", 3, juce::Colour (0xff3ad7ff), { { "ott", "OTT" }, { "revMix", "Reverb" }, { "revSize", "Size" },
                                                               { "clip", "Soft Clip" }, { "master", "Master" } });

    // Top bar
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentProgram()) { proc.setCurrentProgram (idx); proc.updateHostDisplay(); }
        else if (idx >= 0) proc.setCurrentProgram (idx);
        shownProgram = idx;
    };
    prevBtn.onClick = [this] { int n = proc.getNumPrograms(); presetBox.setSelectedId (((proc.getCurrentProgram() - 1 + n) % n) + 1); };
    nextBtn.onClick = [this] { int n = proc.getNumPrograms(); presetBox.setSelectedId (((proc.getCurrentProgram() + 1) % n) + 1); };
    randomBtn.onClick = [this] { proc.randomize(); };
    mutateBtn.onClick = [this] { proc.mutate(); };
    randomBtn.setTooltip ("Nouveau son aléatoire (dans des plages musicales)");
    mutateBtn.setTooltip ("Petite variation autour du son actuel");
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevBtn, &nextBtn, &randomBtn, &mutateBtn }) addAndMakeVisible (*c);
    refreshPresetBox();
    presetBox.setWantsKeyboardFocus (false);
    for (auto* b : { &prevBtn, &nextBtn, &randomBtn, &mutateBtn }) b->setWantsKeyboardFocus (false);

    standalone = proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
    if (standalone)
    {
        keyboard = std::make_unique<juce::MidiKeyboardComponent> (proc.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard);
        keyboard->setAvailableRange (12, 96);
        keyboard->setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent.withAlpha (0.7f));
        keyboard->setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha (0.25f));
        keyboard->setWantsKeyboardFocus (true);
        // AZERTY layout:  z e   t y u   o p      (black keys)
        //                q s d f g h j k l m     (white keys)
        keyboard->clearKeyMappings();
        const char keys[] = "qzsedftgyhujkolpm";
        for (int i = 0; keys[i] != 0; ++i) keyboard->setKeyPressForNote (juce::KeyPress (keys[i]), i);
        addAndMakeVisible (*keyboard);
        for (auto* b : { &octDown, &octUp }) addAndMakeVisible (*b);
        octLabel.setJustificationType (juce::Justification::centred);
        octLabel.setColour (juce::Label::textColourId, accent);
        addAndMakeVisible (octLabel);
        octDown.onClick = [this] { setBaseOctave (baseOctave - 1); };
        octUp.onClick = [this] { setBaseOctave (baseOctave + 1); };
        octDown.setWantsKeyboardFocus (false); octUp.setWantsKeyboardFocus (false);
        setBaseOctave (3);
    }

    setSize (1340, 740 + (standalone ? keyboardH : 0));
    startTimerHz (30);
}

BassForgeEditor::~BassForgeEditor() { setLookAndFeel (nullptr); }

void BassForgeEditor::setBaseOctave (int o)
{
    baseOctave = juce::jlimit (0, 6, o);
    if (keyboard == nullptr) return;
    keyboard->setKeyPressBaseOctave (baseOctave);
    keyboard->setLowestVisibleKey (std::max (12, 12 * baseOctave - 12));
    octLabel.setText ("Clavier: C" + juce::String (baseOctave - 2) + "  (touches Q a M)", juce::dontSendNotification);
}

void BassForgeEditor::refreshPresetBox()
{
    shownProgram = proc.getCurrentProgram();
    presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
}

void BassForgeEditor::timerCallback()
{
    meter = std::max (proc.outputLevel.load(), meter * 0.8f);
    if (proc.getCurrentProgram() != shownProgram) refreshPresetBox();
    if (keyboard != nullptr && isShowing())
    {
        auto* f = juce::Component::getCurrentlyFocusedComponent();
        if ((f == nullptr || f == this) && juce::Component::getCurrentlyModalComponent() == nullptr)
            keyboard->grabKeyboardFocus();
    }
    repaint (getWidth() - 200, 0, 200, 56);
}

void BassForgeEditor::layoutSection (Section& s, juce::Rectangle<int> r)
{
    s.bounds = r;
    auto inner = r.reduced (8, 4);
    inner.removeFromTop (headerH);
    if (&s == matrixSection)
    {
        const int colW = inner.getWidth() / 2;
        const int rowH = std::min (32, inner.getHeight() / 4);
        for (size_t i = 0; i < s.items.size(); ++i)
        {
            const int col = (int) i / 4, row = (int) i % 4;
            s.items[i]->setBounds (inner.getX() + col * colW + 4, inner.getY() + row * rowH + 4, colW - 12, rowH);
        }
        return;
    }
    const int rows = ((int) s.items.size() + s.cols - 1) / s.cols;
    const int w = inner.getWidth() / s.cols;
    const int h = std::min (cellH, inner.getHeight() / std::max (1, rows));
    for (size_t i = 0; i < s.items.size(); ++i)
    {
        const int col = (int) i % s.cols, row = (int) i / s.cols;
        s.items[i]->setBounds (inner.getX() + col * w, inner.getY() + row * h, w, h);
    }
}

void BassForgeEditor::resized()
{
    auto r = getLocalBounds().reduced (8);
    if (keyboard != nullptr)
    {
        auto kb = r.removeFromBottom (keyboardH - 8);
        auto side = kb.removeFromLeft (150).reduced (4, 6);
        octLabel.setBounds (side.removeFromTop (40));
        octDown.setBounds (side.removeFromLeft (side.getWidth() / 2).reduced (2, 8));
        octUp.setBounds (side.reduced (2, 8));
        keyboard->setBounds (kb);
        keyboard->setKeyWidth (28.f);
        r.removeFromBottom (6);
    }
    auto top = r.removeFromTop (48);
    top.removeFromLeft (250);
    presetBox.setBounds (top.removeFromLeft (260).reduced (0, 10));
    top.removeFromLeft (6);
    prevBtn.setBounds (top.removeFromLeft (30).reduced (0, 10));
    nextBtn.setBounds (top.removeFromLeft (30).reduced (0, 10));
    top.removeFromLeft (16);
    randomBtn.setBounds (top.removeFromLeft (100).reduced (0, 9));
    top.removeFromLeft (6);
    mutateBtn.setBounds (top.removeFromLeft (100).reduced (0, 9));
    r.removeFromTop (4);

    const int rowH = (r.getHeight() - 8) / 3;
    auto widthFor = [] (const Section& s) { return s.cols * cellW + 16; };
    auto layoutRow = [&] (juce::Rectangle<int> row, std::initializer_list<int> idx)
    {
        int total = 0;
        for (int i : idx) total += widthFor (sections[(size_t) i]);
        const int extra = std::max (0, row.getWidth() - total - 6 * ((int) idx.size() - 1));
        const int per = extra / (int) idx.size();
        for (int i : idx)
        {
            auto& s = sections[(size_t) i];
            layoutSection (s, row.removeFromLeft (widthFor (s) + per));
            row.removeFromLeft (6);
        }
    };
    layoutRow (r.removeFromTop (rowH), { 0, 1, 2, 3 });
    r.removeFromTop (4);
    layoutRow (r.removeFromTop (rowH), { 4, 5, 6, 7, 8, 9 });
    r.removeFromTop (4);
    auto row3 = r;
    // matrix gets a fixed comfortable width
    sections[10].cols = 8; // width hint: 8 * cellW
    layoutRow (row3, { 10, 11, 12 });
}

void BassForgeEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    // Title
    g.setFont (juce::FontOptions (26.f, juce::Font::bold));
    g.setColour (accent);
    g.drawText ("BASS", 16, 8, 70, 40, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white);
    g.drawText ("FORGE", 80, 8, 100, 40, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (11.f));
    g.setColour (textDim);
    g.drawText ("jump up > riddim", 172, 22, 80, 16, juce::Justification::centredLeft);

    // Output meter
    {
        auto m = juce::Rectangle<int> (getWidth() - 180, 22, 160, 10).toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (m, 3.f);
        const float db = juce::Decibels::gainToDecibels (meter, -48.f);
        const float frac = juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f);
        g.setColour (frac > 0.95f ? juce::Colours::red : accent);
        g.fillRoundedRectangle (m.withWidth (m.getWidth() * frac), 3.f);
        g.setColour (textDim);
        g.setFont (juce::FontOptions (10.f));
        g.drawText ("OUT", getWidth() - 214, 18, 30, 18, juce::Justification::centredRight);
    }

    for (auto& s : sections)
    {
        auto b = s.bounds.toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (b, 8.f);
        g.setColour (s.colour.withAlpha (0.9f));
        g.fillRoundedRectangle (b.getX() + 10.f, b.getY() + 9.f, 3.f, 12.f, 1.5f);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawText (s.title, (int) b.getX() + 18, (int) b.getY() + 5, (int) b.getWidth() - 24, 20, juce::Justification::centredLeft);
    }
}
