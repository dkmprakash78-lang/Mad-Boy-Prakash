#include "PluginProcessor.h"
#include "PluginEditor.h"

MadBoyPrakashAudioProcessor::MadBoyPrakashAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
#endif
{
}

const juce::String MadBoyPrakashAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MadBoyPrakashAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool MadBoyPrakashAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool MadBoyPrakashAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double MadBoyPrakashAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MadBoyPrakashAudioProcessor::getNumPrograms()
{
    return 1;
}

int MadBoyPrakashAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MadBoyPrakashAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String MadBoyPrakashAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void MadBoyPrakashAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void MadBoyPrakashAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    masterMonitor.prepare(sampleRate, 128.0);
    studioBus.prepare(sampleRate, samplesPerBlock);
    padDeck.prepare(sampleRate, samplesPerBlock, studioBus);
    padDeck.buildSingleSetArrangement(128.0, 4);
    trackGrid.resetTracks();
}

void MadBoyPrakashAudioProcessor::releaseResources()
{
    studioBus.reset();
    padDeck.resetPlayback();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MadBoyPrakashAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}
#endif

void MadBoyPrakashAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                               juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    double hostBpm = masterMonitor.getBpm();
    bool hostPlaying = masterMonitor.isMasterPlaying();

    if (auto* playHead = getPlayHead())
    {
        if (const auto posInfo = playHead->getPosition())
        {
            if (posInfo->getBpm().hasValue())
                hostBpm = *posInfo->getBpm();
            hostPlaying = posInfo->getIsPlaying();
        }
    }

    masterMonitor.syncWithHost(hostPlaying, hostBpm);
    const auto snap = masterMonitor.getSnapshot();
    const bool transportActive = snap.isPlaying || snap.isPushListening;

    trackGrid.collectMidiForBlock(midiMessages, numSamples, snap.bpm, snap.sampleRate, transportActive);
    padDeck.processAudioBlock(buffer, numSamples, snap.bpm, transportActive);
    masterMonitor.measureAudioBlock(buffer);
}

bool MadBoyPrakashAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* MadBoyPrakashAudioProcessor::createEditor()
{
    return new MadBoyPrakashAudioProcessorEditor(*this);
}

void MadBoyPrakashAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("MadBoyPrakashState");
    state.setProperty("bpm", masterMonitor.getBpm(), nullptr);
    state.setProperty("followHost", masterMonitor.isFollowingHostTransport(), nullptr);

    juce::MemoryOutputStream stream(destData, true);
    state.writeToStream(stream);
}

void MadBoyPrakashAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    const auto tree = juce::ValueTree::readFromData(data, static_cast<size_t>(sizeInBytes));
    if (tree.isValid() && tree.hasType("MadBoyPrakashState"))
    {
        masterMonitor.setBpm(static_cast<double>(tree.getProperty("bpm", 128.0)));
        masterMonitor.setFollowHostTransport(static_cast<bool>(tree.getProperty("followHost", true)));
    }
}

void MadBoyPrakashAudioProcessor::exportSingleSet(bool exportWav)
{
    const double bpm = masterMonitor.getBpm();
    const auto desktop = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);

    if (exportWav)
    {
        const auto wavFile = desktop.getChildFile("Mad-Boy-Prakash_SingleSet.wav");
        padDeck.exportSingleSetWav(wavFile, bpm, 4);
    }
    else
    {
        const auto midFile = desktop.getChildFile("Mad-Boy-Prakash_SingleSet.mid");
        padDeck.exportSingleSetMidi(midFile, bpm, 4);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MadBoyPrakashAudioProcessor();
}
