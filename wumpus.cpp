#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <set>
#include <map>
#include <random>
#include <algorithm>
#include <chrono>
#include <deque>
#include <cmath>
#include <iomanip>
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

    // one move: returns the new percept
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

    // debug picture (shows everything)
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


//  Moness Nourddin Algmati  -  KNOWLEDGE BASE (W13) + MODEL CHECKING (W14) + RESOLUTION (W15)
//  Rules in propositional logic:  lhs <-> (rhs1 v rhs2 v ...)
//  Model Checking (truth-table enumeration) decides if the KB
//  entails a literal such as  ~P_1_2  ("no pit in (1,2)").

enum class Method { ModelChecking, Resolution };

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

    // MODEL CHECKING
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

    // RESOLUTION (Week 15)
    // Proof by refutation: add the NEGATION of the query to the KB (as CNF clauses)
    // and keep resolving pairs of clauses. If the EMPTY clause appears, the KB
    // contradicts the negated query, so the KB entails the query.
    // Literal numbering: symbol k -> positive = 2k, negative = 2k+1.

    bool entailsResolution(const string& query, bool value) {
        auto known = facts.find(query);
        if (known != facts.end()) return known->second == value;
        char type = query[0], lhsType = (type == 'P') ? 'B' : 'S';

        map<string, int> id;
        auto lit = [&](const string& s, bool positive) {
            auto it = id.find(s);
            if (it == id.end()) it = id.emplace(s, (int)id.size()).first;
            return it->second * 2 + (positive ? 0 : 1);
        };
        vector<vector<int>> init;
        vector<string> unknownSyms;
        bool inconsistent = false;

        // 1) CNF of each relevant rule  L <-> (r1 v ... v rn)  with the known facts
        //    already resolved in (a true L gives the clause (r1 v ... v rn);
        //    a false L gives the unit clauses ~r1, ..., ~rn).

        for (const Rule& r : rules) {
            if (r.lhs[0] != lhsType || !facts.count(r.lhs)) continue;
            bool lv = facts[r.lhs];
            vector<int> big;
            bool satisfied = false;
            for (const string& s : r.rhs) {
                auto f = facts.find(s);
                if (f != facts.end()) {
                    if (lv && f->second) satisfied = true;
                    if (!lv && f->second) inconsistent = true;
                    continue;                                  // known false: literal dropped
                }
                if (find(unknownSyms.begin(), unknownSyms.end(), s) == unknownSyms.end())
                    unknownSyms.push_back(s);
                if (lv) big.push_back(lit(s, true));
                else init.push_back({lit(s, false)});
            }
            if (lv && !satisfied) init.push_back(big);
        }
        if (find(unknownSyms.begin(), unknownSyms.end(), query) == unknownSyms.end()) return false;

        // 2) there is exactly one Wumpus: at most one W can be true
        if (type == 'W') {
            int knownW = 0;
            for (auto& kv : facts) if (kv.first[0] == 'W' && kv.second) knownW++;
            if (knownW >= 1) {
                for (const string& s : unknownSyms) init.push_back({lit(s, false)});
            } else {
                for (size_t i = 0; i < unknownSyms.size(); i++)
                    for (size_t j = i + 1; j < unknownSyms.size(); j++)
                        init.push_back({lit(unknownSyms[i], false), lit(unknownSyms[j], false)});
            }
        }
        // 3) the negated query
        init.push_back({lit(query, !value)});
        if (inconsistent) return true;

        // 4) saturate: resolve every pair until the empty clause or nothing new
        deque<vector<int>> all;
        set<vector<int>> seen;
        auto add = [&](vector<int> c) {
            sort(c.begin(), c.end());
            c.erase(unique(c.begin(), c.end()), c.end());
            for (size_t i = 0; i + 1 < c.size(); i++)
                if (c[i] / 2 == c[i + 1] / 2) return;          // tautology
            if (seen.insert(c).second) all.push_back(c);
        };
        for (auto& c : init) add(c);
        for (auto& c : all) if (c.empty()) return true;

        for (size_t i = 1; i < all.size(); i++) {
            if (all.size() > 5000) return false;               // give up safely
            for (size_t j = 0; j < i; j++) {
                const vector<int>& a = all[i];
                const vector<int>& b = all[j];
                for (int l : a) {
                    if (!binary_search(b.begin(), b.end(), l ^ 1)) continue;
                    vector<int> m;
                    for (int x : a) if (x != l) m.push_back(x);
                    for (int x : b) if (x != (l ^ 1)) m.push_back(x);
                    resolutionSteps++;
                    if (m.empty()) return true;                 // empty clause: proved
                    add(m);
                }
            }
        }
        return false;
    }

    // ask the KB with the chosen method
    bool ask(const string& query, bool value) {
        return method == Method::Resolution ? entailsResolution(query, value) : entails(query, value);
    }

    const map<string, bool>& getFacts() const { return facts; }
    const vector<Rule>& getRules() const { return rules; }
    unsigned long long resolutionSteps = 0;   // inferences made by Resolution
    Method method = Method::ModelChecking;

    bool isKnown(const string& s) const { return facts.count(s) > 0; }
    bool value(const string& s) const { return facts.at(s); }
    size_t ruleCount() const { return rules.size(); }
    unsigned long long modelsChecked = 0;   // models enumerated by Model Checking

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

