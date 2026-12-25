// Draws the panel to PNG and checks the plugin itself: state, presets, latency, bypass, mono, bounces.   PluginTest <folder>
#include "PluginEditor.h"
#include <cstdio>
#include <random>
#include <thread>

static int fails = 0;
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", juce::String (m).toRawUTF8()); ++fails; } } while (0)

static float value (BricklayerProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
static void set (BricklayerProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

// a loud beat and a chord; returns the highest sample that came out
static float feed (BricklayerProcessor& p, int channels, double fs, double seconds, float level)
{
    juce::MidiBuffer midi; juce::AudioBuffer<float> b (channels, 512); float peak = 0; std::mt19937 rng (3); std::normal_distribution<double> nd;
    for (int k = 0; k < (int) (seconds * fs / 512); ++k)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = (k * 512 + i) / fs, beat = std::fmod (t, 0.5), hat = std::fmod (t, 0.25), w = juce::MathConstants<double>::twoPi;
            const double v = 0.75 * std::exp (-beat * 14) * std::sin (w * (50 * t + 4 * (1 - std::exp (-beat * 30)))) + 0.07 * std::exp (-hat * 50) * nd (rng)
                           + 0.13 * (0.7 + 0.3 * std::sin (w * 0.4 * t)) * (std::sin (w * 196 * t) + std::sin (w * 247 * t) + std::sin (w * 294 * t));
            for (int c = 0; c < channels; ++c) b.setSample (c, i, level * (float) v);
        }
        p.processBlock (b, midi);
        peak = std::max (peak, b.getMagnitude (0, 512));
    }
    CHECK (std::isfinite (peak), "finite");
    return peak;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "panels"); dir.createDirectory();

    {   // state goes from one to another, except the listening aid
        BricklayerProcessor a; set (a, "character", 2); set (a, "input", 9); set (a, "ceiling", -0.3f); set (a, "release", 333); set (a, "rest", 1);
        juce::MemoryBlock s; a.getStateInformation (s); BricklayerProcessor b; b.setStateInformation (s.getData(), (int) s.getSize());
        CHECK (value (b, "character") == 2 && std::abs (value (b, "input") - 9) < 0.01f && std::abs (value (b, "ceiling") + 0.3f) < 0.01f && std::abs (value (b, "release") - 333) < 1.1f, "state survives");
        CHECK (value (b, "rest") == 0, "a session never opens on Hear the Rest");
    }
    {   // every preset holds its ceiling, in stereo, mono, and mono into stereo
        BricklayerProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        CHECK (p.getLatencySamples() > 0 && p.getLatencySamples() < 480, "latency is reported");
        for (int i = 0; i < p.getNumPresets(); ++i)
        {
            p.applyPreset (i); feed (p, 2, 48000, 0.2, 1); const float peak = feed (p, 2, 48000, 2, 1.6f);
            std::printf ("%-24s out %6.2f dBFS, ceiling %5.1f\n", p.getPresetName (i).toRawUTF8(), juce::Decibels::gainToDecibels (peak), value (p, "ceiling"));
            CHECK (juce::Decibels::gainToDecibels (peak) <= value (p, "ceiling") + 1e-4f, "ceiling of " + p.getPresetName (i));
        }
        BricklayerProcessor m; m.setPlayConfigDetails (1, 1, 44100, 512); m.prepareToPlay (44100, 512); CHECK (feed (m, 1, 44100, 1, 4) <= 0.8913f, "mono");
        juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::mono()); l.outputBuses.add (juce::AudioChannelSet::stereo());
        BricklayerProcessor w; CHECK (w.setBusesLayout (l), "mono into stereo"); w.prepareToPlay (96000, 512); CHECK (feed (w, 2, 96000, 1, 4) <= 0.8913f, "mono into stereo holds");
    }
    {   // the audio settings change while a block is still running, as some hosts do
        BricklayerProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        std::atomic<bool> stop { false };
        std::thread audio ([&] { juce::MidiBuffer midi; juce::AudioBuffer<float> b (2, 64); while (! stop) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 64; ++i) b.setSample (c, i, 0.9f); p.processBlock (b, midi); } });
        for (int i = 0; i < 400; ++i) p.prepareToPlay (i % 2 == 0 ? 44100 : 96000, 64 << (i % 5));
        stop = true; audio.join();
        p.prepareToPlay (48000, 512); CHECK (feed (p, 2, 48000, 1, 4) <= 0.8913f, "still holds after the settings changed under it");
    }
    {   // the host's bypass keeps the delay
        BricklayerProcessor p; p.setPlayConfigDetails (2, 2, 48000, 4096); set (p, "active", 0); p.prepareToPlay (48000, 4096);
        juce::AudioBuffer<float> b (2, 4096); b.clear(); b.setSample (0, 10, 1.5f); juce::MidiBuffer midi; p.processBlockBypassed (b, midi);
        CHECK (std::abs (b.getSample (0, 10 + p.getLatencySamples()) - 1.5f) < 1e-6f, "bypass is a pure delay");
    }
    {   // Hear the Rest is not written into a bounce
        BricklayerProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); set (p, "rest", 1); p.setNonRealtime (true); p.prepareToPlay (48000, 512);
        CHECK (feed (p, 2, 48000, 1, 0.5f) > 0.3f, "a bounce holds the music");
        p.setNonRealtime (false); p.prepareToPlay (48000, 512); CHECK (feed (p, 2, 48000, 1, 0.3f) < 0.001f, "while playing, only the rest");
    }
    {   // the panel: working, running hot, and small
        BricklayerProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto shot = [&] (const char* name, float scale)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (500);
            auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f);
            juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, scale), o);
        };
        set (p, "input", 4); feed (p, 2, 48000, 8, 1); shot ("working", 1.6f);
        CHECK (p.foremanState.load() == wall::Foreman::working, "the foreman is content at 4 dB");
        set (p, "input", 18); set (p, "character", 2); set (p, "ceiling", -0.3f); feed (p, 2, 48000, 8, 1); shot ("hot", 1.6f);
        CHECK (p.foremanState.load() == wall::Foreman::hot, "and complains at 18 dB");
        {   // what one redraw of the moving part costs, at normal size and at 150 percent
            for (float scale : { 1.0f, 1.5f })
            {
                const juce::Rectangle<int> wallArea (212, 148, 476, 272);
                ed->createComponentSnapshot (wallArea, true, scale);
                const double t = juce::Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 100; ++i) ed->createComponentSnapshot (wallArea, true, scale);
                std::printf ("redrawing the wall at %.1fx: %.2f ms\n", scale, (juce::Time::getMillisecondCounterHiRes() - t) / 100.0);
            }
        }
        ed->setSize (600, 373); set (p, "character", 1); shot ("small", 1.0f);
    }
    std::printf (fails ? "%d FAILURES\n" : "All plugin tests passed\n", fails);
    return fails ? 1 : 0;
}
