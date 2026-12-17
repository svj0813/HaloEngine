#include "PluginEditor.h"

PluginEditor::PluginEditor (HaloEngineAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      morphPad (p),
      oscAPreview (p.wavetableBank, HaloPalette::boneWhite),
      oscBPreview (p.wavetableBank, HaloPalette::amberGold),
      midiKeyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&customLookAndFeel);
    setSize (960, 620);

    bgImage = juce::ImageCache::getFromMemory (BinaryData::studio_nebula_bg_png,
                                               BinaryData::studio_nebula_bg_pngSize);
    grainImage = juce::ImageCache::getFromMemory (BinaryData::film_grain_overlay_png,
                                                  BinaryData::film_grain_overlay_pngSize);

    // ==========================================================================
    // HEADER NAVIGATION & PRESET BROWSER
    // ==========================================================================
    for (auto* btn : { &stageTabButton, &synthTabButton })
    {
        btn->setClickingTogglesState (false);
        addAndMakeVisible (btn);
    }
    stageTabButton.onClick = [this] { setActiveTab (0); };
    synthTabButton.onClick = [this] { setActiveTab (1); };

    addAndMakeVisible (prevPresetButton);
    addAndMakeVisible (nextPresetButton);
    addAndMakeVisible (presetSelector);
    addAndMakeVisible (initPresetButton);
    addAndMakeVisible (savePresetButton);

    initPresetButton.setColour (juce::TextButton::buttonColourId, HaloPalette::charcoal);
    initPresetButton.setColour (juce::TextButton::textColourOffId, HaloPalette::mutedText);
    savePresetButton.setColour (juce::TextButton::buttonColourId, HaloPalette::charcoal);
    savePresetButton.setColour (juce::TextButton::textColourOffId, HaloPalette::amberGold);

    refreshPresetList (0);
    presetSelector.onChange = [this]
    {
        int sel = presetSelector.getSelectedId() - 1;
        if (sel >= 0)
            loadPresetIndex (sel);
    };

    prevPresetButton.onClick = [this] { loadPresetIndex (currentPresetIdx - 1); };
    nextPresetButton.onClick = [this] { loadPresetIndex (currentPresetIdx + 1); };
    initPresetButton.onClick = [this]
    {
        HaloPresetBank::loadInitSawPatch (audioProcessor.apvts);
        presetSelector.setText ("INIT // RAW SAW", juce::dontSendNotification);
        packBrowser.setSelectedPresetIndex (-1);
        morphPad.repaint();
    };
    savePresetButton.onClick = [this] { triggerSavePresetDialog(); };

    masterVolSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    masterVolSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    masterVolSlider.setColour (juce::Slider::rotarySliderFillColourId, HaloPalette::amberGold);
    addAndMakeVisible (masterVolSlider);

    masterVolLabel.setText ("MASTER", juce::dontSendNotification);
    masterVolLabel.setFont (juce::FontOptions (8.0f, juce::Font::bold));
    masterVolLabel.setColour (juce::Label::textColourId, HaloPalette::mutedText);
    masterVolLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (masterVolLabel);

    masterVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "MASTER_VOL", masterVolSlider);
    masterVolSlider.onRightClick = [this] { showMidiLearnMenuForParam (&masterVolSlider, "MASTER_VOL", "MASTER"); };

    // ==========================================================================
    // GLOBAL ROOT KEY + OCTAVE + DRONE / SWELL PERFORMANCE BAR
    // ==========================================================================
    const std::array<juce::String, 12> noteNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i)
    {
        auto& btn = globalKeyButtons[static_cast<size_t> (i)];
        btn.setButtonText (noteNames[static_cast<size_t> (i)]);
        btn.onClick = [this, i]
        {
            if (auto* param = audioProcessor.apvts.getParameter ("DRONE_KEY"))
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (i)));
        };
        addAndMakeVisible (btn);
    }

    const std::array<juce::String, 3> octLabels { "I", "II", "III" };
    const std::array<juce::String, 3> octTooltips { "LOW OCTAVE", "MID OCTAVE", "HIGH OCTAVE" };
    for (int o = 0; o < 3; ++o)
    {
        auto& obtn = octaveButtons[static_cast<size_t> (o)];
        obtn.setButtonText (octLabels[static_cast<size_t> (o)]);
        obtn.setTooltip (octTooltips[static_cast<size_t> (o)]);
        obtn.onClick = [this, o]
        {
            if (auto* param = audioProcessor.apvts.getParameter ("DRONE_OCTAVE"))
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (o)));
        };
        addAndMakeVisible (obtn);
    }

    dronePowerButton.setClickingTogglesState (true);
    addAndMakeVisible (dronePowerButton);
    dronePowerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "DRONE_ON", dronePowerButton);

    prayerMacroButton.setClickingTogglesState (true);
    prayerMacroButton.setColour (juce::TextButton::buttonOnColourId, HaloPalette::amberGold);
    addAndMakeVisible (prayerMacroButton);
    prayerMacroAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "PRAYER_MACRO", prayerMacroButton);

    auto configureKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& text,
                                 juce::Colour accent, bool isPrimaryMacro = false)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 46, 13);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour (juce::Slider::textBoxTextColourId, HaloPalette::mutedText);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.getProperties().set ("isPrimaryMacro", isPrimaryMacro);
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        label.setColour (juce::Label::textColourId, isPrimaryMacro ? HaloPalette::boneWhite : HaloPalette::mutedText);
        label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (label);
    };

    // ==========================================================================
    // TAB 0: 3-ZONE STAGE VIEW CONTROLS
    // ==========================================================================
    addAndMakeVisible (morphPad);
    addAndMakeVisible (packBrowser);
    packBrowser.onPresetSelected = [this] (int rowIdx) { loadPresetIndex (rowIdx); };

    addAndMakeVisible (prevSongButton);
    addAndMakeVisible (nextSongButton);
    addAndMakeVisible (addSongButton);
    addAndMakeVisible (removeSongButton);
    addSongButton.setColour (juce::TextButton::textColourOffId, HaloPalette::amberGold);
    removeSongButton.setColour (juce::TextButton::textColourOffId, HaloPalette::mutedText);

    prevSongButton.onClick = [this]
    {
        int pIdx = setlistManager.triggerSlot (setlistManager.getCurrentSlotIndex() - 1, audioProcessor.apvts);
        currentPresetIdx = pIdx;
        presetSelector.setSelectedId (pIdx + 1, juce::dontSendNotification);
        packBrowser.setSelectedPresetIndex (pIdx);
        repaint();
    };
    nextSongButton.onClick = [this]
    {
        int pIdx = setlistManager.triggerSlot (setlistManager.getCurrentSlotIndex() + 1, audioProcessor.apvts);
        currentPresetIdx = pIdx;
        presetSelector.setSelectedId (pIdx + 1, juce::dontSendNotification);
        packBrowser.setSelectedPresetIndex (pIdx);
        repaint();
    };
    addSongButton.onClick    = [this] { triggerAddSetlistSlotDialog(); };
    removeSongButton.onClick = [this] { setlistManager.removeCurrentSlot(); repaint(); };

    // 8 FLEX-Style Commercial Macro Knobs
    configureKnob (droneLevelSlider,  droneLevelLabel,  "DRONE",   HaloPalette::amberGold, true);
    configureKnob (timbreMacroSlider, timbreMacroLabel, "TIMBRE",  HaloPalette::boneWhite, true);
    configureKnob (shimmerSlider,     shimmerLabel,     "SHIMMER", HaloPalette::amberGold, true);
    configureKnob (spaceMixSlider,    spaceMixLabel,    "SPACE",   HaloPalette::boneWhite, true);

    configureKnob (spaceWarpSlider,   spaceWarpLabel,   "SIZE",    HaloPalette::boneWhite, false);
    configureKnob (spaceModSlider,    spaceModLabel,    "CHORUS",  HaloPalette::boneWhite, false);
    configureKnob (spaceDampSlider,   spaceDampLabel,   "DAMP",    HaloPalette::mutedText, false);
    configureKnob (airMacroSlider,    airMacroLabel,    "AIR",     HaloPalette::amberGold, false);

    droneLevelAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DRONE_LEVEL",  droneLevelSlider);
    timbreMacroAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "MORPH_X",      timbreMacroSlider);
    shimmerAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SHIMMER_AMT",  shimmerSlider);
    spaceMixAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "AMBIENCE_MIX", spaceMixSlider);

    spaceWarpAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SPACE_WARP",   spaceWarpSlider);
    spaceModAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SPACE_MOD",    spaceModSlider);
    spaceDampAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SPACE_DAMP",   spaceDampSlider);
    airMacroAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "AIR_NOISE",    airMacroSlider);

    droneLevelSlider.onRightClick  = [this] { showMidiLearnMenuForParam (&droneLevelSlider,  "DRONE_LEVEL",  "DRONE"); };
    timbreMacroSlider.onRightClick = [this] { showMidiLearnMenuForParam (&timbreMacroSlider, "MORPH_X",      "TIMBRE (MORPH X)"); };
    shimmerSlider.onRightClick     = [this] { showMidiLearnMenuForParam (&shimmerSlider,     "SHIMMER_AMT",  "SHIMMER"); };
    spaceMixSlider.onRightClick    = [this] { showMidiLearnMenuForParam (&spaceMixSlider,    "AMBIENCE_MIX", "SPACE"); };
    spaceWarpSlider.onRightClick   = [this] { showMidiLearnMenuForParam (&spaceWarpSlider,   "SPACE_WARP",   "SIZE"); };
    spaceModSlider.onRightClick    = [this] { showMidiLearnMenuForParam (&spaceModSlider,    "SPACE_MOD",    "CHORUS"); };
    spaceDampSlider.onRightClick   = [this] { showMidiLearnMenuForParam (&spaceDampSlider,   "SPACE_DAMP",   "DAMP"); };
    airMacroSlider.onRightClick    = [this] { showMidiLearnMenuForParam (&airMacroSlider,    "AIR_NOISE",    "AIR"); };

    // ==========================================================================
    // TAB 1: SYNTH ENGINE CONTROLS
    // ==========================================================================
    addAndMakeVisible (oscAPreview);
    addAndMakeVisible (oscBPreview);

    juce::StringArray wtNames   { "01 // ANALOG SAW-TRI", "02 // VOCAL CHOIR", "03 // GLASS BELL", "04 // PWM ENSEMBLE", "05 // BOWED STRINGS" };
    juce::StringArray warpModes { "WARP: OFF", "PHASE BEND", "HARD SYNC", "FM (B -> A)" };

    for (int i = 0; i < wtNames.size(); ++i)
    {
        oscATableBox.addItem (wtNames[i], i + 1);
        oscBTableBox.addItem (wtNames[i], i + 1);
    }
    for (int i = 0; i < warpModes.size(); ++i)
        oscAWarpModeBox.addItem (warpModes[i], i + 1);

    addAndMakeVisible (oscATableBox);
    addAndMakeVisible (oscAWarpModeBox);
    addAndMakeVisible (oscBTableBox);

    oscATableAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "OSC_A_TABLE",     oscATableBox);
    oscAWarpModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "OSC_A_WARP_MODE", oscAWarpModeBox);
    oscBTableAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "OSC_B_TABLE",     oscBTableBox);

    configureKnob (oscAPosSlider,   oscAPosLabel,   "WT POS",    HaloPalette::boneWhite);
    configureKnob (oscAWarpSlider,  oscAWarpLabel,  "WARP AMT",  HaloPalette::boneWhite);
    configureKnob (oscALevelSlider, oscALevelLabel, "OSC A LVL", HaloPalette::amberGold);

    configureKnob (oscBPosSlider,   oscBPosLabel,   "WT POS",    HaloPalette::boneWhite);
    configureKnob (oscBOctSlider,   oscBOctLabel,   "OCTAVE",    HaloPalette::boneWhite);
    configureKnob (oscBLevelSlider, oscBLevelLabel, "OSC B LVL", HaloPalette::amberGold);
    configureKnob (airNoiseSlider,  airNoiseLabel,  "AIR BREATH",HaloPalette::amberGold);

    oscAPosAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OSC_A_POS",   oscAPosSlider);
    oscAWarpAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OSC_A_WARP",  oscAWarpSlider);
    oscALevelAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OSC_A_LEVEL", oscALevelSlider);

    oscBPosAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OSC_B_POS",   oscBPosSlider);
    oscBOctAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OSC_B_OCT",   oscBOctSlider);
    oscBLevelAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OSC_B_LEVEL", oscBLevelSlider);
    airNoiseAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "AIR_NOISE",   airNoiseSlider);

    juce::StringArray fModes  { "LP 24dB LADDER", "LP 12dB OB-6", "BP FORMANT", "NOTCH PHASER" };
    juce::StringArray lShapes { "SINE", "TRIANGLE", "WANDER" };

    for (int i = 0; i < fModes.size(); ++i)
        filterModeBox.addItem (fModes[i], i + 1);
    for (int i = 0; i < lShapes.size(); ++i)
    {
        lfo1ShapeBox.addItem (lShapes[i], i + 1);
        lfo2ShapeBox.addItem (lShapes[i], i + 1);
    }

    addAndMakeVisible (filterModeBox);
    addAndMakeVisible (lfo1ShapeBox);
    addAndMakeVisible (lfo2ShapeBox);

    filterModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "FILTER_MODE", filterModeBox);
    lfo1ShapeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "LFO1_SHAPE",  lfo1ShapeBox);
    lfo2ShapeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "LFO2_SHAPE",  lfo2ShapeBox);

    configureKnob (filterResSlider, filterResLabel, "RESONANCE",   HaloPalette::boneWhite);
    configureKnob (filterEnvSlider, filterEnvLabel, "ENV2 -> CUT", HaloPalette::boneWhite);
    configureKnob (driveSlider,     driveLabel,     "SATURATION",  HaloPalette::amberGold);

    configureKnob (lfo1RateSlider,  lfo1RateLabel,  "LFO1 RATE",   HaloPalette::boneWhite);
    configureKnob (lfo1WtSlider,    lfo1WtLabel,    "LFO1 -> WT",  HaloPalette::amberGold);
    configureKnob (lfo2RateSlider,  lfo2RateLabel,  "LFO2 RATE",   HaloPalette::boneWhite);
    configureKnob (lfo2CutSlider,   lfo2CutLabel,   "LFO2 -> CUT", HaloPalette::amberGold);

    filterResAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_RES",      filterResSlider);
    filterEnvAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "FILTER_ENV_AMT", filterEnvSlider);
    driveAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_DRIVE",    driveSlider);

    lfo1RateAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO1_RATE",      lfo1RateSlider);
    lfo1WtAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO1_WT_AMT",    lfo1WtSlider);
    lfo2RateAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO2_RATE",      lfo2RateSlider);
    lfo2CutAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO2_CUT_AMT",   lfo2CutSlider);

    const std::array<juce::String, 6> voiceParamIDs { "VOICE_SUB", "VOICE_ROOT", "VOICE_FIFTH", "VOICE_OCT", "VOICE_NINTH", "VOICE_HIGH" };
    const std::array<juce::String, 6> voiceNames    { "SUB", "ROOT", "5TH", "OCT", "9TH", "HI 5" };
    const std::array<juce::Colour, 6> voiceColors   {
        HaloPalette::mutedText, HaloPalette::boneWhite, HaloPalette::boneWhite,
        HaloPalette::amberGold, HaloPalette::amberGold, HaloPalette::amberSoft
    };

    for (size_t i = 0; i < 6; ++i)
    {
        auto& fader = voiceFaders[i];
        fader.setSliderStyle (juce::Slider::LinearVertical);
        fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        fader.setColour (juce::Slider::thumbColourId, voiceColors[i]);
        addAndMakeVisible (fader);

        auto& lbl = voiceLabels[i];
        lbl.setText (voiceNames[i], juce::dontSendNotification);
        lbl.setFont (juce::FontOptions (8.0f, juce::Font::bold));
        lbl.setColour (juce::Label::textColourId, HaloPalette::mutedText);
        lbl.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (lbl);

        voiceAtts[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, voiceParamIDs[i], fader);
    }

    configureKnob (detuneSlider,  detuneLabel,  "UNISON",  HaloPalette::boneWhite);
    configureKnob (widthSlider,   widthLabel,   "WIDTH",   HaloPalette::boneWhite);
    configureKnob (glideSlider,   glideLabel,   "GLIDE",   HaloPalette::mutedText);
    configureKnob (attackSlider,  attackLabel,  "ATTACK",  HaloPalette::boneWhite);
    configureKnob (releaseSlider, releaseLabel, "RELEASE", HaloPalette::amberGold);

    detuneAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_DETUNE",  detuneSlider);
    widthAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_WIDTH",   widthSlider);
    glideAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_GLIDE",   glideSlider);
    attackAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_ATTACK",  attackSlider);
    releaseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_RELEASE", releaseSlider);

    midiKeyboard.setKeyWidth (22.0f);
    midiKeyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, HaloPalette::boneWhite);
    midiKeyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, HaloPalette::obsidian);
    midiKeyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, HaloPalette::amberGold);
    midiKeyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, HaloPalette::amberGold.withAlpha (0.35f));
    addAndMakeVisible (midiKeyboard);

    loadPresetIndex (0);
    setActiveTab (0);
    startTimerHz (60);
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::refreshPresetList (int selectIndex)
{
    presetSelector.clear (juce::dontSendNotification);
    const auto all = HaloPresetBank::getAllPresets();
    for (int i = 0; i < static_cast<int> (all.size()); ++i)
        presetSelector.addItem (all[static_cast<size_t> (i)].name, i + 1);
    if (! all.empty())
    {
        currentPresetIdx = juce::jlimit (0, static_cast<int> (all.size()) - 1, selectIndex);
        presetSelector.setSelectedId (currentPresetIdx + 1, juce::dontSendNotification);
    }
    packBrowser.refreshPresets (all, currentPresetIdx);
}

