#pragma once
#include <JuceHeader.h>
#include "Cabinet.h"
#include "Library.h"
#include "Live.h"

namespace nam { class DSP; }

// Everything a project file or DAW session stores, apart from host parameters.
struct IrSlot { juce::String name; juce::MemoryBlock wav; bool on = false, invert = false; float level = 0, pan = 0, delayMs = 0, lowCut = 20, highCut = 20000; };
// slot: the block's permanent home in the audio engine and its on/off host parameter; it never changes when the chain is reordered.
// guide: name of the circuit being built step by step; pending: it is not finished, so the signal passes it by.
struct Block { gcl::Circuit circuit; bool on = true; int slot = -1; juce::String guide = {}; bool pending = false; int finish = -1; };        // finish: colour in the gear view, -1 = automatic
constexpr int kNamItem = 100, kCabItem = 101;      // chain entries that are not circuits
struct Rig {
    std::vector<Block> blocks;
    gcl::CabSettings cab; bool cabOn = true; float coneDrive = 0.5f;
    IrSlot ir[2];
    juce::String namName; juce::MemoryBlock namFile; bool namOn = false; float namIn = 0, namOut = 0;
    // `blocks` is always in playing order. The capture and the cabinet can stand anywhere between them.
    int namAt = 99, cabAt = 99; bool cabFirst = false; float trim = 0;       // trim: preset level match in dB. number of circuits in front of each; 99 = after them all
    std::vector<int> chain() const;                          // block indices, kNamItem and kCabItem, in playing order
    void setChain(const std::vector<int>&);
    int insert(Block, int chainPosition);                    // returns the new block's index
    void remove(int block);
    void place(const std::vector<int>& order);
    juce::ValueTree toTree() const;
    static bool fromTree(const juce::ValueTree&, Rig&);
};
constexpr int kMaxBlocks = 10, kKnobs = 64, kMaxNets = 512;

class Processor : public juce::AudioProcessor, private juce::Thread, private juce::AsyncUpdater {
public:
    Processor();
    ~Processor() override;

    // ---- editing, message thread ----
    const Rig& rig() const { return model; }
    void edit(const std::function<void(Rig&)>&, bool undoable = true, const juce::String& mergeKey = {});
    bool undo(); bool redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    void loadCircuit(int block, gcl::Circuit);              // block == size() appends
    int addCircuit(gcl::Circuit, const std::string& category, const juce::String& guide = {});   // puts it where a player would; returns its index
    void moveItem(int fromChainPos, int toChainPos);
    juce::RangedAudioParameter* onParam(int block) const;
    juce::String loadNam(const juce::File&);                // returns an error message, or empty
    juce::String loadIr(int slot, const juce::File&);
    juce::RangedAudioParameter* knobFor(const gcl::Component&) const;
    void setKnob(int block, int uid, double pos);           // moves a pot, through the host parameter
    void applyRig(Rig, const std::vector<bool>& on, float gateDb);      // presets: one undo step; files already loaded stay available
    void newRig(); bool hasLastSession() const { return ! lastSession.isEmpty(); } bool continueLast();      // the standalone app opens on a fresh page and keeps the previous session on offer
    bool pretendStandalone = false; void markOpened() { opened = true; }
    std::atomic<bool> tunerMute { false }; static constexpr int kTune = 1 << 16; std::vector<std::atomic<float>> tuneIn = std::vector<std::atomic<float>>(kTune); std::atomic<long long> tunePos { 0 };      // the raw input, ahead of level and gate
    juce::ValueTree saveState(); bool loadState(const juce::ValueTree&);

    // ---- results for the display ----
    struct BlockStatus { juce::String error; juce::StringArray warnings; std::vector<gcl::DeviceReading> bias; gcl::Nets nets; int ports = 0; };
    BlockStatus status(int block) const;
    struct Analysis { int block = -1; std::vector<float> hz, db, phase; gcl::Harmonics harm; double zin = 0, zout = 0; juce::uint32 stamp = 0; };
    std::shared_ptr<const Analysis> analysis() const;
    void requestAnalysis(int block, double hz, double volts);
    const std::atomic<float>* netVolts(int block) const { return volts[(size_t) slotOf(block)].data(); }
    int slotOf(int block) const { return block >= 0 && block < (int) model.blocks.size() ? juce::jlimit(0, kMaxBlocks - 1, model.blocks[(size_t) block].slot) : 0; }
    std::atomic<float> inPeak { 0 }, outPeak { 0 }, cpu { 0 }; std::atomic<int> buildCount { 0 }; std::atomic<bool> building { false };
    static constexpr int kScope = 1 << 15; std::vector<std::atomic<float>> scopeIn = std::vector<std::atomic<float>>(kScope), scopeOut = std::vector<std::atomic<float>>(kScope); std::atomic<int> scopePos { 0 };
    juce::AudioProcessorValueTreeState params;
    bool liteGraphics = false; int uiW = 1280, uiH = 820;
    long unsolved() const;
    void waitForBuilds();                                    // tests and offline rendering

