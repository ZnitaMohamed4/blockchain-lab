// pow.cpp
#include <openssl/sha.h>
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <vector>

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

struct Block {
    int index;
    string prevHash;
    string data;
    uint64_t nonce;
    string hash;
    string timestamp;
    Block(int idx, const string &prev, const string &d) : index(idx), prevHash(prev), data(d), nonce(0) {
        auto now = chrono::system_clock::to_time_t(chrono::system_clock::now());
        stringstream ss; ss << now;
        timestamp = ss.str();
        hash = calculateHash();
    }
    string calculateHash() const {
        stringstream ss;
        ss << index << prevHash << timestamp << data << nonce;
        return sha256_hex(ss.str());
    }
    void mine(int difficulty) {
        string target(difficulty, '0');
        nonce = 0;
        while (true) {
            hash = calculateHash();
            if (hash.substr(0, difficulty) == target) break;
            ++nonce;
        }
    }
};

int main() {
    cout << "=== Mini Proof of Work demo ===\n";
    int difficulty;
    cout << "Entrez la difficulté (nombre de '0' hex en tête, ex: 1..6) : ";
    cin >> difficulty;

    vector<Block> chain;
    // bloc genesis
    chain.emplace_back(0, "0", "Genesis Block");

    // mine 3 blocs d'exemple
    for (int i=1;i<=3;++i) {
        Block b(i, chain.back().hash, "Transaction data " + to_string(i));
        auto t1 = steady_clock::now();
        b.mine(difficulty);
        auto t2 = steady_clock::now();
        chrono::duration<double> elapsed = t2 - t1;
        cout << "Minage bloc " << i << " -> hash: " << b.hash.substr(0, 64) << " nonce: " << b.nonce
             << " temps: " << elapsed.count() << "s\n";
        chain.push_back(b);
    }

    cout << "\nChaîne:\n";
    for (auto &b : chain) {
        cout << "Index: " << b.index << " prev: " << b.prevHash.substr(0,20) << " hash: " << b.hash.substr(0,20) << "\n";
    }

    return 0;
}
