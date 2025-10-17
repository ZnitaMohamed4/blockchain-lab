// merkle.cpp
#include <openssl/sha.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
using namespace std;

string sha256_hex(const string &input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char*)input.c_str(), input.size(), hash);
    stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i)
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    return ss.str();
}

// Construit la racine de Merkle et retourne l'arbre par niveaux (niveau 0 = feuilles)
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
                // duplique la dernière si impair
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

// génère une preuve de Merkle pour la tx d'index idx
vector<pair<string,bool>> get_merkle_proof(const vector<vector<string>>& tree, size_t idx) {
    vector<pair<string,bool>> proof; // pair(hash, isLeftSibling)
    size_t index = idx;
    for (size_t level = 0; level + 1 < tree.size(); ++level) {
        const auto &layer = tree[level];
        size_t siblingIndex = (index % 2 == 0) ? index + 1 : index - 1;
        bool hasSibling = siblingIndex < layer.size();
        string siblingHash = hasSibling ? layer[siblingIndex] : layer[index]; // duplicate if absent
        bool siblingIsLeft = (siblingIndex < index);
        proof.push_back({siblingHash, siblingIsLeft});
        index /= 2;
    }
    return proof;
}

// vérifie la preuve : tx -> root
bool verify_merkle_proof(const string &tx, const vector<pair<string,bool>>& proof, const string &root) {
    string hash = sha256_hex(tx);
    for (const auto &p : proof) {
        string sibling = p.first;
        bool siblingIsLeft = p.second;
        if (siblingIsLeft) {
            hash = sha256_hex(sibling + hash);
        } else {
            hash = sha256_hex(hash + sibling);
        }
    }
    return hash == root;
}

int main() {
    vector<string> txs = {
        "Alice->Bob:5",
        "Charlie->Dave:2",
        "Eve->Frank:1",
        "Gina->Henry:3",
        "Ivan->Judy:7"
    };

    cout << "Transactions:\n";
    for (size_t i=0;i<txs.size();++i) cout << i << " : " << txs[i] << "\n";

    auto tree = build_merkle_tree(txs);
    cout << "\nFeuilles (hashes des transactions):\n";
    for (auto &h : tree[0]) cout << h << "\n";

    cout << "\nMerkle Root: " << merkle_root(tree) << "\n\n";

    // Exemple : preuve pour la tx index 1 (Charlie->Dave)
    size_t idx = 1;
    auto proof = get_merkle_proof(tree, idx);
    cout << "Preuve Merkle pour l'index " << idx << " ("<<txs[idx]<<"):\n";
    for (size_t i=0;i<proof.size();++i) {
        cout << i << ": " << (proof[i].second ? "sibling_left " : "sibling_right ") << proof[i].first << "\n";
    }

    bool ok = verify_merkle_proof(txs[idx], proof, merkle_root(tree));
    cout << "\nVerification: " << (ok ? "OK" : "FAILED") << "\n";

    return 0;
}
