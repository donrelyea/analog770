#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <iostream>

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage: Analog770Shot output.png [preset index] [--keys]\n";
        return 1;
    }

    juce::ScopedJuceInitialiser_GUI gui;
    an77::Processor processor;
    bool keys = false;
    int preset = 0;
    for (int i = 2; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        if (arg == "--keys")
            keys = true;
        else
            preset = arg.getIntValue();
    }
    if (keys)
        processor.showKeyboard.store (true);
    processor.setCurrentProgram (juce::jlimit (0, an77::presetCount - 1, preset));

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setSize (editor->getWidth() * 2, editor->getHeight() * 2);

    juce::Image image (juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true);
    juce::Graphics graphics (image);
    editor->paintEntireComponent (graphics, true);

    juce::File out (argv[1]);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    if (! stream.openedOk())
    {
        std::cerr << "could not write " << argv[1] << "\n";
        return 1;
    }
    juce::PNGImageFormat png;
    if (! png.writeImageToStream (image, stream))
    {
        std::cerr << "png encode failed\n";
        return 1;
    }
    std::cout << "wrote " << out.getFullPathName() << "\n";
    return 0;
}
