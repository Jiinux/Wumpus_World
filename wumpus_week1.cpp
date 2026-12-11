//  CS456 - Wumpus World Explorer  |  Week 2 (Environment Design)
//  Compile:  g++ -std=c++17 -o wumpus wumpus_week1.cpp
//  Run game: ./wumpus          (random world)
//            ./wumpus 42       (world from seed 42)
//  Run tests: ./wumpus test

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <set>
#include <map>
#include <random>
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


//  Jehad Tarek Awad -  THE ENVIRONMENT  (class World)
//  Grid, pits, wumpus, gold, percepts, moving, score,
//  and a BFS check that the gold can be reached safely.

class World {
public:
    static const int N = 4;

    // -------- build a random world that is guaranteed solvable --------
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

    // -------- the fixed example world from the AIMA book (for tests) --------
    void loadFixed() {
        reset();
        pit[3][1] = pit[3][3] = pit[4][4] = true;
        wumpus = {1, 3};
        gold = {2, 3};
    }

    // -------- what the agent feels at square p --------
    Percept perceptAt(Pos p) const {
        Percept r;
        for (const Pos& n : neighbors(p)) {
            if (pit[n.x][n.y]) r.breeze = true;
            if (n == wumpus) r.stench = true;
        }
        if (p == gold) r.glitter = true;
        return r;
    }

    // -------- one move: returns the new percept --------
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

    // -------- debug picture (shows everything) --------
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


//  Moness Nourddin Algmati  -  KNOWLEDGE BASE + AGENT SKELETON
//  Symbols (P_x_y, W_x_y, B_x_y, S_x_y), the physics rules in
//  propositional logic, and telling the KB what the agent senses.
//  (Week 2 will add Model Checking / Resolution on top of this.)

class KnowledgeBase {
public:
    static string sym(char type, Pos p) {
        return string(1, type) + "_" + to_string(p.x) + "_" + to_string(p.y);
    }

    // add a known fact: symbol is true or false
    void tell(const string& s, bool value) { facts[s] = value; }

    // the rules of the world as text sentences (+ starting facts)
    void addWumpusRules() {
        for (int x = 1; x <= World::N; x++)
            for (int y = 1; y <= World::N; y++) {
                Pos p{x, y};
                string pits, wumps;
                for (Pos n : World::neighbors(p)) {
                    pits += (pits.empty() ? "" : " v ") + sym('P', n);
                    wumps += (wumps.empty() ? "" : " v ") + sym('W', n);
                }
                rules.push_back(sym('B', p) + " <-> (" + pits + ")");
                rules.push_back(sym('S', p) + " <-> (" + wumps + ")");
            }
        tell(sym('P', {1, 1}), false);  // start square is safe
        tell(sym('W', {1, 1}), false);
    }

    // convert one percept at position p into facts
    void tellPercept(Pos p, const Percept& pc) {
        tell(sym('B', p), pc.breeze);
        tell(sym('S', p), pc.stench);
        tell(sym('P', p), false);  // we are alive here, so no pit
        tell(sym('W', p), false);  // ...and no wumpus
    }

    bool isKnown(const string& s) const { return facts.count(s) > 0; }
    bool value(const string& s) const { return facts.at(s); }

    void printFacts() const {
        cout << "KB facts (" << facts.size() << "): ";
        for (auto& kv : facts) cout << (kv.second ? "" : "~") << kv.first << "  ";
        cout << "\n";
    }
    void printRules(int limit = 6) const {
        cout << "KB rules (" << rules.size() << " total), first " << limit << ":\n";
        for (int i = 0; i < limit && i < (int)rules.size(); i++)
            cout << "  " << rules[i] << "\n";
    }
    size_t ruleCount() const { return rules.size(); }

private:
    map<string, bool> facts;
    vector<string> rules;
};

class Agent {
public:
    Agent() { kb.addWumpusRules(); }
    void perceive(Pos p, const Percept& pc) {
        visited.insert(p);
        kb.tellPercept(p, pc);
    }
    KnowledgeBase kb;
    set<Pos> visited;
};


//  TESTS  (both students - proves Week 1 works)

static int failed = 0;
void check(bool cond, const string& name) {
    cout << (cond ? "[PASS] " : "[FAIL] ") << name << "\n";
    if (!cond) failed++;
}

int runTests() {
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
    for (unsigned s = 1; s <= 200; s++) {
        World r; r.generate(s);
        if (r.goldPos() == Pos{1, 1} || r.hasPit({1, 1}) || r.hasPit(r.goldPos()))
            allSolvable = false;
    }
    check(allSolvable, "200 random worlds are valid");

    Agent a;
    a.perceive({1, 1}, w.perceptAt({1, 1}));
    check(a.kb.ruleCount() == 32, "KB has 32 rules (16 breeze + 16 stench)");
    check(a.kb.isKnown("P_1_1") && !a.kb.value("P_1_1"), "KB knows (1,1) has no pit");

    cout << (failed == 0 ? "\nALL TESTS PASSED\n" : "\nSOME TESTS FAILED\n");
    return failed;
}


//  MAIN  -  manual play so you can see everything working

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
    if (argc > 1 && string(argv[1]) == "test") return runTests();

    unsigned seed = (argc > 1) ? stoul(argv[1]) : random_device{}();
    World w;
    w.generate(seed);
    Agent agent;
    cout << "Wumpus World (seed " << seed << ")\n";
    cout << "Keys: u=Up d=Down l=Left r=Right m=show map k=show KB q=quit\n";
    agent.kb.printRules();

    Percept pc = w.perceptAt(w.agentPos());
    agent.perceive(w.agentPos(), pc);

    while (!w.isOver()) {
        Pos a = w.agentPos();
        cout << "\nAt (" << a.x << "," << a.y << ")  score=" << w.getScore() << "\n";
        describe(pc);
        cout << "Move> ";
        char c;
        if (!(cin >> c)) break;
        if (c == 'q') break;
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
