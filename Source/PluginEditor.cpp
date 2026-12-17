#include "PluginEditor.h"

PluginEditor::PluginEditor (HaloEngineAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      morphPad (p),
      oscAPreview (p.wavetableBank, juce::Colour (0xff4FD1C5)),
      oscBPreview (p.wavetableBank, juce::Colour (0xffA78BFA)),
      midiKeyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&customLookAndFeel);
    setSize (920, 580);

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

    initPresetButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1E293B));
    initPresetButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff38BDF8));
    savePresetButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1E293B));
    savePresetButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff4FD1C5));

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
        morphPad.repaint();
    };
    savePresetButton.onClick = [this] { triggerSavePresetDialog(); };

    masterVolSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    masterVolSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    masterVolSlider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffF59E0B));
    addAndMakeVisible (masterVolSlider);

    masterVolLabel.setText ("MASTER", juce::dontSendNotification);
    masterVolLabel.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    masterVolLabel.setColour (juce::Label::textColourId, juce::Colour (0xffF59E0B));
    masterVolLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (masterVolLabel);

    masterVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "MASTER_VOL", masterVolSlider);
    masterVolSlider.onRightClick = [this] { showMidiLearnMenuForParam (&masterVolSlider, "MASTER_VOL", "MASTER"); };

    // ==========================================================================
    // GLOBAL ROOT KEY + OCTAVE BAR (ALWAYS ON SCREEN)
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

    const std::array<juce::String, 3> octLabels { "LOW", "MID", "HIGH" };
    for (int o = 0; o < 3; ++o)
    {
        auto& obtn = octaveButtons[static_cast<size_t> (o)];
        obtn.setButtonText (octLabels[static_cast<size_t> (o)]);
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
    prayerMacroButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffF59E0B));
    addAndMakeVisible (prayerMacroButton);
    prayerMacroAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "PRAYER_MACRO", prayerMacroButton);

    auto configureKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& text, juce::Colour accent)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 46, 13);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffCBD5E1));
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        label.setColour (juce::Label::textColourId, juce::Colour (0xff94A3B8));
        label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (label);
    };

    // ==========================================================================
    // TAB 0: STAGE VIEW CONTROLS
    // ==========================================================================
    addAndMakeVisible (morphPad);
    addAndMakeVisible (prevSongButton);
    addAndMakeVisible (nextSongButton);
    addAndMakeVisible (addSongButton);
    addAndMakeVisible (removeSongButton);
    addSongButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff4FD1C5));
    removeSongButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffF87171));
    prevSongButton.onClick = [this]
    {
        int pIdx = setlistManager.triggerSlot (setlistManager.getCurrentSlotIndex() - 1, audioProcessor.apvts);
        currentPresetIdx = pIdx;
        presetSelector.setSelectedId (pIdx + 1, juce::dontSendNotification);
        repaint();
    };
    nextSongButton.onClick = [this]
    {
        int pIdx = setlistManager.triggerSlot (setlistManager.getCurrentSlotIndex() + 1, audioProcessor.apvts);
        currentPresetIdx = pIdx;
        presetSelector.setSelectedId (pIdx + 1, juce::dontSendNotification);
        repaint();
    };
    addSongButton.onClick    = [this] { triggerAddSetlistSlotDialog(); };
    removeSongButton.onClick = [this] { setlistManager.removeCurrentSlot(); repaint(); };

    configureKnob (droneLevelSlider, droneLevelLabel, "DRONE LVL",   juce::Colour (0xff4FD1C5));
    configureKnob (shimmerSlider,    shimmerLabel,    "SHIMMER", juce::Colour (0xffA78BFA));
    configureKnob (decaySlider,      decayLabel,      "TIME", juce::Colour (0xff38BDF8));
    configureKnob (mixSlider,        mixLabel,        "MIX",  juce::Colour (0xff4FD1C5));

    configureKnob (spaceWarpSlider,  spaceWarpLabel,  "SIZE",  juce::Colour (0xffA78BFA));
    configureKnob (spaceModSlider,   spaceModLabel,   "CHORUS",  juce::Colour (0xff38BDF8));
    configureKnob (spaceDampSlider,  spaceDampLabel,  "DAMP",    juce::Colour (0xff94A3B8));

    droneLevelAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DRONE_LEVEL",    droneLevelSlider);
    shimmerAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SHIMMER_AMT",    shimmerSlider);
    decayAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "AMBIENCE_DECAY", decaySlider);
    mixAtt        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "AMBIENCE_MIX",   mixSlider);

    spaceWarpAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SPACE_WARP",     spaceWarpSlider);
    spaceModAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SPACE_MOD",      spaceModSlider);
    spaceDampAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SPACE_DAMP",     spaceDampSlider);

    droneLevelSlider.onRightClick = [this] { showMidiLearnMenuForParam (&droneLevelSlider, "DRONE_LEVEL",    "DRONE LVL"); };
    shimmerSlider.onRightClick    = [this] { showMidiLearnMenuForParam (&shimmerSlider,    "SHIMMER_AMT",    "SHIMMER"); };
    decaySlider.onRightClick      = [this] { showMidiLearnMenuForParam (&decaySlider,      "AMBIENCE_DECAY", "TIME"); };
    mixSlider.onRightClick        = [this] { showMidiLearnMenuForParam (&mixSlider,        "AMBIENCE_MIX",   "MIX"); };
    spaceWarpSlider.onRightClick  = [this] { showMidiLearnMenuForParam (&spaceWarpSlider,  "SPACE_WARP",     "SIZE"); };
    spaceModSlider.onRightClick   = [this] { showMidiLearnMenuForParam (&spaceModSlider,   "SPACE_MOD",      "CHORUS"); };
    spaceDampSlider.onRightClick  = [this] { showMidiLearnMenuForParam (&spaceDampSlider,  "SPACE_DAMP",     "DAMP"); };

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

    configureKnob (oscAPosSlider,   oscAPosLabel,   "WT POS",    juce::Colour (0xff4FD1C5));
    configureKnob (oscAWarpSlider,  oscAWarpLabel,  "WARP AMT",  juce::Colour (0xff4FD1C5));
    configureKnob (oscALevelSlider, oscALevelLabel, "OSC A LVL", juce::Colour (0xff4FD1C5));

    configureKnob (oscBPosSlider,   oscBPosLabel,   "WT POS",    juce::Colour (0xffA78BFA));
    configureKnob (oscBOctSlider,   oscBOctLabel,   "OCTAVE",    juce::Colour (0xffA78BFA));
    configureKnob (oscBLevelSlider, oscBLevelLabel, "OSC B LVL", juce::Colour (0xffA78BFA));
    configureKnob (airNoiseSlider,  airNoiseLabel,  "AIR BREATH",juce::Colour (0xff38BDF8));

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

    configureKnob (filterResSlider, filterResLabel, "RESONANCE",  juce::Colour (0xff38BDF8));
    configureKnob (filterEnvSlider, filterEnvLabel, "ENV2 -> CUT",juce::Colour (0xff38BDF8));
    configureKnob (driveSlider,     driveLabel,     "SATURATION", juce::Colour (0xffF59E0B));

    configureKnob (lfo1RateSlider,  lfo1RateLabel,  "LFO1 RATE",  juce::Colour (0xff4FD1C5));
    configureKnob (lfo1WtSlider,    lfo1WtLabel,    "LFO1 -> WT", juce::Colour (0xff4FD1C5));
    configureKnob (lfo2RateSlider,  lfo2RateLabel,  "LFO2 RATE",  juce::Colour (0xffA78BFA));
    configureKnob (lfo2CutSlider,   lfo2CutLabel,   "LFO2 -> CUT",juce::Colour (0xffA78BFA));

    filterResAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_RES",      filterResSlider);
    filterEnvAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "FILTER_ENV_AMT", filterEnvSlider);
    driveAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_DRIVE",    driveSlider);

    lfo1RateAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO1_RATE",      lfo1RateSlider);
    lfo1WtAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO1_WT_AMT",    lfo1WtSlider);
    lfo2RateAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO2_RATE",      lfo2RateSlider);
    lfo2CutAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "LFO2_CUT_AMT",   lfo2CutSlider);

    const std::array<juce::String, 6> voiceParamIDs { "VOICE_SUB", "VOICE_ROOT", "VOICE_FIFTH", "VOICE_OCT", "VOICE_NINTH", "VOICE_HIGH" };
    const std::array<juce::String, 6> voiceNames    { "LOW", "ROOT", "5TH", "OCT", "9TH", "HI 5TH" };
    const std::array<juce::Colour, 6> voiceColors   {
        juce::Colour (0xff38BDF8), juce::Colour (0xff4FD1C5), juce::Colour (0xff4FD1C5),
        juce::Colour (0xffA78BFA), juce::Colour (0xffA78BFA), juce::Colour (0xffF59E0B)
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
        lbl.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        lbl.setColour (juce::Label::textColourId, juce::Colour (0xff94A3B8));
        lbl.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (lbl);

        voiceAtts[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, voiceParamIDs[i], fader);
    }

    configureKnob (detuneSlider,  detuneLabel,  "UNISON",  juce::Colour (0xffA78BFA));
    configureKnob (widthSlider,   widthLabel,   "WIDTH",   juce::Colour (0xff38BDF8));
    configureKnob (glideSlider,   glideLabel,   "GLIDE",   juce::Colour (0xff4FD1C5));
    configureKnob (attackSlider,  attackLabel,  "ATTACK",  juce::Colour (0xff4FD1C5));
    configureKnob (releaseSlider, releaseLabel, "RELEASE", juce::Colour (0xff4FD1C5));

    detuneAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_DETUNE",  detuneSlider);
    widthAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_WIDTH",   widthSlider);
    glideAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_GLIDE",   glideSlider);
    attackAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_ATTACK",  attackSlider);
    releaseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SYNTH_RELEASE", releaseSlider);

    midiKeyboard.setKeyWidth (21.0f);
    midiKeyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffE2E8F0));
    midiKeyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff121824));
    midiKeyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0xff4FD1C5));
    addAndMakeVisible (midiKeyboard);

    loadPresetIndex (0);
    setActiveTab (0);
    startTimerHz (30);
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
}

