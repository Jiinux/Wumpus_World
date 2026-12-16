#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <set>
#include <map>
#include <random>
#include <algorithm>
#include <chrono>
using namespace std;


//  SHARED TYPES  (write together - 10 minutes)

enum class Dir { Up, Down, Left, Right };

struct Pos {
    int x, y;  // x = column (1..4), y = row (1..4), start = (1,1)
    bool operator==(const Pos& o) const { return x == o.x && y == o.y; }
    bool operator<(const Pos& o) const { return x < o.x || (x == o.x && y < o.y); }
};

struct Percept {
    bool breeze = false, stench = false, glitter = false, bump = false;
};

//  Jehad Tarek Awad  -  THE ENVIRONMENT (Week 13)  (class World)
//  Grid, pits, wumpus, gold, percepts, moving, score,
//  and a BFS check that the gold can be reached safely.

class World {
public:
    static const int N = 4;

    // build a random world that is guaranteed solvable 
    void generate(unsigned seed) {
        mt19937 rng(seed);
        uniform_real_distribution<double> prob(0.0, 1.0);
        uniform_int_distribution<int> cell(1, N);
        do {
            reset();
            for (int x = 1; x <= N; x++)
                for (int y = 1; y <= N; y++)
                    if (!(x == 1 && y == 1) && prob(rng) < 0.2) pit[x][y] = true;
            do { wumpus = {cell(rng), cell(rng)}; }
            while (wumpus == Pos{1, 1} || pit[wumpus.x][wumpus.y]);
            do { gold = {cell(rng), cell(rng)}; }
            while (gold == Pos{1, 1} || gold == wumpus || pit[gold.x][gold.y]);
        } while (!goldReachable());
    }

    // the fixed example world from the AIMA book (for tests) 
    void loadFixed() {
        reset();
        pit[3][1] = pit[3][3] = pit[4][4] = true;
        wumpus = {1, 3};
        gold = {2, 3};
    }

    // what the agent feels at square p 
    Percept perceptAt(Pos p) const {
        Percept r;
        for (const Pos& n : neighbors(p)) {
            if (pit[n.x][n.y]) r.breeze = true;
            if (n == wumpus) r.stench = true;
        }
        if (p == gold) r.glitter = true;
        return r;
    }

    //  one move: returns the new percept 
    Percept step(Dir d) {
        Pos n = agent;
        if (d == Dir::Up) n.y++;
        if (d == Dir::Down) n.y--;
        if (d == Dir::Left) n.x--;
        if (d == Dir::Right) n.x++;
        score -= 1;  // every move costs 1
        moves++;
        if (!inBounds(n)) {  // hit a wall: stay in place
            Percept r = perceptAt(agent);
            r.bump = true;
            return r;
        }
        agent = n;
        if (pit[n.x][n.y] || n == wumpus) { alive = false; score -= 1000; }
        else if (n == gold) { won = true; score += 1000; }
        return perceptAt(agent);
    }

    bool isOver() const { return !alive || won; }
    bool isAlive() const { return alive; }
    bool hasWon() const { return won; }
    int getScore() const { return score; }
    int getMoves() const { return moves; }
    Pos agentPos() const { return agent; }
    Pos wumpusPos() const { return wumpus; }
    Pos goldPos() const { return gold; }
    bool hasPit(Pos p) const { return pit[p.x][p.y]; }

    static bool inBounds(Pos p) { return p.x >= 1 && p.x <= N && p.y >= 1 && p.y <= N; }

    static vector<Pos> neighbors(Pos p) {
        vector<Pos> v;
        Pos c[4] = {{p.x, p.y + 1}, {p.x, p.y - 1}, {p.x - 1, p.y}, {p.x + 1, p.y}};
        for (Pos q : c) if (inBounds(q)) v.push_back(q);
        return v;
    }

    //  debug picture (shows everything) 
    void print() const {
        cout << "\n  (A=agent P=pit W=wumpus G=gold)\n";
        for (int y = N; y >= 1; y--) {
            cout << y << " ";
            for (int x = 1; x <= N; x++) {
                char ch = '.';
                if (pit[x][y]) ch = 'P';
                if (Pos{x, y} == wumpus) ch = 'W';
                if (Pos{x, y} == gold) ch = 'G';
                if (Pos{x, y} == agent) ch = 'A';
                cout << " " << ch;
            }
            cout << "\n";
        }
        cout << "   1 2 3 4\n";
    }

private:
    bool pit[N + 2][N + 2];
    Pos wumpus{0, 0}, gold{0, 0}, agent{1, 1};
    bool alive = true, won = false;
    int score = 0, moves = 0;

