#include "PluginEditor.h"
#include <gui/CustomLookAndFeel.h>

DelayAudioProcessorEditor::DelayAudioProcessorEditor(DelayAudioProcessor& p)
    : AudioProcessorEditor(p), audioProcessor(p), controlPanelConfig([] {
          jnsc::juce_interface::ControlPanelConfig c;
          c.version = JucePlugin_VersionString;
          c.columns = 3;           // Number of columns in the control panel
          c.showValueBoxes = true; // Show value boxes for sliders
          c.title = "J O N S S O N I C";   // Plugin title
          c.subtitle = "101-DELAY";    // Plugin subtitle
          c.gradientBaseColour = juce::Colour(0xff2a395b).brighter(0.1f);

          // Optionally set other config fields here
          return c;
      }()),
      controlPanel(audioProcessor.getAPVTS(), controlPanelConfig) {
    customLookAndFeel = std::make_unique<DelayLookAndFeel>(&controlPanelConfig);
    setLookAndFeel(customLookAndFeel.get());
    addAndMakeVisible(controlPanel); // Add and make the control panel visible in the editor
    setSize(400, 350);               // Set the size of the editor window in pixels
}

DelayAudioProcessorEditor::~DelayAudioProcessorEditor() {
    setLookAndFeel(nullptr); // Reset the look and feel to default
    customLookAndFeel.reset();
}

//==============================================================================
void DelayAudioProcessorEditor::paint(juce::Graphics& g) {
    if (auto* laf = dynamic_cast<jnsc::juce_interface::CustomLookAndFeel*>(&getLookAndFeel()))
        laf->drawCachedMainBackground(g);
    else
        g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void DelayAudioProcessorEditor::resized() {
    controlPanel.setBounds(getLocalBounds()); // Make the control panel fill the entire editor area
    if (auto* laf = dynamic_cast<jnsc::juce_interface::CustomLookAndFeel*>(&getLookAndFeel()))
        laf->generateMainBackground(getWidth(), getHeight());
}
