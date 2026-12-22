// Easy mode: explains a circuit in plain language and breaks it into build steps.
// Everything is worked out from the wiring, so it also describes circuits the user has changed or drawn.
#pragma once
#include "Circuit.h"
#include <map>
namespace gcl {
struct PartNote { std::string title, what, tip; };                  // its job here, what that means, something to try
struct Stage { std::string title, text; std::vector<int> parts; int anchor = 0; };
struct Explained { std::map<int, PartNote> notes; std::vector<Stage> stages; int stageOf(int uid) const; };
Explained explain(const Circuit&);
struct KindHelp { std::string what, where; }; KindHelp helpFor(Kind, const std::string& model);     // for a part that is not placed yet

// Guided builds. The target's part ids are renumbered downwards so parts the user adds never collide with them.
constexpr int kGuideIds = 900000; Circuit firstLesson(); bool guideTarget(const std::string& name, Circuit& out);
std::vector<int> buildSteps(const Circuit& target, const Explained&);                                // grounds and labels come along with their part
int nextStep(const Circuit& current, const std::vector<int>& steps);                                // 0 when everything is placed
void placeStep(Circuit& current, const Circuit& target, const std::vector<int>& steps, int uid);    // adds the part, its grounds, and every wire to parts already there
}
