// Reference circuits. Component values follow the published service schematics of the classic
// designs named in each circuit's notes; they are independent recreations, fully editable.
#pragma once
#include "Circuit.h"
#include <functional>
namespace gcl {
struct LibraryEntry { std::string category, name; std::function<Circuit()> make; };
const std::vector<LibraryEntry>& library();
}