    void reset() {
        for (int i = 0; i < N + 2; i++)
            for (int j = 0; j < N + 2; j++) pit[i][j] = false;
        agent = {1, 1};
        alive = true; won = false; score = 0; moves = 0;
    }

    // BFS over squares that have no pit and no wumpus
    bool goldReachable() const {
        set<Pos> seen;
        queue<Pos> q;
        q.push({1, 1});
        seen.insert({1, 1});
        while (!q.empty()) {
            Pos cur = q.front(); q.pop();
            if (cur == gold) return true;
            for (Pos n : neighbors(cur)) {
                if (pit[n.x][n.y] || n == wumpus || seen.count(n)) continue;
                seen.insert(n);
                q.push(n);
            }
        }
        return false;
    }
};

//  Moness Nourddin Algmati  -  KNOWLEDGE BASE (Week 13) + MODEL CHECKING (Week 14)
//  Rules in propositional logic:  lhs <-> (rhs1 v rhs2 v ...)
//  Model Checking (truth-table enumeration) decides if the KB
//  entails a literal such as  ~P_1_2  ("no pit in (1,2)").

struct Rule {
    string lhs;           // B_x_y or S_x_y
    vector<string> rhs;   // P.. or W.. of the neighbours
    string text() const {
        string s = lhs + " <-> (";
        for (size_t i = 0; i < rhs.size(); i++) s += (i ? " v " : "") + rhs[i];
        return s + ")";
    }
};

class KnowledgeBase {
public:
    static string sym(char type, Pos p) {
        return string(1, type) + "_" + to_string(p.x) + "_" + to_string(p.y);
    }

    void tell(const string& s, bool value) { facts[s] = value; }

    void addWumpusRules() {
        for (int x = 1; x <= World::N; x++)
            for (int y = 1; y <= World::N; y++) {
                Pos p{x, y};
                Rule b{sym('B', p), {}}, s{sym('S', p), {}};
                for (Pos n : World::neighbors(p)) {
                    b.rhs.push_back(sym('P', n));
                    s.rhs.push_back(sym('W', n));
                }
                rules.push_back(b);
                rules.push_back(s);
            }
        tell(sym('P', {1, 1}), false);
        tell(sym('W', {1, 1}), false);
    }

    void tellPercept(Pos p, const Percept& pc) {
        tell(sym('B', p), pc.breeze);
        tell(sym('S', p), pc.stench);
        tell(sym('P', p), false);
        tell(sym('W', p), false);
    }

    //  MODEL CHECKING 
    // Does the KB entail  (query == value) ?   e.g. entails("P_1_2", false)
    // We try every True/False assignment of the unknown symbols.
    // If the query holds in ALL models where the KB is true -> entailed.
    bool entails(const string& query, bool value) {
        auto known = facts.find(query);
        if (known != facts.end()) return known->second == value;

        char lhsType = (query[0] == 'P') ? 'B' : 'S';
        // 1) keep only rules whose left side is a known percept
        vector<const Rule*> rel;
        vector<string> syms;
        for (const Rule& r : rules) {
            if (r.lhs[0] != lhsType || !facts.count(r.lhs)) continue;
            rel.push_back(&r);
            for (const string& s : r.rhs)
                if (!facts.count(s) && find(syms.begin(), syms.end(), s) == syms.end())
                    syms.push_back(s);
        }
        auto qit = find(syms.begin(), syms.end(), query);
        if (qit == syms.end()) return false;       // nothing constrains it
        int k = (int)syms.size();
        if (k > 22) return false;                  // too many unknowns: give up safely
        int qi = (int)(qit - syms.begin());

        // 2) compile the rules into index lists (fast to evaluate)
        struct CRule { bool lhsVal; bool constTrue; vector<int> idx; };
        vector<CRule> comp;
        for (const Rule* r : rel) {
            CRule c{facts[r->lhs], false, {}};
            for (const string& s : r->rhs) {
                auto f = facts.find(s);
                if (f != facts.end()) { if (f->second) c.constTrue = true; }
                else c.idx.push_back((int)(find(syms.begin(), syms.end(), s) - syms.begin()));
            }
            comp.push_back(c);
        }
        // there is exactly one Wumpus: at most one W can be true
        int knownW = 0;
        if (query[0] == 'W')
            for (auto& kv : facts) if (kv.first[0] == 'W' && kv.second) knownW++;

        // 3) enumerate all 2^k models
        for (unsigned long mask = 0; mask < (1UL << k); mask++) {
            modelsChecked++;
            if (query[0] == 'W' && knownW + __builtin_popcountl(mask) > 1) continue;
            bool kbTrue = true;
            for (const CRule& c : comp) {
                bool orVal = c.constTrue;
                for (int i : c.idx) if ((mask >> i) & 1UL) { orVal = true; break; }
                if (orVal != c.lhsVal) { kbTrue = false; break; }
            }
            if (kbTrue && (bool)((mask >> qi) & 1UL) != value) return false;  // counter-model
        }
        return true;
    }