void PluginEditor::loadPresetIndex (int newIndex)
{
    const auto all = HaloPresetBank::getAllPresets();
    int count = static_cast<int> (all.size());
    if (count == 0) return;

    currentPresetIdx = ((newIndex % count) + count) % count;
    presetSelector.setSelectedId (currentPresetIdx + 1, juce::dontSendNotification);
    packBrowser.setSelectedPresetIndex (currentPresetIdx);
    HaloPresetBank::applyPreset (audioProcessor.apvts, currentPresetIdx);
    morphPad.repaint();
}

void PluginEditor::triggerSavePresetDialog()
{
    auto* aw = new juce::AlertWindow ("SAVE USER PRESET", "Enter a name to save this patch to your User Bank:", juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("presetName", "My Halo Patch", "Preset Name:");
    aw->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int result)
    {
        std::unique_ptr<juce::AlertWindow> cleaner (aw);
        if (result == 1 && HaloPresetBank::saveUserPreset (aw->getTextEditorContents ("presetName"), audioProcessor.apvts))
            refreshPresetList (static_cast<int> (HaloPresetBank::getAllPresets().size()) - 1);
    }), false);
}

void PluginEditor::triggerAddSetlistSlotDialog()
{
    auto* aw = new juce::AlertWindow ("PIN SONG TO LIVE SETLIST", "Pins current Preset, Root Key & Octave to your live setlist:", juce::MessageBoxIconType::NoIcon);
    int nextNum = static_cast<int> (setlistManager.getSlots().size()) + 1;
    aw->addTextEditor ("songTitle", "0" + juce::String (nextNum) + " // NEW SONG", "Song Title:");
    aw->addButton ("PIN TO SET", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int result)
    {
        std::unique_ptr<juce::AlertWindow> cleaner (aw);
        if (result == 1)
        {
            int keyIdx = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("DRONE_KEY"));
            int octIdx = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("DRONE_OCTAVE"));
            setlistManager.addSlot (aw->getTextEditorContents ("songTitle"), currentPresetIdx, keyIdx, octIdx);
            repaint();
        }
    }), false);
}

