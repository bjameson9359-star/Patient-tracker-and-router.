#pragma once
#include <functional>
#include <map>
#include <memory>
#include <queue>
#include <stack>
#include <string>
#include <vector>

struct Patient { int id; std::string name; int urgency, wait, room; bool needs; };
struct Location { int id; std::string name; double x, y; int floor; };
struct Route { std::vector<int> path; double cost = 0; bool found = false; };

class LocationTree {
    struct Node { int id; std::unique_ptr<Node> left, right; explicit Node(int i): id(i) {} };
    std::unique_ptr<Node> root;
    static bool insert(std::unique_ptr<Node>& n, int id);
    static bool remove(std::unique_ptr<Node>& n, int id);
public:
    bool insert(int id) { return insert(root,id); }
    bool remove(int id) { return remove(root,id); }
    bool search(int id) const;
    void clear() { root.reset(); }
};

class HospitalGraph {
public:
    std::map<int,Location> locations;
    std::map<int,std::map<int,double>> edges;
    Route findFastestRoute(int start, int end) const;
};

class PatientQueue {
    struct Compare { bool operator()(const Patient& a, const Patient& b) const; };
    std::priority_queue<Patient,std::vector<Patient>,Compare> queue;
public:
    void rebuild(const std::map<int,Patient>& patients);
    const Patient* peek() const { return queue.empty() ? nullptr : &queue.top(); }
};

class ActionHistory {
    struct Action { std::function<void()> undo, redo; };
    std::stack<Action> undoStack, redoStack;
public:
    void record(std::function<void()> undo, std::function<void()> redo);
    bool undo(); bool redo();
};

class HospitalSystem {
    struct State { std::map<int,Patient> patients; HospitalGraph graph; int nurse = -1; } state;
    LocationTree tree; PatientQueue queue; ActionHistory history;
    void restore(const State& s);
    void record(const State& before);
public:
    const std::map<int,Patient>& patients() const { return state.patients; }
    const HospitalGraph& graph() const { return state.graph; }
    int nurse() const { return state.nurse; }
    const Patient* next() const { return queue.peek(); }
    bool hasLocation(int id) const { return tree.search(id); }
    std::string addLocation(Location l); std::string editLocation(Location l); std::string removeLocation(int id);
    std::string connection(int a,int b,double cost,bool remove=false);
    std::string setNurse(int id);
    std::string addPatient(Patient p); std::string editPatient(Patient p); std::string removePatient(int id);
    std::string request(int id,bool needs); std::string advance(int minutes);
    Route route() const;
    std::string assistNext();
    bool undo() { return history.undo(); } bool redo() { return history.redo(); }
};
