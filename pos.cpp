// pos.cpp
#include <openssl/sha.h>
#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <string>
#include <sstream>
#include <iomanip>

using namespace std;
using steady_clock = chrono::steady_clock;

string sha256_hex(const string &input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char*)input.c_str(), input.size(), hash);
    stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i)
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    return ss.str();
}

struct Validator {
    string name;
    uint64_t stake;
    Validator(string n, uint64_t s):name(n), stake(s){}
};

int select_validator(const vector<Validator>& validators) {
    uint64_t total = 0;
    for (auto &v: validators) total += v.stake;
    // tirage pondéré
    static random_device rd;
    static mt19937_64 gen(rd());
    uniform_int_distribution<uint64_t> dist(1, total);
    uint64_t r = dist(gen);
    uint64_t acc = 0;
    for (size_t i=0;i<validators.size();++i) {
        acc += validators[i].stake;
        if (r <= acc) return i;
    }
    return validators.size() - 1;
}

int main() {
    cout << "=== Proof of Stake demo (simplifié) ===\n";
    vector<Validator> vals = {
        {"Alice", 50},
        {"Bob", 30},
        {"Charlie", 20}
    };

    cout << "Validators and stakes:\n";
    for (auto &v : vals) cout << v.name << " stake=" << v.stake << "\n";

    // Simulation: proposer pour 10 tours
    int trials = 10;
    cout << "\nSélection des validateurs (10 tours):\n";
    vector<int> counts(vals.size(),0);
    for (int t=0;t<trials;++t) {
        int sel = select_validator(vals);
        cout << "Tour " << t << " -> " << vals[sel].name << "\n";
        counts[sel]++;
    }
    cout << "\nRésultat (sélection pondérée):\n";
    for (size_t i=0;i<vals.size();++i) {
        cout << vals[i].name << " sélectionné " << counts[i] << " fois\n";
    }

    // Mesure temps: PoW (courte) vs PoS (trivial)
    cout << "\nComparaison rapide de temps: (PoW mine d'un petit bloc difficulty=4)\n";
    // PoW rapide (fonction inline)
    auto pow_mine = [&] (int difficulty) {
        string target(difficulty,'0');
        uint64_t nonce = 0;
        string hash;
        auto t1 = steady_clock::now();
        while (true) {
            stringstream ss; ss << "data" << nonce;
            hash = sha256_hex(ss.str());
            if (hash.substr(0,difficulty) == target) break;
            ++nonce;
        }
        auto t2 = steady_clock::now();
        chrono::duration<double> elapsed = t2 - t1;
        return elapsed.count();
    };

    double t_pow = pow_mine(4); // difficulté modérée
    cout << "PoW (difficulty=4) time: " << t_pow << "s\n";

    // PoS validation simulation (trivial check + signature simulation)
    auto pos_validate = [&] () {
        auto t1 = steady_clock::now();
        // simule vérification et broadcast (léger)
        for (volatile int i=0;i<100000;i++); // petite charge CPU simulée
        auto t2 = steady_clock::now();
        chrono::duration<double> elapsed = t2 - t1;
        return elapsed.count();
    };

    double t_pos = pos_validate();
    cout << "PoS (simulation de validation) time: " << t_pos << "s\n";

    cout << "\nConclusion empirique: PoS nettement plus rapide dans cette simulation (dépend de l'implémentation).\n";
    return 0;
}
