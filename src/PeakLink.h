/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PIPAPO) */
#pragma once
/* PEAK LINK: PIPAPO's knobs turn a real Novation Peak's (or one part of a Summit, the same engine) over MIDI.
 *
 * The Peak takes its sound's parameters as MIDI CCs (some as a pair for 0..255: the first CC the value's top seven
 * bits, the second its lowest bit as 64) and NRPNs (CC 99 / 98 the number, CC 6 the value). Which is which comes from
 * the Peak's user guide (MIDI parameters list); the values are the ones its patch dumps hold, so PIPAPO's are turned
 * back the way dsp/PeakSysex.h reads them in.
 *
 * PEAK LINK opens a MIDI output itself (a plugin's host decides where its own MIDI goes, and a VST3 passes none on).
 * FOLLOW on: the whole sound once, then whatever changes, 30 times a second at most. On a Summit, the channel is the
 * one the part listens on (a Single Patch: the Global channel). */
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>
#include "PeakMidiMap.h"

namespace pk
{
class PeakLink : private juce::Timer
{
public:
    using Entry = PeakMidiMap::Entry;
    /* value: PIPAPO's parameter p now (the processor's) */
    explicit PeakLink(std::function<int(int)> value) : get(std::move(value))
    {
        auto &s = settings();
        channel = juce::jlimit(1, 16, s.getIntValue("channel", 1));
        portName = s.getValue("port");
    }
    ~PeakLink() override { stopTimer(); }

    static juce::StringArray ports()
    {
        juce::StringArray n;
        for (auto &d : juce::MidiOutput::getAvailableDevices())
            n.add(d.name);
        return n;
    }
    /* false: error says why */
    bool connect(const juce::String &name, juce::String &error)
    {
        out.reset();
        for (auto &d : juce::MidiOutput::getAvailableDevices())
            if (d.name == name)
                out = juce::MidiOutput::openDevice(d.identifier);
        if (out == nullptr) {
            error = "Could not open \"" + name + "\". On Windows only one program can use a MIDI port: close the others "
                    "that use it (the DAW's own MIDI output to it, another plugin), then try again.";
            return false;
        }
        portName = name;
        settings().setValue("port", name);
        return true;
    }
    void disconnect() { setFollow(false); out.reset(); }
    bool connected() const { return out != nullptr; }
    void setChannel(int c) { channel = juce::jlimit(1, 16, c); settings().setValue("channel", channel); sent.clear(); }
    int getChannel() const { return channel; }
    juce::String port() const { return portName; }

    void setFollow(bool on)
    {
        follow = on && out != nullptr;
        sent.clear();                             /* (on: the whole sound first) */
        if (follow)
            startTimerHz(30);
        else
            stopTimer();
    }
    bool following() const { return follow; }
    void sendAll() { sent.clear(); timerCallback(); }

    const std::vector<Entry> &table() const { return map.entries; }
    /* the small window: port, channel, CONNECT, FOLLOW, SEND ALL */
    std::unique_ptr<juce::Component> makePanel();

private:
    void timerCallback() override
    {
        if (out == nullptr)
            return;
        if (sent.size() != map.entries.size())
            sent.assign(map.entries.size(), -1);
        for (size_t i = 0; i < map.entries.size(); i++) {
            const Entry &e = map.entries[i];
            const int v = PeakMidiMap::encode(e.xf, get(e.prm));
            if (v == sent[i])
                continue;
            sent[i] = v;
            auto m = PeakMidiMap::message(e, v, channel);
            for (size_t k = 0; k + 2 < m.size(); k += 3)
                out->sendMessageNow(juce::MidiMessage(m[k], m[k + 1], m[k + 2]));
        }
        if (!follow)
            stopTimer();
    }

    static juce::PropertiesFile &settings()
    {
        static std::unique_ptr<juce::PropertiesFile> p = [] {
            juce::PropertiesFile::Options o;
            o.applicationName = "PIPAPO PEAK LINK";
            o.filenameSuffix = ".settings";
            o.folderName = "PIPAPO";
            o.osxLibrarySubFolder = "Application Support";
            return std::make_unique<juce::PropertiesFile>(o);
        }();
        return *p;
    }

    std::function<int(int)> get;
    PeakMidiMap map;
    std::vector<int> sent;
    std::unique_ptr<juce::MidiOutput> out;
    juce::String portName;
    int channel = 1;
    bool follow = false;
};

/* the window: a row of controls, opened from the patch menu */
inline std::unique_ptr<juce::Component> PeakLink::makePanel()
{
    struct P : public juce::Component
    {
        PeakLink &l;
        juce::ComboBox port, chan;
        juce::TextButton conn{"CONNECT"}, all{"SEND ALL"};
        juce::ToggleButton fol{"FOLLOW"};
        juce::Label info;
        explicit P(PeakLink &link) : l(link)
        {
            auto names = PeakLink::ports();
            port.addItemList(names, 1);
            port.setText(l.port(), juce::dontSendNotification);
            port.setTextWhenNothingSelected("MIDI output to the Peak / Summit");
            for (int c = 1; c <= 16; c++)
                chan.addItem("Channel " + juce::String(c), c);
            chan.setSelectedId(l.getChannel(), juce::dontSendNotification);
            chan.onChange = [this] { l.setChannel(chan.getSelectedId()); };
            conn.onClick = [this] {
                juce::String err;
                if (l.connected()) {
                    l.disconnect();
                    say("Not connected.");
                } else if (l.connect(port.getText(), err))
                    say("Connected to " + l.port() + ". On a Summit: a Single Patch, its Global MIDI channel.");
                else
                    say(err);
                refresh();
            };
            fol.onClick = [this] {
                l.setFollow(fol.getToggleState());
                say(l.following() ? "FOLLOW: the whole sound is sent, then every knob you turn." : "FOLLOW off.");
                refresh();
            };
            all.onClick = [this] {
                l.sendAll();
                say("The whole sound sent.");
            };
            for (juce::Component *c : std::initializer_list<juce::Component *>{&port, &chan, &conn, &fol, &all, &info})
                addAndMakeVisible(c);
            info.setJustificationType(juce::Justification::topLeft);
            info.setFont(juce::FontOptions(13.0f));
            say(names.isEmpty() ? juce::String("No MIDI output found: connect the Peak / Summit by USB or a MIDI interface.")
                                : juce::String("PIPAPO's knobs turn your Peak's (or a Summit part's)."));
            refresh();
            setSize(420, 150);
        }
        void say(const juce::String &s) { info.setText(s, juce::dontSendNotification); }
        void refresh()
        {
            conn.setButtonText(l.connected() ? "DISCONNECT" : "CONNECT");
            fol.setEnabled(l.connected());
            all.setEnabled(l.connected());
            fol.setToggleState(l.following(), juce::dontSendNotification);
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced(10);
            auto row = r.removeFromTop(26);
            port.setBounds(row.removeFromLeft(250));
            row.removeFromLeft(8);
            chan.setBounds(row);
            r.removeFromTop(8);
            row = r.removeFromTop(26);
            conn.setBounds(row.removeFromLeft(120));
            row.removeFromLeft(8);
            fol.setBounds(row.removeFromLeft(100));
            row.removeFromLeft(8);
            all.setBounds(row.removeFromLeft(100));
            r.removeFromTop(8);
            info.setBounds(r);
        }
    };
    return std::make_unique<P>(*this);
}
} // namespace pk