void PluginEditor::showMidiLearnMenuForParam (juce::Component* target,
                                              const juce::String& paramID,
                                              const juce::String& displayName)
{
    int  boundCC  = audioProcessor.getMidiCCForParam (paramID);
    bool learning = audioProcessor.isLearningParam (paramID);

    juce::String header = displayName;
    if (learning)
        header += "  (Waiting for MIDI CC...)";
    else if (boundCC >= 0)
        header += "  (Bound: CC " + juce::String (boundCC) + ")";

    juce::PopupMenu menu;
    menu.addSectionHeader (header);
    menu.addItem (1, learning ? "Cancel MIDI Learn" : "MIDI Learn");
    menu.addItem (2, "Clear MIDI CC", boundCC >= 0);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target),
                        [this, paramID, learning] (int result)
    {
        if (result == 1)
        {
            if (learning)
                audioProcessor.cancelMidiLearn();
            else
                audioProcessor.startMidiLearn (paramID);
        }
        else if (result == 2)
        {
            audioProcessor.clearMidiCC (paramID);
        }
    });
}

void PluginEditor::setActiveTab (int tabIndex)
{
    currentTab = tabIndex;

    stageTabButton.setColour (juce::TextButton::buttonColourId,
                              currentTab == 0 ? HaloPalette::boneWhite : HaloPalette::charcoal);
    stageTabButton.setColour (juce::TextButton::textColourOffId,
                              currentTab == 0 ? HaloPalette::obsidian : HaloPalette::mutedText);

    synthTabButton.setColour (juce::TextButton::buttonColourId,
                              currentTab == 1 ? HaloPalette::boneWhite : HaloPalette::charcoal);
    synthTabButton.setColour (juce::TextButton::textColourOffId,
                              currentTab == 1 ? HaloPalette::obsidian : HaloPalette::mutedText);

    bool isStage = (currentTab == 0);
    morphPad.setVisible (isStage);
    packBrowser.setVisible (isStage);
    prevSongButton.setVisible (isStage);
    nextSongButton.setVisible (isStage);
    addSongButton.setVisible (isStage);
    removeSongButton.setVisible (isStage);

    for (auto* c : std::initializer_list<juce::Component*> {
        &droneLevelSlider, &timbreMacroSlider, &shimmerSlider, &spaceMixSlider,
        &spaceWarpSlider,  &spaceModSlider,    &spaceDampSlider, &airMacroSlider,
        &droneLevelLabel,  &timbreMacroLabel,  &shimmerLabel,  &spaceMixLabel,
        &spaceWarpLabel,   &spaceModLabel,     &spaceDampLabel, &airMacroLabel })
    {
        c->setVisible (isStage);
    }

    bool isSynth = (currentTab == 1);
    for (auto* c : std::initializer_list<juce::Component*> {
        &oscAPreview, &oscBPreview,
        &oscATableBox, &oscAWarpModeBox, &oscAPosSlider, &oscAWarpSlider, &oscALevelSlider,
        &oscAPosLabel, &oscAWarpLabel, &oscALevelLabel,
        &oscBTableBox, &oscBPosSlider, &oscBOctSlider, &oscBLevelSlider, &airNoiseSlider,
        &oscBPosLabel, &oscBOctLabel, &oscBLevelLabel, &airNoiseLabel,
        &filterModeBox, &lfo1ShapeBox, &lfo2ShapeBox,
        &filterResSlider, &filterEnvSlider, &driveSlider,
        &lfo1RateSlider, &lfo1WtSlider, &lfo2RateSlider, &lfo2CutSlider,
        &filterResLabel, &filterEnvLabel, &driveLabel,
        &lfo1RateLabel, &lfo1WtLabel, &lfo2RateLabel, &lfo2CutLabel,
        &detuneSlider, &widthSlider, &glideSlider, &attackSlider, &releaseSlider,
        &detuneLabel, &widthLabel, &glideLabel, &attackLabel, &releaseLabel,
        &midiKeyboard })
    {
        c->setVisible (isSynth);
    }

    for (size_t i = 0; i < 6; ++i)
    {
        voiceFaders[i].setVisible (isSynth);
        voiceLabels[i].setVisible (isSynth);
    }

    resized();
    repaint();
}

