#include <juce_audio_utils/juce_audio_utils.h>
using namespace juce;

struct Proc : AudioProcessor {
    ChildProcess job; File outDir;
    Proc() : AudioProcessor (BusesProperties().withOutput ("Out", AudioChannelSet::stereo(), true)) {}
    const String getName() const override { return "XXXX"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (AudioBuffer<float>& b, MidiBuffer&) override { b.clear(); }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const String getProgramName (int) override { return {}; }
    void changeProgramName (int, const String&) override {}
    void getStateInformation (MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

struct Editor : AudioProcessorEditor, FileDragAndDropTarget, ListBoxModel, Timer {
    Proc& p; ListBox list { "", this }; Array<File> files; String status = "Drop an mp3 here"; bool dragged = false;

    Editor (Proc& pr) : AudioProcessorEditor (pr), p (pr) {
        addAndMakeVisible (list);
        list.addMouseListener (this, true);
        setSize (420, 520);
        startTimer (500);
    }
    void paint (Graphics& g) override {
        g.fillAll (Colour (0xff101014));
        g.setColour (Colours::white);
        g.drawFittedText (status, 0, 0, getWidth(), 80, Justification::centred, 2);
    }
    void resized() override { list.setBounds (getLocalBounds().withTrimmedTop (80)); }
    bool isInterestedInFileDrag (const StringArray& f) override { return File (f[0]).hasFileExtension ("mp3;wav"); }
    void filesDropped (const StringArray& f, int, int) override {
        if (p.job.isRunning()) return;
        File in (f[0]), home = File::getSpecialLocation (File::userHomeDirectory);
        p.outDir = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("XXXX").getChildFile (in.getFileNameWithoutExtension());
        p.outDir.getChildFile ("done.txt").deleteFile();
        files.clear(); list.updateContent();
        StringArray args;
        args.add (home.getChildFile ("XXXX/venv/Scripts/python.exe").getFullPathName());
        args.add (home.getChildFile ("XXXX/xxxx.py").getFullPathName());
        args.add (in.getFullPathName());
        args.add (p.outDir.getFullPathName());
        p.job.start (args, 0);
    }
    void timerCallback() override {
        auto done = p.outDir.getChildFile ("done.txt");
        if (p.job.isRunning()) status = "Splitting... wait a few minutes";
        else if (done.existsAsFile()) {
            status = "Done, " + done.loadFileAsString() + ". Drag files to Channel Rack";
            if (files.isEmpty()) { files = p.outDir.findChildFiles (File::findFiles, false, "*.wav;*.mid"); list.updateContent(); }
        }
        else if (p.outDir != File()) status = "Error. Check log.txt in Music/XXXX, or run install.bat";
        repaint();
    }
    int getNumRows() override { return files.size(); }
    void paintListBoxItem (int row, Graphics& g, int w, int h, bool selected) override {
        if (selected) g.fillAll (Colour (0xff3a6df0));
        g.setColour (selected ? Colours::white : Colours::black);
        if (isPositiveAndBelow (row, files.size())) g.drawText (files[row].getFileName(), 12, 0, w, h, Justification::centredLeft);
    }
    void mouseDown (const MouseEvent&) override { dragged = false; }
    void mouseDrag (const MouseEvent& e) override {
        int r = list.getSelectedRow();
        if (dragged || e.getDistanceFromDragStart() < 8 || ! isPositiveAndBelow (r, files.size())) return;
        dragged = true;
        DragAndDropContainer::performExternalDragDropOfFiles (StringArray (files[r].getFullPathName()), false, this);
    }
};

AudioProcessorEditor* Proc::createEditor() { return new Editor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
