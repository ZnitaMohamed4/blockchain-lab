#include <openssl/sha.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <random>
#include <ctime>

using namespace std;
using steady_clock = chrono::steady_clock;

// ============ SHA256 Utility ============
string sha256_hex(const string &input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char*)input.c_str(), input.size(), hash);
    stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i)
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    return ss.str();
}

// ============ Transaction Class ============
class Transaction {
public:
    string id;
    string sender;
    string receiver;
    double amount;

    Transaction(string i, string s, string r, double a) 
        : id(i), sender(s), receiver(r), amount(a) {}

    string toString() const {
        stringstream ss;
        ss << id << ":" << sender << "->" << receiver << ":" << amount;
        return ss.str();
    }
};

// ============ Merkle Tree Functions (from merkle.cpp) ============
vector<vector<string>> build_merkle_tree(const vector<string>& txs) {
    vector<vector<string>> tree;
    vector<string> level;
    for (auto &t : txs) level.push_back(sha256_hex(t));

    tree.push_back(level);
    while (level.size() > 1) {
        vector<string> next;
        for (size_t i = 0; i < level.size(); i += 2) {
            if (i + 1 < level.size()) {
                string combined = level[i] + level[i+1];
                next.push_back(sha256_hex(combined));
            } else {
                string combined = level[i] + level[i];
                next.push_back(sha256_hex(combined));
            }
        }
        tree.push_back(next);
        level = next;
    }
    return tree;
}

string merkle_root(const vector<vector<string>>& tree) {
    if (tree.empty() || tree.back().empty()) return "";
    return tree.back().front();
}

// ============ Validator (for PoS) ============
struct Validator {
    string name;
    uint64_t stake;
    Validator(string n, uint64_t s) : name(n), stake(s) {}
};

int select_validator(const vector<Validator>& validators) {
    uint64_t total = 0;
    for (auto &v: validators) total += v.stake;
    static random_device rd;
    static mt19937_64 gen(rd());
    uniform_int_distribution<uint64_t> dist(1, total);
    uint64_t r = dist(gen);
    uint64_t acc = 0;
    for (size_t i = 0; i < validators.size(); ++i) {
        acc += validators[i].stake;
        if (r <= acc) return i;
    }
    return validators.size() - 1;
}

// ============ Block Class ============
class Block {
public:
    int index;
    string timestamp;
    string prevHash;
    string merkleRoot;
    uint64_t nonce;
    string hash;
    string validatorName; // for PoS
    vector<Transaction> transactions;

    Block(int idx, const string &prev, const vector<Transaction> &txs) 
        : index(idx), prevHash(prev), nonce(0), validatorName(""), transactions(txs) {
        time_t now = time(nullptr);
        timestamp = to_string(now);
        
        // Calculate Merkle Root
        vector<string> txStrings;
        for (auto &t : transactions) txStrings.push_back(t.toString());
        if (txStrings.empty()) txStrings.push_back("empty");
        auto tree = build_merkle_tree(txStrings);
        merkleRoot = merkle_root(tree);
        
        hash = calculateHash();
    }

    string calculateHash() const {
        stringstream ss;
        ss << index << timestamp << prevHash << merkleRoot << nonce << validatorName;
        return sha256_hex(ss.str());
    }

    // PoW Mining
    void mineBlock(int difficulty) {
        string target(difficulty, '0');
        nonce = 0;
        while (true) {
            hash = calculateHash();
            if (hash.substr(0, difficulty) == target) break;
            ++nonce;
        }
    }

    // PoS Validation (no mining, just assign validator)
    void validateBlock(const string &validator) {
        validatorName = validator;
        hash = calculateHash();
    }

    void display() const {
        cout << "Block #" << index << "\n";
        cout << "  Timestamp: " << timestamp << "\n";
        cout << "  Prev Hash: " << prevHash.substr(0, 16) << "...\n";
        cout << "  Merkle Root: " << merkleRoot.substr(0, 16) << "...\n";
        cout << "  Nonce: " << nonce << "\n";
        if (!validatorName.empty()) cout << "  Validator: " << validatorName << "\n";
        cout << "  Hash: " << hash.substr(0, 16) << "...\n";
        cout << "  Transactions: " << transactions.size() << "\n";
    }
};

// ============ Blockchain Class ============
class Blockchain {
public:
    vector<Block> chain;
    int difficulty;
    vector<Validator> validators;