//  Jehad Tarek Awad -  THE AGENT: decision loop + BFS (W14) + decisions under uncertainty (W15)
//  Loop: perceive -> infer safe squares (asks the KB) ->
//        BFS to the nearest safe unvisited square -> move.
//  Week 15: when NO square is provably safe, estimate the risk of every
//  frontier square by counting models and take the least risky one
//  if its risk is not above maxRisk.

struct Result {
    bool won = false, died = false;
    int moves = 0, score = 0, risky = 0;   // risky = number of risks taken
    unsigned long long models = 0, resSteps = 0;
    string reason;
};

class Agent {
public:
    KnowledgeBase kb;
    set<Pos> visited, safe, danger;
    double maxRisk;                 // 0 = never take a risk (Week 14 behaviour)
    static constexpr double PIT_PROB = 0.2;   // same as the world generator

    Agent(Method m = Method::ModelChecking, double maxRisk_ = 0.0) : maxRisk(maxRisk_) {
        kb.method = m;
        kb.addWumpusRules();
    }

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
                if (kb.ask(P, false) && kb.ask(W, false)) {
                    safe.insert(n);
                    kb.tell(P, false); kb.tell(W, false);   // remember what we proved
                    if (verbose) cout << "  KB proves (" << n.x << "," << n.y << ") is SAFE\n";
                } else if (kb.ask(P, true) || kb.ask(W, true)) {
                    danger.insert(n);
                    if (verbose) cout << "  KB proves (" << n.x << "," << n.y << ") is DANGEROUS\n";
                }
            }
    }

    // Week 15: risk by model counting
    // P(query is true | KB). Every model of the unknown symbols that satisfies the
    // KB gets a weight: pits are independent (20% each); the single Wumpus is
    // equally likely in any square whose W is still unknown.

    double probability(const string& query) const {
        const auto& facts = kb.getFacts();
        auto known = facts.find(query);
        if (known != facts.end()) return known->second ? 1.0 : 0.0;
        char type = query[0], lhsType = (type == 'P') ? 'B' : 'S';

        vector<const Rule*> rel;
        vector<string> syms;
        for (const Rule& r : kb.getRules()) {
            if (r.lhs[0] != lhsType || !facts.count(r.lhs)) continue;
            rel.push_back(&r);
            for (const string& s : r.rhs)
                if (!facts.count(s) && find(syms.begin(), syms.end(), s) == syms.end())
                    syms.push_back(s);
        }
        int unknownCells = 0, knownW = 0;
        for (int x = 1; x <= World::N; x++)
            for (int y = 1; y <= World::N; y++) {
                string s = KnowledgeBase::sym(type, {x, y});
                auto f = facts.find(s);
                if (f == facts.end()) unknownCells++;
                else if (type == 'W' && f->second) knownW++;
            }
        auto qit = find(syms.begin(), syms.end(), query);
        if (qit == syms.end())   // no percept says anything about it: use the prior
            return type == 'P' ? PIT_PROB : (knownW ? 0.0 : 1.0 / max(1, unknownCells));
        int k = (int)syms.size();
        if (k > 22) return 0.5;
        int qi = (int)(qit - syms.begin());

        struct CRule { bool lhsVal; bool constTrue; vector<int> idx; };
        vector<CRule> comp;
        for (const Rule* r : rel) {
            CRule c{facts.at(r->lhs), false, {}};
            for (const string& s : r->rhs) {
                auto f = facts.find(s);
                if (f != facts.end()) { if (f->second) c.constTrue = true; }
                else c.idx.push_back((int)(find(syms.begin(), syms.end(), s) - syms.begin()));
            }
            comp.push_back(c);
        }
        double total = 0, yes = 0;
        for (unsigned long mask = 0; mask < (1UL << k); mask++) {
            bool kbTrue = true;
            for (const CRule& c : comp) {
                bool orVal = c.constTrue;
                for (int i : c.idx) if ((mask >> i) & 1UL) { orVal = true; break; }
                if (orVal != c.lhsVal) { kbTrue = false; break; }
            }
            if (!kbTrue) continue;
            int pop = __builtin_popcountl(mask);
            double w;
            if (type == 'P') w = pow(PIT_PROB, pop) * pow(1 - PIT_PROB, k - pop);
            else if (knownW) w = (pop == 0) ? 1.0 : 0.0;
            else w = (pop == 0) ? max(0, unknownCells - k) : (pop == 1 ? 1.0 : 0.0);
            total += w;
            if ((mask >> qi) & 1UL) yes += w;
        }
        return total > 0 ? yes / total : 0.5;
    }

    // risk of stepping into n = P(pit or wumpus there)  (pit and wumpus treated as independent)
    double riskOf(Pos n) const {
        double pp = probability(KnowledgeBase::sym('P', n));
        double pw = probability(KnowledgeBase::sym('W', n));
        return 1.0 - (1.0 - pp) * (1.0 - pw);
    }

    // the least risky square that is next to a visited square, not proven safe or dangerous
    bool chooseRisky(Pos& best, double& bestRisk, bool verbose) const {
        set<Pos> cand;
        for (const Pos& v : visited)
            for (Pos n : World::neighbors(v))
                if (!visited.count(n) && !safe.count(n) && !danger.count(n)) cand.insert(n);
        bestRisk = 2.0;
        for (const Pos& n : cand) {
            double r = riskOf(n);
            if (verbose) cout << "  risk of (" << n.x << "," << n.y << ") = " << fixed << setprecision(2) << r << "\n";
            if (r < bestRisk) { bestRisk = r; best = n; }
        }
        return !cand.empty();
    }

    // BFS over safe squares to the nearest safe square we have not visited yet
    // (or, if target is given, to that one square, which may be unsafe)

    bool pathToNextSafe(Pos from, vector<Dir>& path, const Pos* target = nullptr) const {
        map<Pos, pair<Pos, Dir>> parent;
        set<Pos> seen{from};
        queue<Pos> q;
        q.push(from);
        while (!q.empty()) {
            Pos cur = q.front(); q.pop();
            bool goal = target ? (cur == *target) : !visited.count(cur);
            if (goal) {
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
                bool allowed = safe.count(n) || (target && n == *target);
                if (!World::inBounds(n) || !allowed || seen.count(n)) continue;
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
            if (!pathToNextSafe(w.agentPos(), path)) {
                // no provably safe square left
                if (maxRisk <= 0) { res.reason = "no safe unvisited square left"; break; }
                Pos target{0, 0};
                double risk = 2.0;
                if (!chooseRisky(target, risk, verbose) || risk > maxRisk) {
                    res.reason = "every unknown square is riskier than the limit";
                    break;
                }
                if (!pathToNextSafe(w.agentPos(), path, &target)) { res.reason = "no path"; break; }
                res.risky++;
                if (verbose) cout << "  no safe square: taking a RISK on (" << target.x << "," << target.y
                                  << ") with risk " << fixed << setprecision(2) << risk << "\n";
            }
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
        res.resSteps = kb.resolutionSteps;
        if (res.won) res.reason = "found the gold";
        if (res.died) res.reason = "died";
        return res;
    }
};


//  TESTS  (both students)

    static int failed = 0;

void check(bool cond, const string& name) {
    cout << (cond ? "[PASS] " : "[FAIL] ") << name << "\n";
    if (!cond) failed++;
}

int runTests() {
    // Week 13 tests (environment + KB skeleton)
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
    //  Week 2: Model Checking 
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
    kb2.tellPercept({1, 1}, br);        // breeze at start
    check(!kb2.entails("P_1_2", false) && !kb2.entails("P_1_2", true), "MC: breeze at (1,1) => (1,2) unknown");
    kb2.tell("P_2_1", false);
    check(kb2.entails("P_1_2", true), "MC: breeze + no pit (2,1) => pit at (1,2)");

    // Week 2: Agent 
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

    // Week 15 tests 
    {
        KnowledgeBase k1;
        k1.addWumpusRules();
        k1.tellPercept({1, 1}, Percept());
        check(k1.entailsResolution("P_1_2", false), "Resolution: no breeze at (1,1) => no pit at (1,2)");
        check(k1.entailsResolution("W_2_1", false), "Resolution: no stench at (1,1) => no wumpus at (2,1)");
        check(!k1.entailsResolution("P_2_2", false) && !k1.entailsResolution("P_2_2", true),
              "Resolution: (2,2) pit is still unknown");
        KnowledgeBase k2;
        k2.addWumpusRules();
        Percept b; b.breeze = true;
        k2.tellPercept({1, 1}, b);
        k2.tell("P_2_1", false);
        check(k2.entailsResolution("P_1_2", true), "Resolution: breeze + no pit (2,1) => pit at (1,2)");

        // Resolution and Model Checking must always give the same answer
        int queries = 0, disagree = 0;
        for (unsigned sd = 1; sd <= 40; sd++) {
            World g; g.generate(sd);
            Agent ag;
            ag.run(g, false);
            for (int x = 1; x <= World::N; x++)
                for (int y = 1; y <= World::N; y++)
                    for (char t : {'P', 'W'})
                        for (bool v : {false, true}) {
                            string q = KnowledgeBase::sym(t, {x, y});
                            queries++;
                            if (ag.kb.entails(q, v) != ag.kb.entailsResolution(q, v)) disagree++;
                        }
        }
        check(disagree == 0, "Resolution and Model Checking agree on " + to_string(queries) + " queries");

        // probabilities by model counting
        Agent pa;
        pa.perceive({1, 1}, b);   // breeze at the start
        check(fabs(pa.probability("P_1_2") - 0.5556) < 0.01, "P(pit at (1,2) | breeze at start) = 0.56");
        check(pa.probability("P_1_1") == 0.0, "P(pit at (1,1)) = 0 (start square)");
        check(fabs(pa.riskOf({1, 2}) - 0.5556) < 0.05, "risk of (1,2) is about 0.56");

        // decision making: risk-taking agent
        int wins0 = 0, wins5 = 0, deaths0 = 0, deaths5 = 0, n = 60;
        for (unsigned sd = 1; sd <= (unsigned)n; sd++) {
            World g0; g0.generate(sd);
            Agent a0(Method::ModelChecking, 0.0);
            Result r0 = a0.run(g0, false);
            World g5; g5.generate(sd);
            Agent a5(Method::ModelChecking, 0.5);
            Result r5 = a5.run(g5, false);
            wins0 += r0.won; deaths0 += r0.died;
            wins5 += r5.won; deaths5 += r5.died;
        }
        check(deaths0 == 0, "agent that never risks: 0 deaths in " + to_string(n) + " worlds");
        check(wins5 > wins0, "agent that risks (<=50%) finds the gold more often (" +
              to_string(wins5) + " vs " + to_string(wins0) + " of " + to_string(n) + ")");
        cout << "      (risk-taking agent died in " << deaths5 << " of " << n << " worlds)\n";
    }

    cout << (failed == 0 ? "\nALL TESTS PASSED\n" : "\nSOME TESTS FAILED\n");
    return failed;
}


//  COMPARISON  (Week 15): Model Checking vs Resolution, risk limits

void runBench(int N) {
    struct Cfg { string name; Method m; double risk; };
    vector<Cfg> cfgs = {
        {"MC,  no risk   ", Method::ModelChecking, 0.0},
        {"Res, no risk   ", Method::Resolution,    0.0},
        {"MC,  risk<=0.30", Method::ModelChecking, 0.3},
        {"MC,  risk<=0.50", Method::ModelChecking, 0.5},
        {"MC,  risk<=0.70", Method::ModelChecking, 0.7},
    };
    cout << "Comparison on " << N << " random worlds (seeds 1.." << N << ")\n\n";
    cout << left << setw(17) << "Strategy" << right << setw(6) << "wins" << setw(8) << "deaths"
         << setw(7) << "stuck" << setw(10) << "avg score" << setw(12) << "models" << setw(12) << "res.steps"
         << setw(10) << "time ms" << "\n";
    vector<vector<int>> scores;
    for (const Cfg& c : cfgs) {
        int wins = 0, deaths = 0, stuck = 0;
        long long scoreSum = 0;
        unsigned long long models = 0, steps = 0;
        vector<int> sc;
        auto t0 = chrono::steady_clock::now();
        for (int seed = 1; seed <= N; seed++) {
            World w; w.generate(seed);
            Agent a(c.m, c.risk);
            Result r = a.run(w, false);
            wins += r.won; deaths += r.died;
            if (!r.won && !r.died) stuck++;
            scoreSum += r.score; models += r.models; steps += r.resSteps;
            sc.push_back(r.score);
        }
        double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
        scores.push_back(sc);
        cout << left << setw(17) << c.name << right << setw(6) << wins << setw(8) << deaths << setw(7) << stuck
             << setw(10) << fixed << setprecision(1) << (double)scoreSum / N
             << setw(12) << models << setw(12) << steps << setw(10) << setprecision(1) << ms << "\n";
    }
    cout << "\nMC and Resolution made identical decisions: " << (scores[0] == scores[1] ? "yes" : "NO") << "\n";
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

    if (mode == "bench") { runBench(argc > 2 ? stoi(argv[2]) : 100); return 0; }

    if (mode == "auto") {                      // the agent plays by itself
        unsigned seed = (argc > 2) ? stoul(argv[2]) : random_device{}();
        Method method = (argc > 3 && string(argv[3]) == "res") ? Method::Resolution : Method::ModelChecking;
        double risk = (argc > 4) ? stod(argv[4]) : 0.0;
        World w; w.generate(seed);
        cout << "Wumpus World (seed " << seed << ") - the agent plays alone\n";
        w.print();
        cout << "\n";
        Agent agent(method, risk);
        auto t0 = chrono::steady_clock::now();
        Result r = agent.run(w, true);
        double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
        w.print();
        cout << "\nResult: " << r.reason << " | moves=" << r.moves << " score=" << r.score
             << " | models checked=" << r.models << " | resolution steps=" << r.resSteps
             << " | risks taken=" << r.risky << " | time=" << ms << " ms\n";
        return 0;
    }

    // manual play (Week 13)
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