void PluginEditor::timerCallback()
{
    int activeKey = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("DRONE_KEY"));
    int activeOct = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("DRONE_OCTAVE"));
    bool droneOn  = *audioProcessor.apvts.getRawParameterValue ("DRONE_ON") > 0.5f;
    bool prayerOn = *audioProcessor.apvts.getRawParameterValue ("PRAYER_MACRO") > 0.5f;

    for (int i = 0; i < 12; ++i)
    {
        auto& btn = globalKeyButtons[static_cast<size_t> (i)];
        if (i == activeKey)
        {
            btn.setColour (juce::TextButton::buttonColourId, HaloPalette::boneWhite);
            btn.setColour (juce::TextButton::textColourOffId, HaloPalette::obsidian);
        }
        else
        {
            btn.setColour (juce::TextButton::buttonColourId, HaloPalette::charcoal);
            btn.setColour (juce::TextButton::textColourOffId, HaloPalette::mutedText);
        }
    }

    for (int o = 0; o < 3; ++o)
    {
        auto& obtn = octaveButtons[static_cast<size_t> (o)];
        if (o == activeOct)
        {
            obtn.setColour (juce::TextButton::buttonColourId, HaloPalette::amberGold);
            obtn.setColour (juce::TextButton::textColourOffId, HaloPalette::obsidian);
        }
        else
        {
            obtn.setColour (juce::TextButton::buttonColourId, HaloPalette::charcoal);
            obtn.setColour (juce::TextButton::textColourOffId, HaloPalette::mutedText);
        }
    }

    dronePowerButton.setButtonText (droneOn ? "DRONE: ON" : "DRONE: OFF");
    dronePowerButton.setColour (juce::TextButton::buttonOnColourId, HaloPalette::boneWhite);
    prayerMacroButton.setButtonText (prayerOn ? "SWELL: ON" : "SWELL");

    auto syncLearnState = [this] (MidiLearnableSlider& slider, const char* paramID)
    {
        slider.setMidiLearnState (audioProcessor.getMidiCCForParam (paramID),
                                  audioProcessor.isLearningParam (paramID));
    };

    syncLearnState (masterVolSlider,   "MASTER_VOL");
    syncLearnState (droneLevelSlider,  "DRONE_LEVEL");
    syncLearnState (timbreMacroSlider, "MORPH_X");
    syncLearnState (shimmerSlider,     "SHIMMER_AMT");
    syncLearnState (spaceMixSlider,    "AMBIENCE_MIX");
    syncLearnState (spaceWarpSlider,   "SPACE_WARP");
    syncLearnState (spaceModSlider,    "SPACE_MOD");
    syncLearnState (spaceDampSlider,   "SPACE_DAMP");
    syncLearnState (airMacroSlider,    "AIR_NOISE");

    if (currentTab == 0)
    {
        float rms = 0.5f * (audioProcessor.outLevelL.load (std::memory_order_relaxed)
                          + audioProcessor.outLevelR.load (std::memory_order_relaxed));
        float modW = audioProcessor.liveModWheel.load (std::memory_order_relaxed);
        float expr = audioProcessor.liveExpression.load (std::memory_order_relaxed);
        morphPad.tickAnimation (rms, modW, expr);
    }
    else
    {
        int oscATab = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("OSC_A_TABLE"));
        int oscAWm  = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("OSC_A_WARP_MODE"));
        float oscAW = *audioProcessor.apvts.getRawParameterValue ("OSC_A_WARP");
        float livePosA = audioProcessor.liveOscAPos.load (std::memory_order_relaxed);
        oscAPreview.updateState (oscATab, livePosA, oscAW, oscAWm);

        int oscBTab = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("OSC_B_TABLE"));
        float livePosB = audioProcessor.liveOscBPos.load (std::memory_order_relaxed);
        oscBPreview.updateState (oscBTab, livePosB, 0.0f, 0);
    }

    repaint();
}