void PluginEditor::loadPresetIndex (int newIndex)
{
    const auto all = HaloPresetBank::getAllPresets();
    int count = static_cast<int> (all.size());
    if (count == 0) return;

    currentPresetIdx = ((newIndex % count) + count) % count;
    presetSelector.setSelectedId (currentPresetIdx + 1, juce::dontSendNotification);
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
                              currentTab == 0 ? juce::Colour (0xff4FD1C5) : juce::Colour (0xff161C27));
    stageTabButton.setColour (juce::TextButton::textColourOffId,
                              currentTab == 0 ? juce::Colour (0xff0B0F17) : juce::Colour (0xff94A3B8));

    synthTabButton.setColour (juce::TextButton::buttonColourId,
                              currentTab == 1 ? juce::Colour (0xffA78BFA) : juce::Colour (0xff161C27));
    synthTabButton.setColour (juce::TextButton::textColourOffId,
                              currentTab == 1 ? juce::Colour (0xff0B0F17) : juce::Colour (0xff94A3B8));

    bool isStage = (currentTab == 0);
    morphPad.setVisible (isStage);
    prevSongButton.setVisible (isStage);
    nextSongButton.setVisible (isStage);
    addSongButton.setVisible (isStage);
    removeSongButton.setVisible (isStage);

    for (auto* c : std::initializer_list<juce::Component*> {
        &droneLevelSlider, &shimmerSlider, &decaySlider, &mixSlider,
        &spaceWarpSlider, &spaceModSlider, &spaceDampSlider,
        &droneLevelLabel, &shimmerLabel, &decayLabel, &mixLabel,
        &spaceWarpLabel, &spaceModLabel, &spaceDampLabel })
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
            btn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff4FD1C5));
            btn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff0B0F17));
        }
        else
        {
            btn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151B26));
            btn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff94A3B8));
        }
    }

    for (int o = 0; o < 3; ++o)
    {
        auto& obtn = octaveButtons[static_cast<size_t> (o)];
        if (o == activeOct)
        {
            obtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffA78BFA));
            obtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff0B0F17));
        }
        else
        {
            obtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151B26));
            obtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff94A3B8));
        }
    }

    dronePowerButton.setButtonText (droneOn ? "DRONE: ON" : "DRONE: OFF");
    dronePowerButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4FD1C5));
    prayerMacroButton.setButtonText (prayerOn ? "SWELL: ON" : "SWELL");

    auto syncLearnState = [this] (MidiLearnableSlider& slider, const char* paramID)
    {
        slider.setMidiLearnState (audioProcessor.getMidiCCForParam (paramID),
                                  audioProcessor.isLearningParam (paramID));
    };

    syncLearnState (masterVolSlider,  "MASTER_VOL");
    syncLearnState (droneLevelSlider, "DRONE_LEVEL");
    syncLearnState (shimmerSlider,    "SHIMMER_AMT");
    syncLearnState (decaySlider,      "AMBIENCE_DECAY");
    syncLearnState (mixSlider,        "AMBIENCE_MIX");
    syncLearnState (spaceWarpSlider,  "SPACE_WARP");
    syncLearnState (spaceModSlider,   "SPACE_MOD");
    syncLearnState (spaceDampSlider,  "SPACE_DAMP");

    if (currentTab == 0)
    {
        morphPad.repaint();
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
    g.fillAll (juce::Colour (0xff0B0F17));

    // Top Header Bar
    g.setColour (juce::Colour (0xff101622));
    g.fillRect (0, 0, getWidth(), 50);
    g.setColour (juce::Colour (0xff1E2636));
    g.drawHorizontalLine (50, 0.0f, static_cast<float> (getWidth()));

    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffF8FAFC));
    g.drawText ("HALO ENGINE", 16, 7, 180, 20, juce::Justification::left);

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xff4FD1C5));
    g.drawText ("AMBIENT WAVETABLE & SHIMMER SYNTH", 17, 28, 250, 14, juce::Justification::left);

    // Output Stereo Meters
    float lvlL = juce::jlimit (0.0f, 1.0f, audioProcessor.outLevelL.load (std::memory_order_relaxed) * 2.4f);
    float lvlR = juce::jlimit (0.0f, 1.0f, audioProcessor.outLevelR.load (std::memory_order_relaxed) * 2.4f);

    int meterX = getWidth() - 94;
    g.setColour (juce::Colour (0xff18202F));
    g.fillRoundedRectangle (static_cast<float> (meterX), 15.0f, 78.0f, 6.0f, 3.0f);
    g.fillRoundedRectangle (static_cast<float> (meterX), 25.0f, 78.0f, 6.0f, 3.0f);

    g.setColour (juce::Colour (0xff4FD1C5));
    g.fillRoundedRectangle (static_cast<float> (meterX), 15.0f, 78.0f * lvlL, 6.0f, 3.0f);
    g.fillRoundedRectangle (static_cast<float> (meterX), 25.0f, 78.0f * lvlR, 6.0f, 3.0f);

    // Global Root Key + Octave Bar (y = 56..92)
    g.setColour (juce::Colour (0xff101622));
    g.fillRoundedRectangle (16.0f, 56.0f, static_cast<float> (getWidth() - 32), 36.0f, 8.0f);
    g.setColour (juce::Colour (0xff1E2636));
    g.drawRoundedRectangle (16.0f, 56.0f, static_cast<float> (getWidth() - 32), 36.0f, 8.0f, 1.0f);

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xff94A3B8));
    g.drawText ("ROOT KEY", 26, 56, 68, 36, juce::Justification::left);

    int topOffset = 100;

    if (currentTab == 0)
    {
        // ======================================================================
        // TAB 0: STAGE VIEW (MORPH PAD + REVERB & SHIMMER)
        // ======================================================================
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xff94A3B8));
        g.drawText ("2D TIMBRE & SHIMMER MORPH PAD", 20, topOffset, 260, 16, juce::Justification::left);

        int setlistH = 44;
        int mainAreaBottom = getHeight() - setlistH - 18;
        int rightX = getWidth() - 356;
        int revCardH = 198;
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (static_cast<float> (rightX), static_cast<float> (topOffset), 340.0f, static_cast<float> (revCardH), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (static_cast<float> (rightX), static_cast<float> (topOffset), 340.0f, static_cast<float> (revCardH), 8.0f, 1.0f);

        int barY = getHeight() - setlistH - 10;
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (16.0f, static_cast<float> (barY), static_cast<float> (getWidth() - 32), static_cast<float> (setlistH), 8.0f);
        g.setColour (juce::Colour (0xff273244));
        g.drawRoundedRectangle (16.0f, static_cast<float> (barY), static_cast<float> (getWidth() - 32), static_cast<float> (setlistH), 8.0f, 1.0f);

        const auto& slots = setlistManager.getSlots();
        int curIdx = setlistManager.getCurrentSlotIndex();
        if (! slots.empty() && curIdx >= 0 && curIdx < static_cast<int> (slots.size()))
        {
            const std::array<juce::String, 12> noteNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const std::array<juce::String, 3> octNames   { "LOW", "MID", "HIGH" };
            const auto& slot = slots[static_cast<size_t> (curIdx)];
            juce::String badge = "SETLIST [" + juce::String (curIdx + 1) + "/" + juce::String (slots.size()) + "]   "
                               + slot.songTitle + "   |   KEY: "
                               + noteNames[static_cast<size_t> (juce::jlimit (0, 11, slot.keyIndex))] + " ("
                               + octNames[static_cast<size_t> (juce::jlimit (0, 2, slot.octaveIndex))] + ")";
            g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.setColour (juce::Colour (0xffF8FAFC));
            g.drawText (badge, 232, barY, 446, setlistH, juce::Justification::centred);
        }

        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xffA78BFA));
        g.drawText ("REVERB & SHIMMER", rightX + 14, topOffset + 8, 240, 15, juce::Justification::left);

        int vizTop = topOffset + 208;
        int vizH = mainAreaBottom - vizTop;
        juce::Rectangle<float> vizRect (static_cast<float> (rightX), static_cast<float> (vizTop), 340.0f, static_cast<float> (vizH));
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (vizRect, 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (vizRect, 8.0f, 1.0f);

        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xff4FD1C5));
        g.drawText ("PARAMETER & SHIMMER VISUALIZER", rightX + 14, vizTop + 8, 280, 15, juce::Justification::left);

        juce::Rectangle<float> waveBox (vizRect.getX() + 12.0f, vizRect.getY() + 28.0f, vizRect.getWidth() - 24.0f, vizRect.getHeight() - 86.0f);
        g.setColour (juce::Colour (0xff0B0F17));
        g.fillRoundedRectangle (waveBox, 6.0f);
        g.setColour (juce::Colour (0xff1B2332));
        g.drawRoundedRectangle (waveBox, 6.0f, 1.0f);

        juce::Path vizPath;
        float midY = waveBox.getCentreY();
        float ampY = waveBox.getHeight() * 0.40f;
        float startX = waveBox.getX() + 8.0f;
        float stepX  = (waveBox.getWidth() - 16.0f) / static_cast<float> (HaloEngineAudioProcessor::scopeSize - 1);
        for (int i = 0; i < HaloEngineAudioProcessor::scopeSize; ++i)
        {
            float sample = audioProcessor.scopeSamples[static_cast<size_t> (i)].load (std::memory_order_relaxed);
            float px = startX + i * stepX;
            float py = midY - sample * ampY;
            if (i == 0) vizPath.startNewSubPath (px, py);
            else vizPath.lineTo (px, py);
        }
        g.setColour (juce::Colour (0xffA78BFA).withAlpha (0.28f));
        g.strokePath (vizPath, juce::PathStrokeType (3.5f));
        g.setColour (juce::Colour (0xff4FD1C5));
        g.strokePath (vizPath, juce::PathStrokeType (1.6f));

        const std::array<std::pair<juce::String, float>, 4> meters {{
            { "MORPH X", *audioProcessor.apvts.getRawParameterValue ("MORPH_X") },
            { "MORPH Y", *audioProcessor.apvts.getRawParameterValue ("MORPH_Y") },
            { "SHIMMER", *audioProcessor.apvts.getRawParameterValue ("SHIMMER_AMT") },
            { "REV MIX", *audioProcessor.apvts.getRawParameterValue ("AMBIENCE_MIX") }
        }};
        float barStartY = waveBox.getBottom() + 8.0f;
        float colW = (vizRect.getWidth() - 36.0f) / 4.0f;
        for (size_t m = 0; m < 4; ++m)
        {
            float bx = vizRect.getX() + 12.0f + static_cast<float> (m) * (colW + 4.0f);
            g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
            g.setColour (juce::Colour (0xff94A3B8));
            g.drawText (meters[m].first, static_cast<int> (bx), static_cast<int> (barStartY), static_cast<int> (colW), 12, juce::Justification::centred);

            g.setColour (juce::Colour (0xff171E2B));
            g.fillRoundedRectangle (bx, barStartY + 14.0f, colW, 7.0f, 3.0f);
            g.setColour (m % 2 == 0 ? juce::Colour (0xff4FD1C5) : juce::Colour (0xffA78BFA));
            g.fillRoundedRectangle (bx, barStartY + 14.0f, colW * juce::jlimit (0.0f, 1.0f, meters[m].second), 7.0f, 3.0f);

            g.setFont (juce::FontOptions (8.5f, juce::Font::plain));
            g.setColour (juce::Colour (0xffCBD5E1));
            g.drawText (juce::String (meters[m].second, 2), static_cast<int> (bx), static_cast<int> (barStartY + 23.0f), static_cast<int> (colW), 12, juce::Justification::centred);
        }
    }
    else
    {
        // ======================================================================
        // TAB 1: COMPACT SYNTH ENGINE VIEW
        // ======================================================================
        int cardTop = topOffset;
        int row1H = 156;
        int row2Top = cardTop + row1H + 8;
        int row2H = 118;
        int row3Top = row2Top + row2H + 8;
        int row3H = 106;

        // OSC A Card
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (16.0f, static_cast<float> (cardTop), 440.0f, static_cast<float> (row1H), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (16.0f, static_cast<float> (cardTop), 440.0f, static_cast<float> (row1H), 8.0f, 1.0f);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xff4FD1C5));
        g.drawText ("OSC A // WAVETABLE & WARP", 28, cardTop + 6, 240, 14, juce::Justification::left);

        // OSC B + Air Breath Card
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (464.0f, static_cast<float> (cardTop), 440.0f, static_cast<float> (row1H), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (464.0f, static_cast<float> (cardTop), 440.0f, static_cast<float> (row1H), 8.0f, 1.0f);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xffA78BFA));
        g.drawText ("OSC B // SHIMMER LAYER & AIR", 476, cardTop + 6, 250, 14, juce::Justification::left);

        // Row 2 Left: Filter + Saturation
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (16.0f, static_cast<float> (row2Top), 440.0f, static_cast<float> (row2H), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (16.0f, static_cast<float> (row2Top), 440.0f, static_cast<float> (row2H), 8.0f, 1.0f);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xff38BDF8));
        g.drawText ("ZDF ANALOG FILTER & SATURATION", 28, row2Top + 6, 260, 14, juce::Justification::left);

        // Row 2 Right: LFO 1 & LFO 2
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (464.0f, static_cast<float> (row2Top), 440.0f, static_cast<float> (row2H), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (464.0f, static_cast<float> (row2Top), 440.0f, static_cast<float> (row2H), 8.0f, 1.0f);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xffF59E0B));
        g.drawText ("MODULATION // LFO 1 (WT) & LFO 2 (CUTOFF)", 476, row2Top + 6, 300, 14, juce::Justification::left);

        // Row 3 Left: 6-Voice Harmonic Mixer
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (16.0f, static_cast<float> (row3Top), 286.0f, static_cast<float> (row3H), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (16.0f, static_cast<float> (row3Top), 286.0f, static_cast<float> (row3H), 8.0f, 1.0f);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xff4FD1C5));
        g.drawText ("HARMONIC VOICING MIXER", 26, row3Top + 5, 220, 13, juce::Justification::left);

        // Row 3 Middle: Unison, Glide & Envelope
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (310.0f, static_cast<float> (row3Top), 368.0f, static_cast<float> (row3H), 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (310.0f, static_cast<float> (row3Top), 368.0f, static_cast<float> (row3H), 8.0f, 1.0f);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xffA78BFA));
        g.drawText ("UNISON, GLIDE & ENVELOPE", 320, row3Top + 5, 240, 13, juce::Justification::left);

        // Row 3 Right: Master Oscilloscope
        juce::Rectangle<float> scopeRect (686.0f, static_cast<float> (row3Top), 218.0f, static_cast<float> (row3H));
        g.setColour (juce::Colour (0xff101622));
        g.fillRoundedRectangle (scopeRect, 8.0f);
        g.setColour (juce::Colour (0xff1E2636));
        g.drawRoundedRectangle (scopeRect, 8.0f, 1.0f);

        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xff4FD1C5));
        g.drawText ("OUTPUT SCOPE", 696, row3Top + 5, 140, 13, juce::Justification::left);

        juce::Path scopePath;
        float midY = scopeRect.getCentreY() + 6.0f;
        float ampY = scopeRect.getHeight() * 0.34f;
        float startX = scopeRect.getX() + 10.0f;
        float stepX  = (scopeRect.getWidth() - 20.0f) / static_cast<float> (HaloEngineAudioProcessor::scopeSize - 1);

        for (int i = 0; i < HaloEngineAudioProcessor::scopeSize; ++i)
        {
            float sample = audioProcessor.scopeSamples[static_cast<size_t> (i)].load (std::memory_order_relaxed);
            float px = startX + i * stepX;
            float py = midY - sample * ampY;
            if (i == 0) scopePath.startNewSubPath (px, py);
            else scopePath.lineTo (px, py);
        }

        g.setColour (juce::Colour (0xff4FD1C5).withAlpha (0.28f));
        g.strokePath (scopePath, juce::PathStrokeType (3.5f));
        g.setColour (juce::Colour (0xff4FD1C5));
        g.strokePath (scopePath, juce::PathStrokeType (1.6f));
    }
}