    bool isKnown(const string& s) const { return facts.count(s) > 0; }
    bool value(const string& s) const { return facts.at(s); }
    size_t ruleCount() const { return rules.size(); }
    unsigned long long modelsChecked = 0;   // for comparing with Resolution later

    void printFacts() const {
        cout << "KB facts (" << facts.size() << "): ";
        for (auto& kv : facts) cout << (kv.second ? "" : "~") << kv.first << "  ";
        cout << "\n";
    }
    void printRules(int limit = 6) const {
        cout << "KB rules (" << rules.size() << " total), first " << limit << ":\n";
        for (int i = 0; i < limit && i < (int)rules.size(); i++)
            cout << "  " << rules[i].text() << "\n";
    }

private:
    map<string, bool> facts;
    vector<Rule> rules;
};

//  Jehad Tarek Awad  -  THE AGENT (Week 14): decision loop + BFS navigation
//  Loop: perceive -> infer safe squares (asks the KB) ->
//        BFS to the nearest safe unvisited square -> move.

struct Result {
    bool won = false, died = false;
    int moves = 0, score = 0;
    unsigned long long models = 0;
    string reason;
};

class Agent {
public:
    KnowledgeBase kb;
    set<Pos> visited, safe, danger;

    Agent() { kb.addWumpusRules(); }

    void perceive(Pos p, const Percept& pc) {
        visited.insert(p);
        safe.insert(p);
        kb.tellPercept(p, pc);
    }

    // ask the KB about every square next to a visited square
    void inferSafety(bool verbose) {
        for (const Pos& v : vector<Pos>(visited.begin(), visited.end()))
            for (Pos n : World::neighbors(v)) {
                if (safe.count(n) || danger.count(n)) continue;
                string P = KnowledgeBase::sym('P', n), W = KnowledgeBase::sym('W', n);
                if (kb.entails(P, false) && kb.entails(W, false)) {
                    safe.insert(n);
                    kb.tell(P, false); kb.tell(W, false);   // remember what we proved
                    if (verbose) cout << "  KB proves (" << n.x << "," << n.y << ") is SAFE\n";
                } else if (kb.entails(P, true) || kb.entails(W, true)) {
                    danger.insert(n);
                    if (verbose) cout << "  KB proves (" << n.x << "," << n.y << ") is DANGEROUS\n";
                }
            }
    }

    // BFS over safe squares to the nearest safe square we have not visited yet
    bool pathToNextSafe(Pos from, vector<Dir>& path) const {
        map<Pos, pair<Pos, Dir>> parent;
        set<Pos> seen{from};
        queue<Pos> q;
        q.push(from);
        while (!q.empty()) {
            Pos cur = q.front(); q.pop();
            if (!visited.count(cur)) {
                path.clear();
                for (Pos c = cur; !(c == from); c = parent[c].first) path.push_back(parent[c].second);
                reverse(path.begin(), path.end());
                return true;
            }
            const Dir dirs[4] = {Dir::Up, Dir::Down, Dir::Left, Dir::Right};
            for (Dir d : dirs) {
                Pos n = cur;
                if (d == Dir::Up) n.y++;
                if (d == Dir::Down) n.y--;
                if (d == Dir::Left) n.x--;
                if (d == Dir::Right) n.x++;
                if (!World::inBounds(n) || !safe.count(n) || seen.count(n)) continue;
                seen.insert(n);
                parent[n] = {cur, d};
                q.push(n);
            }
        }
        return false;
    }