    // ---- AudioProcessor ----
    void prepareToPlay(double, int) override; void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Circuit"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; } void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;

private:
    struct NamSlot; struct Tone;
    void run() override; void handleAsyncUpdate() override { reportLatency(); } void reportLatency();
    void assignKnobs(Rig&, bool pushValues); void assignSlots(Rig&); void commit();
    void rebuild(); void analyse();
    double knobValue(const gcl::Component&) const;
    void refreshImpulses(const Rig&, double rate);
    void cabinetStage(int n, double sr);
    void processChunk(juce::AudioBuffer<float>&, int start, int n);

    bool opened = false; juce::MemoryBlock lastSession; std::atomic<float> trimG { 1 }; Rig model; std::vector<juce::String> undoStack, redoStack; juce::String lastMerge; juce::uint32 lastEditMs = 0;
    juce::String circuitsText() const; void restoreText(const juce::String&);

    mutable juce::CriticalSection lock;                      // never taken by the audio thread
    Rig shared; int sharedVersion = 0;                       // copy the builder works from
    std::array<BlockStatus, kMaxBlocks> stat; std::shared_ptr<const Analysis> latest; int wantBlock = 0; double wantHz = 220, wantVolts = 0.1; std::atomic<int> analysisWanted { 1 }, analysisDone { 0 };

    std::array<gcl::LiveCircuit, kMaxBlocks> live; std::array<std::atomic<bool>, kMaxBlocks> active {}; std::array<std::atomic<float>, kMaxBlocks> refVolts {}; std::array<std::vector<std::atomic<float>>, kMaxBlocks> volts;
    struct Built { std::string text; std::vector<double> knobs; double rate = 0; }; std::array<Built, kMaxBlocks> built;
    std::atomic<double> hostRate { 0 }; std::atomic<int> wantOs { 1 }, namLatency { 0 }; int namLatencyBuilt = 0;
    std::array<std::array<gcl::Oversampler, 4>, 3> over; std::atomic<int> segments { 1 };    /* the capture and cabinet can split the circuits into three runs */ std::vector<double> mono; int osNow = -1;
    std::array<std::atomic<float>*, kMaxBlocks> blockOn {}; std::atomic<float>*pIn = nullptr, *pOut = nullptr, *pGate = nullptr, *pOs = nullptr; std::array<juce::RangedAudioParameter*, kKnobs> knob {};
    std::array<float, kMaxBlocks> mixOn {}; std::array<double, kMaxBlocks> preGain {}; std::array<double, 3> endGain { 1, 1, 1 };
    std::array<std::atomic<bool>, kMaxBlocks> lowVolt {}, speakerLevel {}; std::atomic<juce::uint64> order { ~0ull }, orderUsed { ~0ull }; double chainGain = 1;   /* order: 4 bits per entry */ double gateEnv = 0, gateGain = 1, gIn = 1, gOut = 1;

    std::atomic<NamSlot*> namPending { nullptr }, namRetired { nullptr }; NamSlot* namCur = nullptr; juce::MemoryBlock namBuilt; double namBuiltRate = 0; bool namBuiltValid = false;
    std::atomic<bool> namOn { false }, cabOn { true }, irOn[2] {}; std::atomic<float> namInG { 1 }, namOutG { 1 }, cone { .5f }; float namMix = 0, cabMix = 1, mixOnCab = 1, irMix[2] {};
    juce::dsp::Convolution cabConv, irConv[2]; gcl::DriverNonlinearity driver; std::atomic<int> speakerIdx { 0 }; int speakerNow = -1; std::string cabKey, irKey[2];
    std::atomic<float> irL[2], irR[2], irDelay[2], irLo[2], irHi[2]; std::unique_ptr<Tone> tone;
    juce::AudioBuffer<float> dry, wet, sum;
    juce::CriticalSection buildLock; int seenVersion = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};