void PluginEditor::resized()
{
    // Top Header Controls
    stageTabButton.setBounds   (248, 11, 68, 28);
    synthTabButton.setBounds   (320, 11, 96, 28);

    prevPresetButton.setBounds (424, 11, 20, 28);
    presetSelector.setBounds   (446, 11, 178, 28);
    nextPresetButton.setBounds (626, 11, 20, 28);
    initPresetButton.setBounds (652, 11, 44, 28);
    savePresetButton.setBounds (700, 11, 48, 28);

    masterVolLabel.setBounds   (756, 3,  48, 11);
    masterVolSlider.setBounds  (762, 13, 36, 35);

    // Always-Visible Global Root Key + Octave Bar (y = 56..92)
    int kx = 92;
    for (int i = 0; i < 12; ++i)
    {
        globalKeyButtons[static_cast<size_t> (i)].setBounds (kx + i * 36, 61, 33, 26);
    }

    int ox = kx + 12 * 36 + 12;
    octaveButtons[0].setBounds (ox,       61, 44, 26);
    octaveButtons[1].setBounds (ox + 47,  61, 50, 26);
    octaveButtons[2].setBounds (ox + 100, 61, 74, 26);

    dronePowerButton.setBounds  (getWidth() - 178, 61, 82, 26);
    prayerMacroButton.setBounds (getWidth() - 90,  61, 68, 26);

    int topOffset = 100;

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h)
    {
        l.setBounds (x, y, w, 13);
        s.setBounds (x, y + 13, w, h);
    };

    // ==========================================================================
    // TAB 0: STAGE VIEW LAYOUT
    // ==========================================================================
    int setlistH = 44;
    int barY = getHeight() - setlistH - 10;
    int mainAreaBottom = barY - 8;

    int rightX = getWidth() - 356;
    morphPad.setBounds (16, topOffset + 20, rightX - 28, mainAreaBottom - (topOffset + 20));

    int kW = 76;
    int kH = 54;
    int r1Y = topOffset + 28;
    int r2Y = r1Y + kH + 24;

    placeKnob (droneLevelSlider, droneLevelLabel, rightX + 10,  r1Y, kW, kH);
    placeKnob (shimmerSlider,    shimmerLabel,    rightX + 91,  r1Y, kW, kH);
    placeKnob (decaySlider,      decayLabel,      rightX + 172, r1Y, kW, kH);
    placeKnob (mixSlider,        mixLabel,        rightX + 253, r1Y, kW, kH);

    placeKnob (spaceWarpSlider,  spaceWarpLabel,  rightX + 46,  r2Y, kW, kH);
    placeKnob (spaceModSlider,   spaceModLabel,   rightX + 132, r2Y, kW, kH);
    placeKnob (spaceDampSlider,  spaceDampLabel,  rightX + 218, r2Y, kW, kH);

    // ==========================================================================
    // TAB 1: COMPACT SYNTH ENGINE LAYOUT
    // ==========================================================================
    int cardTop = topOffset;
    int row1H = 156;
    int row2Top = cardTop + row1H + 8;
    int row2H = 118;
    int row3Top = row2Top + row2H + 8;
    int row3H = 106;

    // OSC A Card
    oscATableBox.setBounds    (28, cardTop + 24, 186, 22);
    oscAWarpModeBox.setBounds (28, cardTop + 50, 186, 22);
    oscAPreview.setBounds     (28, cardTop + 78, 186, 68);

    placeKnob (oscAPosSlider,   oscAPosLabel,   224, cardTop + 34, 72, 76);
    placeKnob (oscAWarpSlider,  oscAWarpLabel,  300, cardTop + 34, 72, 76);
    placeKnob (oscALevelSlider, oscALevelLabel, 376, cardTop + 34, 72, 76);

    // OSC B Card
    oscBTableBox.setBounds (476, cardTop + 24, 186, 22);
    oscBPreview.setBounds  (476, cardTop + 52, 186, 94);

    placeKnob (oscBPosSlider,   oscBPosLabel,   668, cardTop + 34, 56, 66);
    placeKnob (oscBOctSlider,   oscBOctLabel,   726, cardTop + 34, 56, 66);
    placeKnob (oscBLevelSlider, oscBLevelLabel, 784, cardTop + 34, 56, 66);
    placeKnob (airNoiseSlider,  airNoiseLabel,  842, cardTop + 34, 56, 66);

    // Row 2 Left: Filter + Saturation
    filterModeBox.setBounds (28, row2Top + 26, 154, 24);
    placeKnob (filterResSlider, filterResLabel, 194, row2Top + 22, 82, 72);
    placeKnob (filterEnvSlider, filterEnvLabel, 280, row2Top + 22, 82, 72);
    placeKnob (driveSlider,     driveLabel,     366, row2Top + 22, 82, 72);

    // Row 2 Right: LFO 1 & LFO 2
    lfo1ShapeBox.setBounds (476, row2Top + 26, 102, 24);
    placeKnob (lfo1RateSlider, lfo1RateLabel, 582, row2Top + 22, 52, 66);
    placeKnob (lfo1WtSlider,   lfo1WtLabel,   635, row2Top + 22, 52, 66);

    lfo2ShapeBox.setBounds (694, row2Top + 26, 102, 24);
    placeKnob (lfo2RateSlider, lfo2RateLabel, 800, row2Top + 22, 52, 66);
    placeKnob (lfo2CutSlider,  lfo2CutLabel,  853, row2Top + 22, 52, 66);

    // Row 3 Left: 6-Voice Harmonic Mixer Faders
    for (size_t i = 0; i < 6; ++i)
    {
        int fx = 24 + static_cast<int> (i) * 45;
        voiceLabels[i].setBounds (fx, row3Top + 20, 40, 12);
        voiceFaders[i].setBounds (fx + 6, row3Top + 33, 28, row3H - 38);
    }

    // Row 3 Middle: Unison, Glide & Envelope
    int gStartX = 316;
    int gW = 70;
    placeKnob (detuneSlider,  detuneLabel,  gStartX + gW * 0, row3Top + 22, gW, 64);
    placeKnob (widthSlider,   widthLabel,   gStartX + gW * 1, row3Top + 22, gW, 64);
    placeKnob (glideSlider,   glideLabel,   gStartX + gW * 2, row3Top + 22, gW, 64);
    placeKnob (attackSlider,  attackLabel,  gStartX + gW * 3, row3Top + 22, gW, 64);
    placeKnob (releaseSlider, releaseLabel, gStartX + gW * 4, row3Top + 22, gW, 64);

    // Compact Keyboard along bottom
    int kbY = row3Top + row3H + 8;
    midiKeyboard.setBounds (16, kbY, getWidth() - 32, getHeight() - kbY - 8);
}
