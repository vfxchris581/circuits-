// Guitar Circuit Lab - circuit description: parts, pins, wires, parameters, file format.
#pragma once
#include <map>
#include <string>
#include <vector>

namespace gcl {

enum class Kind {
    Ground, Junction, Input, Output, Supply, AcSource,
    Resistor, Pot, Capacitor, Inductor, Switch, SwitchDT,
    Diode, Triode, Pentode, Bjt, Jfet, Mosfet, OpAmp,
    OutputTransformer, PowerTransformer, Speaker,
    Label, Ota, Opto, Bbd, EchoChip, Divider, ReverbChip, SpringTank, Count
};

struct ParamDef { std::string id, label, unit; double min, max, def; };
struct PinDef { std::string name; int x, y; };          // grid units, before rotation
struct KindInfo {
    std::string id, label, prefix;
    std::vector<PinDef> pins;
    std::vector<ParamDef> params;
    std::string defaultModel;                           // empty: the kind has no models
};
const KindInfo& info(Kind);
Kind kindFromId(const std::string&);                    // Count when unknown

struct Component {
    int uid = 0;
    Kind kind = Kind::Resistor;
    std::string name, model;
    std::map<std::string, double> params;
    int x = 0, y = 0, rot = 0;                          // rot: quarter turns clockwise
    double get(const std::string& id) const;            // value, or the kind's default
    void pinPos(int pin, int& px, int& py) const;
};

struct PinRef { int uid = 0, pin = 0; bool operator==(const PinRef& o) const { return uid == o.uid && pin == o.pin; } };
struct Wire { PinRef a, b; };

struct Circuit {
    std::string name = "Untitled", notes;
    std::vector<Component> parts;
    std::vector<Wire> wires;
    int uidFloor = 0;                                   // new parts are numbered above this; a guided build reserves the ids below

    Component* find(int uid);
    const Component* find(int uid) const;
    Component* findName(const std::string&);
    Component& add(Kind, int x, int y, int rot = 0, const std::string& model = {});
    void remove(int uid);
    void connect(PinRef, PinRef);                       // ignores duplicates and self-wires
    void merge(const Circuit&, int dx, int dy, bool joinLabels = false);         // paste another circuit into this one
    std::string save() const;
    static bool load(const std::string& text, Circuit& out, std::string& error);
};

// Net number of every pin; net 0 is ground.
struct Nets { std::map<std::pair<int, int>, int> of; int count = 1; int at(int uid, int pin) const; };
Nets findNets(const Circuit&);

std::string formatValue(double v, const std::string& unit = {});   // 4700 -> 4.7k
bool parseValue(const std::string&, double& out);                  // 4k7, 22n, 0.68u, 1M

} // namespace gcl