    Blockchain(int diff) : difficulty(diff) {
        // Genesis block
        vector<Transaction> genesisTxs = {Transaction("0", "System", "Genesis", 0)};
        chain.emplace_back(0, "0", genesisTxs);
    }

    void addBlockPoW(const vector<Transaction> &txs) {
        Block newBlock(chain.size(), chain.back().hash, txs);
        auto t1 = steady_clock::now();
        newBlock.mineBlock(difficulty);
        auto t2 = steady_clock::now();
        chrono::duration<double> elapsed = t2 - t1;
        
        chain.push_back(newBlock);
        cout << "\n[PoW] Block " << newBlock.index << " mined in " << elapsed.count() << "s\n";
        newBlock.display();
    }

    void addBlockPoS(const vector<Transaction> &txs) {
        Block newBlock(chain.size(), chain.back().hash, txs);
        auto t1 = steady_clock::now();
        
        int sel = select_validator(validators);
        newBlock.validateBlock(validators[sel].name);
        
        // Simulate validation work (minimal)
        for (volatile int i = 0; i < 100000; i++);
        
        auto t2 = steady_clock::now();
        chrono::duration<double> elapsed = t2 - t1;
        
        chain.push_back(newBlock);
        cout << "\n[PoS] Block " << newBlock.index << " validated by " 
             << validators[sel].name << " in " << elapsed.count() << "s\n";
        newBlock.display();
    }

    bool isValid() const {
        for (size_t i = 1; i < chain.size(); ++i) {
            const Block &current = chain[i];
            const Block &previous = chain[i-1];
            
            // Check hash integrity
            if (current.hash != current.calculateHash()) {
                cout << "Invalid hash at block " << i << "\n";
                return false;
            }
            
            // Check chain link
            if (current.prevHash != previous.hash) {
                cout << "Broken chain at block " << i << "\n";
                return false;
            }
        }
        return true;
    }

    void displayChain() const {
        cout << "\n========== BLOCKCHAIN ==========\n";
        for (const auto &block : chain) {
            block.display();
            cout << "---\n";
        }
        cout << "Blockchain valid: " << (isValid() ? "YES" : "NO") << "\n";
    }
};

// ============ Main Program ============
int main() {
    cout << "=== Mini Blockchain from Scratch ===\n\n";

    // Create blockchain with difficulty 4
    Blockchain bc(4);

    // Setup validators for PoS
    bc.validators = {
        {"Alice", 50},
        {"Bob", 30},
        {"Charlie", 20}
    };

    cout << "Validators:\n";
    for (auto &v : bc.validators) 
        cout << "  " << v.name << " (stake=" << v.stake << ")\n";

    // ============ Part 2: Add blocks with PoW ============
    cout << "\n\n========== PART 2: Proof of Work ==========\n";
    
    vector<Transaction> txs1 = {
        Transaction("1", "Alice", "Bob", 10.5),
        Transaction("2", "Charlie", "Dave", 3.2)
    };
    bc.addBlockPoW(txs1);

    vector<Transaction> txs2 = {
        Transaction("3", "Eve", "Frank", 7.8),
        Transaction("4", "Gina", "Henry", 2.1)
    };
    bc.addBlockPoW(txs2);

    // ============ Part 3: Add blocks with PoS ============
    cout << "\n\n========== PART 3: Proof of Stake ==========\n";

    vector<Transaction> txs3 = {
        Transaction("5", "Ivan", "Judy", 5.5),
        Transaction("6", "Karl", "Luna", 4.3)
    };
    bc.addBlockPoS(txs3);

    vector<Transaction> txs4 = {
        Transaction("7", "Mike", "Nina", 8.9),
        Transaction("8", "Oscar", "Pam", 1.7)
    };
    bc.addBlockPoS(txs4);

    // Display full chain
    bc.displayChain();

    // ============ Part 4: Comparative Analysis ============
    cout << "\n\n========== PART 4: Analyse Comparative ==========\n";
    cout << "Observations:\n";
    cout << "1. PoW blocks take significantly longer (mining required)\n";
    cout << "2. PoS blocks are near-instant (validator selection only)\n";
    cout << "3. PoW is more secure but energy-intensive\n";
    cout << "4. PoS is faster and eco-friendly but requires stake mechanism\n";
    cout << "5. Blockchain integrity: " << (bc.isValid() ? "VALID" : "INVALID") << "\n";

    return 0;
}