    static const char* name(Dir d) {
        return d == Dir::Up ? "Up" : d == Dir::Down ? "Down" : d == Dir::Left ? "Left" : "Right";
    }

    Result run(World& w, bool verbose) {
        Result res;
        perceive(w.agentPos(), w.perceptAt(w.agentPos()));
        while (!w.isOver()) {
            if (verbose) cout << "At (" << w.agentPos().x << "," << w.agentPos().y << ")\n";
            inferSafety(verbose);
            vector<Dir> path;
            if (!pathToNextSafe(w.agentPos(), path)) { res.reason = "no safe unvisited square left"; break; }
            for (Dir d : path) {
                Percept pc = w.step(d);
                if (verbose) cout << "  move " << name(d) << " -> (" << w.agentPos().x << "," << w.agentPos().y << ")\n";
                if (w.isOver()) break;
                perceive(w.agentPos(), pc);
            }
        }
        res.won = w.hasWon();
        res.died = !w.isAlive();
        res.moves = w.getMoves();
        res.score = w.getScore();
        res.models = kb.modelsChecked;
        if (res.won) res.reason = "found the gold";
        if (res.died) res.reason = "died";
        return res;
    }
};

//  TESTS  (both)

static int failed = 0;
void check(bool cond, const string& name) {
    cout << (cond ? "[PASS] " : "[FAIL] ") << name << "\n";
    if (!cond) failed++;
}

int runTests() {
    //  Week 13 tests (environment + KB skeleton) 
    {
        World w;
        w.loadFixed();
        Percept p;
        p = w.perceptAt({1, 1});
        check(!p.breeze && !p.stench && !p.glitter, "start square has no percepts");
        p = w.perceptAt({2, 1});
        check(p.breeze && !p.stench, "(2,1) breeze only");
        p = w.perceptAt({1, 2});
        check(p.stench && !p.breeze, "(1,2) stench only");
        p = w.perceptAt({2, 3});
        check(p.glitter && p.stench && p.breeze, "(2,3) glitter+stench+breeze");

        p = w.step(Dir::Left);
        check(p.bump && w.agentPos() == Pos{1, 1} && w.getScore() == -1, "wall bump costs 1");
        w.step(Dir::Right);
        check(w.agentPos() == Pos{2, 1}, "move right to (2,1)");
        w.step(Dir::Right);
        check(!w.isAlive() && w.getScore() == -1003, "falling in pit (3,1) ends game");

        World w2; w2.loadFixed();
        w2.step(Dir::Up); w2.step(Dir::Up);
        check(w2.agentPos() == Pos{1, 3} && !w2.isAlive(), "walking into wumpus kills");

        World w3; w3.loadFixed();
        w3.step(Dir::Up); w3.step(Dir::Right); w3.step(Dir::Up); w3.step(Dir::Up);
        check(w3.hasWon(), "path (1,1)->(1,2)->(2,2)->(2,3) finds gold");

        bool allSolvable = true;
        for (unsigned sd = 1; sd <= 200; sd++) {
            World r; r.generate(sd);
            if (r.goldPos() == Pos{1, 1} || r.hasPit({1, 1}) || r.hasPit(r.goldPos()))
                allSolvable = false;
        }
        check(allSolvable, "200 random worlds are valid");

        Agent a;
        a.perceive({1, 1}, w.perceptAt({1, 1}));
        check(a.kb.ruleCount() == 32, "KB has 32 rules (16 breeze + 16 stench)");
        check(a.kb.isKnown("P_1_1") && !a.kb.value("P_1_1"), "KB knows (1,1) has no pit");
    }

    //  Week 14 tests 
    //  Week 3: Model Checking 
    KnowledgeBase kb;
    kb.addWumpusRules();
    kb.tellPercept({1, 1}, Percept());   // no breeze, no stench at start
    check(kb.entails("P_1_2", false), "MC: no breeze at (1,1) => no pit at (1,2)");
    check(kb.entails("P_2_1", false), "MC: no breeze at (1,1) => no pit at (2,1)");
    check(kb.entails("W_1_2", false), "MC: no stench at (1,1) => no wumpus at (1,2)");
    check(!kb.entails("P_2_2", false) && !kb.entails("P_2_2", true), "MC: (2,2) pit is still unknown");

    KnowledgeBase kb2;
    kb2.addWumpusRules();
    Percept br; br.breeze = true;
    kb2.tellPercept({1, 1}, br);     

       // breeze at start

    check(!kb2.entails("P_1_2", false) && !kb2.entails("P_1_2", true), "MC: breeze at (1,1) => (1,2) unknown");
    kb2.tell("P_2_1", false);
    check(kb2.entails("P_1_2", true), "MC: breeze + no pit (2,1) => pit at (1,2)");

    //  Week 3: Agent 
    World f; f.loadFixed();
    Agent a;
    Result r = a.run(f, false);
    check(r.won && !r.died, "agent finds the gold in the AIMA world");
    check(a.safe.count({2, 2}) && !a.visited.count({3, 1}), "agent never entered the pit (3,1)");

    int deaths = 0, wins = 0, total = 60;
    for (unsigned s = 1; s <= (unsigned)total; s++) {
        World g; g.generate(s);
        Agent ag;
        Result rr = ag.run(g, false);
        if (rr.died) deaths++;
        if (rr.won) wins++;
    }
    check(deaths == 0, "agent never died in " + to_string(total) + " random worlds");
    cout << "      (gold found in " << wins << "/" << total << " worlds; the rest had no provably safe path)\n";

    cout << (failed == 0 ? "\nALL TESTS PASSED\n" : "\nSOME TESTS FAILED\n");
    return failed;
}


