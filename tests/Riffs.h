// Short original phrases for judging sounds. 'kind': 0 strums, 1 crunch chords, 2 metal, 3 lead, 4 slow arpeggio.
#pragma once
#include "Guitar.h"
inline std::vector<float> riff(int kind, double sr, double secs, double drop = 0) {
    Guitar g(sr, secs); const double e = 40 - drop;
    if (kind == 0) { const double b = 60. / 100; for (double t = 0, k = 0; t < secs - .3; t += 4 * b, ++k) { const bool odd = (int) k % 2; for (double q : { 0., 1.5, 2., 3.5 }) { if (odd) g.chord(t + q * b, { 45, 52, 57, 60, 64 }, b * (q == 1.5 ? .5 : 1.4), q == 0 ? .75 : .55); else g.chord(t + q * b, { 43, 50, 55, 59, 67 }, b * (q == 1.5 ? .5 : 1.4), q == 0 ? .75 : .55); } } }
    else if (kind == 1) { const double b = 60. / 112; const double root[] { 45, 48, 43, 50 }; for (double t = 0, k = 0; t < secs - .3; t += 2 * b, ++k) { const double r = root[(int) k % 4]; g.chord(t, { r, r + 7, r + 12 }, b * .9, .9); g.chord(t + b, { r, r + 7, r + 12 }, b * .4, .7, .4); g.chord(t + 1.5 * b, { r, r + 7, r + 12 }, b * .45, .85); } }
    else if (kind == 2) { const double s = 60. / 150 / 4 * 2; const int acc[] { 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0 }; const double up[] { 0, 0, 0, 3, 0, 0, 5, 0, 0, 1, 0, 0, 3, 0, 1, 0 }; int k = 0; for (double t = 0; t < secs - .2; t += s, ++k) { const int i = k % 16; if (acc[i]) g.chord(t, { e + up[i], e + up[i] + 7, e + up[i] + 12 }, s * 1.6, 1.); else { g.pluck(t, e, s * .7, .95, .85); g.pluck(t + s / 2, e, s * .4, .8, .9); } } }
    else if (kind == 3) { const double b = 60. / 96; struct N { double at, m, len, bend, vib; }; const N p[] { { 0, 64, 1.4, 2, .22 }, { 1.5, 67, .45, 0, 0 }, { 2, 64, .45, 0, 0 }, { 2.5, 62, .45, 0, 0 }, { 3, 60, .9, 0, .2 }, { 4, 57, .3, 0, 0 }, { 4.33, 60, .3, 0, 0 }, { 4.66, 62, .3, 0, 0 }, { 5, 64, .3, 0, 0 }, { 5.33, 67, .3, 0, 0 }, { 5.66, 69, .3, 0, 0 }, { 6, 72, 1.9, 0, .28 } }; for (double t = 0; t < secs - .3; t += 8 * b) for (auto& n : p) g.pluck(t + n.at * b, n.m, n.len * b, .95, 0, n.bend, .18, n.vib); }
    else { const double b = 60. / 76 / 2; const double c[4][8] { { 45, 52, 57, 60, 64, 60, 57, 52 }, { 41, 48, 53, 57, 60, 57, 53, 48 }, { 48, 52, 55, 60, 64, 60, 55, 52 }, { 43, 50, 55, 59, 62, 59, 55, 50 } }; int k = 0; for (double t = 0; t < secs - .3; t += b, ++k) g.pluck(t, c[(k / 8) % 4][k % 8], b * 5, .75); }
    return std::move(g.out);
}
inline int riffFor(const std::string& category) { return category == "Clean" ? 0 : category == "Crunch" ? 1 : category == "Metal rhythm" ? 2 : category == "Lead" ? 3 : category == "Ambient and effects" ? 4 : 1; }