void PluginEditor::paint (juce::Graphics& g)
{
    auto fullBounds = getLocalBounds().toFloat();
    g.fillAll (HaloPalette::obsidian);

    // Warm matte obsidian atmospheric background + subtle film grain
    if (bgImage.isValid())
    {
        juce::Graphics::ScopedSaveState save (g);
        g.setOpacity (0.85f);
        g.drawImage (bgImage, fullBounds, juce::RectanglePlacement::fillDestination);
    }

    if (grainImage.isValid())
    {
        juce::Graphics::ScopedSaveState save (g);
        g.setOpacity (0.20f);
        const int gw = grainImage.getWidth();
        const int gh = grainImage.getHeight();
        for (int gy = 0; gy < getHeight(); gy += gh)
            for (int gx = 0; gx < getWidth(); gx += gw)
                g.drawImageAt (grainImage, gx, gy);
    }

    // ==========================================================================
    // FLEX-INSPIRED TOP HEADER BAR (y = 0..48)
    // ==========================================================================
    g.setColour (HaloPalette::obsidian.withAlpha (0.92f));
    g.fillRect (0, 0, getWidth(), 48);
    g.setColour (HaloPalette::hairline);
    g.drawHorizontalLine (48, 0.0f, static_cast<float> (getWidth()));

    g.setFont (juce::FontOptions (16.5f, juce::Font::bold));
    g.setColour (HaloPalette::boneWhite);
    g.drawText ("H A L O", 18, 7, 130, 20, juce::Justification::left);

    g.setFont (juce::FontOptions (7.8f, juce::Font::bold));
    g.setColour (HaloPalette::amberGold);
    g.drawText ("AMBIENT SCORING ENGINE", 18, 27, 180, 12, juce::Justification::left);

    // Minimalist Stereo Level Bars (right of MASTER dial)
    float lvlL = juce::jlimit (0.0f, 1.0f, audioProcessor.outLevelL.load (std::memory_order_relaxed) * 2.4f);
    float lvlR = juce::jlimit (0.0f, 1.0f, audioProcessor.outLevelR.load (std::memory_order_relaxed) * 2.4f);

    int meterX = getWidth() - 122;
    g.setColour (HaloPalette::recessed);
    g.fillRoundedRectangle (static_cast<float> (meterX), 17.0f, 104.0f, 4.0f, 1.0f);
    g.fillRoundedRectangle (static_cast<float> (meterX), 26.0f, 104.0f, 4.0f, 1.0f);

    g.setColour (HaloPalette::boneWhite);
    g.fillRoundedRectangle (static_cast<float> (meterX), 17.0f, 104.0f * lvlL, 4.0f, 1.0f);
    g.setColour (HaloPalette::amberGold);
    g.fillRoundedRectangle (static_cast<float> (meterX), 26.0f, 104.0f * lvlR, 4.0f, 1.0f);

    if (currentTab == 0)
    {
        // ======================================================================
        // TAB 0: 3-ZONE STAGE VIEW (MORPH FIELD + PACK BROWSER + 8-MACRO ROW + FOOTER)
        // ======================================================================

        // Zone 3: FLEX-Style 8-Macro Row Container (y = 438..532)
        juce::Rectangle<float> macroStrip (16.0f, 438.0f, static_cast<float> (getWidth() - 32), 94.0f);
        g.setColour (HaloPalette::charcoal);
        g.fillRoundedRectangle (macroStrip, 3.0f);
        g.setColour (HaloPalette::hairline);
        g.drawRoundedRectangle (macroStrip.reduced (0.5f), 3.0f, 1.0f);

        float colW = macroStrip.getWidth() / 8.0f;
        for (int c = 1; c < 8; ++c)
        {
            float vx = macroStrip.getX() + static_cast<float> (c) * colW;
            g.setColour (HaloPalette::hairline);
            g.drawVerticalLine (static_cast<int> (vx), macroStrip.getY() + 12.0f, macroStrip.getBottom() - 12.0f);
        }

        // Performance & Setlist / Key Footer (y = 540..610)
        juce::Rectangle<float> footerRect (16.0f, 540.0f, static_cast<float> (getWidth() - 32), 70.0f);
        g.setColour (HaloPalette::charcoal);
        g.fillRoundedRectangle (footerRect, 3.0f);
        g.setColour (HaloPalette::hairline);
        g.drawRoundedRectangle (footerRect.reduced (0.5f), 3.0f, 1.0f);
        g.drawHorizontalLine (574, footerRect.getX() + 8.0f, footerRect.getRight() - 8.0f);

        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.setColour (HaloPalette::mutedText);
        g.drawText ("KEY", 26, 545, 30, 26, juce::Justification::left);
        g.drawText ("OCT", 514, 545, 28, 26, juce::Justification::left);

        const auto& slots = setlistManager.getSlots();
        int curIdx = setlistManager.getCurrentSlotIndex();
        if (! slots.empty() && curIdx >= 0 && curIdx < static_cast<int> (slots.size()))
        {
            const std::array<juce::String, 12> noteNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const std::array<juce::String, 3> octNames   { "I", "II", "III" };
            const auto& slot = slots[static_cast<size_t> (curIdx)];
            juce::String badge = "SETLIST [" + juce::String (curIdx + 1) + "/" + juce::String (slots.size()) + "]   "
                               + slot.songTitle + "   ·   KEY "
                               + noteNames[static_cast<size_t> (juce::jlimit (0, 11, slot.keyIndex))] + " ("
                               + octNames[static_cast<size_t> (juce::jlimit (0, 2, slot.octaveIndex))] + ")";
            g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            g.setColour (HaloPalette::boneWhite);
            g.drawText (badge, 192, 576, 556, 28, juce::Justification::centred);
        }
    }
    else
    {
        // ======================================================================
        // TAB 1: NOCTUA / FLEX SYNTH ENGINE VIEW
        // ======================================================================
        auto drawEngineCard = [&g] (float x, float y, float w, float h, const juce::String& title, juce::Colour titleCol)
        {
            g.setColour (HaloPalette::charcoal);
            g.fillRoundedRectangle (x, y, w, h, 3.0f);
            g.setColour (HaloPalette::hairline);
            g.drawRoundedRectangle (x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 3.0f, 1.0f);

            g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
            g.setColour (titleCol);
            g.drawText (title, static_cast<int> (x) + 12, static_cast<int> (y) + 6, static_cast<int> (w) - 24, 14, juce::Justification::left);

            g.setColour (HaloPalette::hairline.withAlpha (0.6f));
            g.drawHorizontalLine (static_cast<int> (y) + 22, x + 10.0f, x + w - 10.0f);
        };

        // Row 1 (y = 58..218)
        drawEngineCard (16.0f,  58.0f, 458.0f, 160.0f, "OSC A  //  WAVETABLE & WARP", HaloPalette::boneWhite);
        drawEngineCard (486.0f, 58.0f, 458.0f, 160.0f, "OSC B  //  SHIMMER LAYER & AIR", HaloPalette::amberGold);

        // Row 2 (y = 228..354)
        drawEngineCard (16.0f,  228.0f, 458.0f, 126.0f, "FILTER  //  ZDF ANALOG & DRIVE", HaloPalette::boneWhite);
        drawEngineCard (486.0f, 228.0f, 458.0f, 126.0f, "MODULATION  //  LFO 1 (WT) & LFO 2 (CUT)", HaloPalette::amberGold);

        // Row 3 (y = 364..502)
        drawEngineCard (16.0f,  364.0f, 300.0f, 138.0f, "VOICING  //  HARMONIC MIXER", HaloPalette::boneWhite);
        drawEngineCard (326.0f, 364.0f, 380.0f, 138.0f, "UNISON, GLIDE & ENVELOPE", HaloPalette::amberGold);

        juce::Rectangle<float> scopeRect (716.0f, 364.0f, 228.0f, 138.0f);
        drawEngineCard (scopeRect.getX(), scopeRect.getY(), scopeRect.getWidth(), scopeRect.getHeight(), "OUTPUT SCOPE", HaloPalette::boneWhite);

        juce::Path scopePath;
        float midY = scopeRect.getCentreY() + 10.0f;
        float ampY = scopeRect.getHeight() * 0.30f;
        float startX = scopeRect.getX() + 12.0f;
        float stepX  = (scopeRect.getWidth() - 24.0f) / static_cast<float> (HaloEngineAudioProcessor::scopeSize - 1);

        for (int i = 0; i < HaloEngineAudioProcessor::scopeSize; ++i)
        {
            float sample = audioProcessor.scopeSamples[static_cast<size_t> (i)].load (std::memory_order_relaxed);
            float px = startX + i * stepX;
            float py = midY - sample * ampY;
            if (i == 0) scopePath.startNewSubPath (px, py);
            else scopePath.lineTo (px, py);
        }

        g.setColour (HaloPalette::amberGold.withAlpha (0.24f));
        g.strokePath (scopePath, juce::PathStrokeType (3.2f));
        g.setColour (HaloPalette::boneWhite);
        g.strokePath (scopePath, juce::PathStrokeType (1.4f));

        // Compact Key/Octave/Drone Bar above keyboard (y = 508..538)
        g.setColour (HaloPalette::charcoal);
        g.fillRoundedRectangle (16.0f, 508.0f, static_cast<float> (getWidth() - 32), 30.0f, 2.0f);
        g.setColour (HaloPalette::hairline);
        g.drawRoundedRectangle (16.5f, 508.5f, static_cast<float> (getWidth() - 33), 29.0f, 2.0f, 1.0f);

        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.setColour (HaloPalette::mutedText);
        g.drawText ("KEY", 26, 510, 30, 26, juce::Justification::left);
        g.drawText ("OCT", 514, 510, 28, 26, juce::Justification::left);
    }
}

