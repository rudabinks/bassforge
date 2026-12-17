// Offline renderer: plays a short riff through every factory preset and writes WAV files.
// Dev tool only (cmake -DBF_BUILD_RENDER=ON).
#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    const double sr = 48000.0;
    const int block = 256;
    const double bpm = 140.0;
    const double beatSec = 60.0 / bpm;

    // Riff: (beat, note, length beats)
    struct N { double beat; int note; double len; };
    const std::vector<N> riff { { 0, 29, 1.5 }, { 1.5, 29, 0.5 }, { 2, 32, 1 }, { 3, 27, 1 },
                                { 4, 29, 0.75 }, { 4.75, 41, 0.25 }, { 5, 29, 1 }, { 6, 34, 1.0 }, { 7, 31, 1 } };
    const double totalBeats = 8.5;

    BassForgeProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);

    int failures = 0;
    for (int p = 0; p < proc.getNumPrograms(); ++p)
    {
        proc.setCurrentProgram (p);
        if (argc > 2 && juce::String (argv[2]) == "random" && p > 0) proc.randomize();
        proc.prepareToPlay (sr, block);

        const int total = (int) (totalBeats * beatSec * sr);
        juce::AudioBuffer<float> out (2, total);
        out.clear();
        double peak = 0, sumSq = 0; bool bad = false;

        for (int pos = 0; pos < total; pos += block)
        {
            const int n = std::min (block, total - pos);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            for (auto& e : riff)
            {
                const int on = (int) (e.beat * beatSec * sr), off = (int) ((e.beat + e.len) * beatSec * sr) - 1;
                if (on >= pos && on < pos + n) midi.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) 110), on - pos);
                if (off >= pos && off < pos + n) midi.addEvent (juce::MidiMessage::noteOff (1, e.note), off - pos);
            }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
            {
                out.copyFrom (c, pos, buf, c, 0, n);
                for (int i = 0; i < n; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) bad = true;
                    peak = std::max (peak, (double) std::abs (v));
                    sumSq += v * v;
                }
            }
        }
        const double rmsDb = juce::Decibels::gainToDecibels (std::sqrt (sumSq / (2.0 * total)), -120.0);
        const auto name = proc.getProgramName (p);
        std::cout << juce::String (p).paddedLeft ('0', 2) << " " << name.paddedRight (' ', 22)
                  << " peak " << juce::String (juce::Decibels::gainToDecibels (peak, -120.0), 1) << " dB"
                  << "  rms " << juce::String (rmsDb, 1) << " dB" << (bad ? "  NaN!" : "") << std::endl;
        if (bad || peak < 0.01 || peak > 1.01) ++failures;

        auto file = outDir.getChildFile (juce::String (p).paddedLeft ('0', 2) + " " + name + ".wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), sr, 2, 24, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (out, 0, total);
    }
    std::cout << (failures ? "FAILURES: " + juce::String (failures) : juce::String ("ALL OK")) << std::endl;
    return failures;
}
