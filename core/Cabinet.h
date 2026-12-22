// Physical cabinet and microphone model. Produces an impulse response from driver, box,
// baffle geometry, microphone placement and early room reflections. The driver voicings are
// approximations of published response curves, not measurements of the named speakers.
#pragma once
#include <string>
#include <vector>
namespace gcl {
struct Peak { double hz, db, q; };
struct SpeakerModel { std::string name; double inches, fs, qts, top; std::vector<Peak> peaks; double xmax, watts; };
struct BoxModel { std::string name; int cols, rows; double inches, back; double litres; };   // back: 0 closed, 1 open
struct MicModel { std::string name; double lowHz, highHz; std::vector<Peak> peaks; double figure8, cardioid; };   // pattern = omni + cardioid + figure8 mix
const std::vector<SpeakerModel>& speakers(); const std::vector<BoxModel>& boxes(); const std::vector<MicModel>& mics();
struct MicPlacement { int model = 0; double offCentre = 0.3, distanceCm = 3, heightCm = 0, angleDeg = 0, level = 1, pan = 0; bool on = true, invert = false; int driver = 0; };
struct CabSettings { int speaker = 0, box = 9; double back = -1; MicPlacement mic[3]; double room = 0.1, roomSize = 0.4; bool align = false; };
struct StereoIr { std::vector<float> l, r; };
StereoIr makeCabinetIr(const CabSettings&, double sampleRate);

// Large-signal driver behaviour that a linear impulse response cannot carry: force-factor loss
// with cone excursion, and voice-coil heating (power compression).
class DriverNonlinearity {
public:
    void prepare(double fs, const SpeakerModel&, double ratedPeakVolts);
    double tick(double fullScale);     // 1.0 = rated peak voltage
    double drive = 1;
private:
    double fs_ = 48000, b0 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, heat = 0, kh = 0, kc = 0, xm = 1;
};
}