//  MAIN

void describe(const Percept& p) {
    cout << "Percepts: ";
    if (!p.breeze && !p.stench && !p.glitter && !p.bump) cout << "none";
    if (p.breeze) cout << "Breeze ";
    if (p.stench) cout << "Stench ";
    if (p.glitter) cout << "Glitter ";
    if (p.bump) cout << "Bump ";
    cout << "\n";
}

int main(int argc, char** argv) {
    string mode = (argc > 1) ? argv[1] : "";
    if (mode == "test") return runTests();

    if (mode == "auto") {                      // the agent plays by itself
        unsigned seed = (argc > 2) ? stoul(argv[2]) : random_device{}();
        World w; w.generate(seed);
        cout << "Wumpus World (seed " << seed << ") - the agent plays alone\n";
        w.print();
        cout << "\n";
        Agent agent;
        auto t0 = chrono::steady_clock::now();
        Result r = agent.run(w, true);
        double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
        w.print();
        cout << "\nResult: " << r.reason << " | moves=" << r.moves << " score=" << r.score
             << " | models checked=" << r.models << " | time=" << ms << " ms\n";
        return 0;
    }

    //  manual play (Week 13) 
    unsigned seed = (argc > 1) ? stoul(argv[1]) : random_device{}();
    World w; w.generate(seed);
    Agent agent;
    cout << "Wumpus World (seed " << seed << ")\n";
    cout << "Keys: u=Up d=Down l=Left r=Right m=show map k=show KB q=quit\n";
    Percept pc = w.perceptAt(w.agentPos());
    agent.perceive(w.agentPos(), pc);
    while (!w.isOver()) {
        Pos a = w.agentPos();
        cout << "\nAt (" << a.x << "," << a.y << ")  score=" << w.getScore() << "\n";
        describe(pc);
        cout << "Move> ";
        char c;
        if (!(cin >> c) || c == 'q') break;
        if (c == 'm') { w.print(); continue; }
        if (c == 'k') { agent.kb.printFacts(); continue; }
        Dir d;
        if (c == 'u') d = Dir::Up;
        else if (c == 'd') d = Dir::Down;
        else if (c == 'l') d = Dir::Left;
        else if (c == 'r') d = Dir::Right;
        else { cout << "Unknown key\n"; continue; }
        pc = w.step(d);
        if (w.isAlive()) agent.perceive(w.agentPos(), pc);
    }
    w.print();
    if (w.hasWon()) cout << "\nYou found the gold! Score = " << w.getScore() << "\n";
    else if (!w.isAlive()) cout << "\nYou died. Score = " << w.getScore() << "\n";
    return 0;
}