void PluginEditor::resized()
{
    // Top Header Controls (y = 0..48)
    stageTabButton.setBounds   (212, 10, 62, 28);
    synthTabButton.setBounds   (278, 10, 66, 28);

    prevPresetButton.setBounds (362, 10, 22, 28);
    presetSelector.setBounds   (386, 10, 220, 28);
    nextPresetButton.setBounds (608, 10, 22, 28);
    initPresetButton.setBounds (638, 10, 44, 28);
    savePresetButton.setBounds (686, 10, 46, 28);

    masterVolLabel.setBounds   (748, 2,  50, 10);
    masterVolSlider.setBounds  (755, 12, 36, 34);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h)
    {
        l.setBounds (x, y, w, 13);
        s.setBounds (x, y + 13, w, h);
    };

    if (currentTab == 0)
    {
        // Global Key/Octave/Drone inside Footer Top Row (y = 545..571)
        int kx = 58;
        for (int i = 0; i < 12; ++i)
            globalKeyButtons[static_cast<size_t> (i)].setBounds (kx + i * 37, 545, 34, 24);

        int ox = 544;
        for (int o = 0; o < 3; ++o)
            octaveButtons[static_cast<size_t> (o)].setBounds (ox + o * 38, 545, 34, 24);

        dronePowerButton.setBounds  (760, 545, 86, 24);
        prayerMacroButton.setBounds (852, 545, 82, 24);

        // Setlist Controls inside Footer Bottom Row (y = 577..603)
        prevSongButton.setBounds   (24,  577, 76, 25);
        nextSongButton.setBounds   (104, 577, 76, 25);
        addSongButton.setBounds    (760, 577, 86, 25);
        removeSongButton.setBounds (852, 577, 82, 25);
    }
    else
    {
        // Compact Key/Octave/Drone above MIDI Keyboard (y = 511..535)
        int kx = 58;
        for (int i = 0; i < 12; ++i)
            globalKeyButtons[static_cast<size_t> (i)].setBounds (kx + i * 37, 511, 34, 24);

        int ox = 544;
        for (int o = 0; o < 3; ++o)
            octaveButtons[static_cast<size_t> (o)].setBounds (ox + o * 38, 511, 34, 24);

        dronePowerButton.setBounds  (760, 511, 86, 24);
        prayerMacroButton.setBounds (852, 511, 82, 24);
    }

    // ==========================================================================
    // TAB 0: 3-ZONE STAGE VIEW LAYOUT
    // ==========================================================================
    morphPad.setBounds    (16,  58, 620, 372);
    packBrowser.setBounds (648, 58, 296, 372);

    const int stripX = 16;
    const int stripY = 444;
    const int colW   = (getWidth() - 32) / 8; // 116px per macro
    const int kW     = 84;
    const int kH     = 68;
    const int kOff   = (colW - kW) / 2;

    placeKnob (droneLevelSlider,  droneLevelLabel,  stripX + colW * 0 + kOff, stripY, kW, kH);
    placeKnob (timbreMacroSlider, timbreMacroLabel, stripX + colW * 1 + kOff, stripY, kW, kH);
    placeKnob (shimmerSlider,     shimmerLabel,     stripX + colW * 2 + kOff, stripY, kW, kH);
    placeKnob (spaceMixSlider,    spaceMixLabel,    stripX + colW * 3 + kOff, stripY, kW, kH);
    placeKnob (spaceWarpSlider,   spaceWarpLabel,   stripX + colW * 4 + kOff, stripY, kW, kH);
    placeKnob (spaceModSlider,    spaceModLabel,    stripX + colW * 5 + kOff, stripY, kW, kH);
    placeKnob (spaceDampSlider,   spaceDampLabel,   stripX + colW * 6 + kOff, stripY, kW, kH);
    placeKnob (airMacroSlider,    airMacroLabel,    stripX + colW * 7 + kOff, stripY, kW, kH);

    // ==========================================================================
    // TAB 1: SYNTH ENGINE LAYOUT
    // ==========================================================================
    // Row 1 (y = 58..218)
    oscATableBox.setBounds    (28, 86,  194, 22);
    oscAWarpModeBox.setBounds (28, 112, 194, 22);
    oscAPreview.setBounds     (28, 140, 194, 68);

    placeKnob (oscAPosSlider,   oscAPosLabel,   232, 96, 76, 82);
    placeKnob (oscAWarpSlider,  oscAWarpLabel,  310, 96, 76, 82);
    placeKnob (oscALevelSlider, oscALevelLabel, 388, 96, 76, 82);

    oscBTableBox.setBounds (498, 86,  194, 22);
    oscBPreview.setBounds  (498, 114, 194, 94);

    placeKnob (oscBPosSlider,   oscBPosLabel,   698, 96, 60, 74);
    placeKnob (oscBOctSlider,   oscBOctLabel,   759, 96, 60, 74);
    placeKnob (oscBLevelSlider, oscBLevelLabel, 820, 96, 60, 74);
    placeKnob (airNoiseSlider,  airNoiseLabel,  881, 96, 60, 74);

    // Row 2 (y = 228..354)
    filterModeBox.setBounds (28, 260, 160, 24);
    placeKnob (filterResSlider, filterResLabel, 200, 256, 86, 78);
    placeKnob (filterEnvSlider, filterEnvLabel, 290, 256, 86, 78);
    placeKnob (driveSlider,     driveLabel,     380, 256, 86, 78);

    lfo1ShapeBox.setBounds (498, 260, 102, 24);
    placeKnob (lfo1RateSlider, lfo1RateLabel, 604, 256, 56, 72);
    placeKnob (lfo1WtSlider,   lfo1WtLabel,   662, 256, 56, 72);

    lfo2ShapeBox.setBounds (724, 260, 102, 24);
    placeKnob (lfo2RateSlider, lfo2RateLabel, 830, 256, 54, 72);
    placeKnob (lfo2CutSlider,  lfo2CutLabel,  886, 256, 54, 72);

    // Row 3 (y = 364..502)
    for (size_t i = 0; i < 6; ++i)
    {
        int fx = 26 + static_cast<int> (i) * 47;
        voiceLabels[i].setBounds (fx, 392, 42, 12);
        voiceFaders[i].setBounds (fx + 7, 406, 28, 86);
    }

    int gStartX = 334;
    int gW = 73;
    placeKnob (detuneSlider,  detuneLabel,  gStartX + gW * 0, 396, gW, 74);
    placeKnob (widthSlider,   widthLabel,   gStartX + gW * 1, 396, gW, 74);
    placeKnob (glideSlider,   glideLabel,   gStartX + gW * 2, 396, gW, 74);
    placeKnob (attackSlider,  attackLabel,  gStartX + gW * 3, 396, gW, 74);
    placeKnob (releaseSlider, releaseLabel, gStartX + gW * 4, 396, gW, 74);

    // MIDI Keyboard along bottom of Engine view (y = 544..610)
    midiKeyboard.setBounds (16, 544, getWidth() - 32, 66);
}
