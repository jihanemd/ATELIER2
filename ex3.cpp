// blockchain_ac.cpp
// Version pédagogique : blockchain avec 2 modes de hash (simulé SHA256 et AC_HASH)
// Pas d'OpenSSL requis -> utilisable sur la plupart des environnements

#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstdint>      // uint32_t
#include <bitset>
#include <functional>   // std::hash
#include <chrono>       // timings (si besoin)

// -------------------------------------------------------
// Simulated SHA256 (pour tests pédagogiques seulement)
// -------------------------------------------------------
// On génère 32 octets pseudo-unique à partir de std::hash en
// itérant avec des "salt" différents pour remplir 32 octets.
// Ceci produit une chaîne hex de 64 caractères.
// NE PAS UTILISER pour de la crypto réelle.
std::string simulated_sha256(const std::string &input) {
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');

    std::hash<std::string> hasher;
    // we will produce 32 bytes by hashing input + counter
    for (uint32_t i = 0; i < 8; ++i) { // 8 * 8 bytes = 64 hex chars (but size_t may be 8 bytes)
        size_t h = hasher(input + ":" + std::to_string(i));
        // write 8 bytes (16 hex chars) from size_t (portable-ish)
        // split size_t into bytes (big-endian for predictability)
        for (int b = sizeof(size_t)-1; b >= 0; --b) {
            uint8_t byte = (h >> (8*b)) & 0xFF;
            ss << std::setw(2) << static_cast<int>(byte);
        }
    }
    std::string hex = ss.str();
    // Ensure length 64 (if size_t smaller, pad/truncate)
    if (hex.size() < 64) hex += std::string(64 - hex.size(), '0');
    if (hex.size() > 64) hex = hex.substr(0, 64);
    return hex;
}

// -------------------------------------------------------
// Convertit une chaîne en vecteur de bits (MSB first par char)
// 'A' -> 01000001
// -------------------------------------------------------
std::vector<int> text_to_bits(const std::string &input) {
    std::vector<int> bits;
    for (unsigned char c : input) {
        std::bitset<8> b(c);
        for (int i = 7; i >= 0; --i) // MSB -> LSB
            bits.push_back(b[i]);
    }
    return bits;
}

// -------------------------------------------------------
// Evolve : applique la règle (r=1) sur l'état binaire
// rule est un entier 0..255 représentant la table 3->1
// pattern: left<<2 | mid<<1 | right
// -------------------------------------------------------
std::vector<int> evolve(const std::vector<int> &state, uint32_t rule) {
    size_t n = state.size();
    std::vector<int> new_state(n, 0);
    for (size_t i = 0; i < n; ++i) {
        int left  = state[(i == 0) ? n - 1 : i - 1];
        int mid   = state[i];
        int right = state[(i == n - 1) ? 0 : i + 1];
        int pattern = (left << 2) | (mid << 1) | right;
        new_state[i] = (rule >> pattern) & 1; // on extrait le bit de la règle
    }
    return new_state;
}

// -------------------------------------------------------
// ac_hash : transforme input -> hash hex (256 bits -> 64 hex chars)
// Méthode pédagogique :
// 1) text -> bits
// 2) étendre répétion si nécessaire jusqu'à >=256 bits
// 3) faire evoluer l'automate 'steps' fois
// 4) réduire par XOR mod 256 positions -> 256 bits
// 5) grouper 4 bits -> 1 hex digit => 64 hex chars
// -------------------------------------------------------
std::string ac_hash(const std::string &input, uint32_t rule, size_t steps) {
    // 1) conversion en bits
    std::vector<int> state = text_to_bits(input);

    // 2) étendre pour au moins 256 bits (par répétition simple)
    if (state.empty()) state.push_back(0); // éviter état vide
    while (state.size() < 256) {
        // double la taille en concaténant un clone (simple et rapide)
        state.insert(state.end(), state.begin(), state.end());
    }

    // 3) itérations de l'automate
    for (size_t s = 0; s < steps; ++s) {
        state = evolve(state, rule);
    }

    // 4) condenser en 256 bits par XOR circulaire
    std::vector<int> hash_bits(256, 0);
    for (size_t i = 0; i < state.size(); ++i) {
        hash_bits[i % 256] ^= state[i];
    }

    // 5) conversion bits -> hex (4 bits -> 1 hex)
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (int i = 0; i < 256; i += 4) {
        int nibble = (hash_bits[i] << 3)
                   | (hash_bits[i + 1] << 2)
                   | (hash_bits[i + 2] << 1)
                   | (hash_bits[i + 3] << 0);
        ss << std::setw(1) << nibble; // nibble 0..15 -> single hex digit (no upper-case)
    }
    std::string hex = ss.str();
    // ss wrote digits 0..15 as decimal; ensure they are represented as hex characters:
    // Above we mistakenly output decimal digits if we do << nibble with std::hex and setw(1).
    // To be robust: rebuild properly:
    std::ostringstream ss2;
    ss2 << std::hex << std::setfill('0');
    for (int i = 0; i < 256; i += 4) {
        int nibble = (hash_bits[i] << 3)
                   | (hash_bits[i + 1] << 2)
                   | (hash_bits[i + 2] << 1)
                   | (hash_bits[i + 3] << 0);
        ss2 << std::hex << std::nouppercase << (nibble & 0xF);
    }
    std::string final_hex = ss2.str();
    // final_hex length should be 64
    if (final_hex.size() < 64) final_hex += std::string(64 - final_hex.size(), '0');
    if (final_hex.size() > 64) final_hex = final_hex.substr(0, 64);

    return final_hex;
}

// -------------------------------------------------------
// Classe Block basique
// -------------------------------------------------------
class Block {
public:
    int index;
    std::string timestamp;
    std::string data;
    uint64_t nonce;
    std::string prevHash;
    std::string hash;
    std::string hashMode; // "SHA256" ou "AC_HASH"

    Block(int idx, const std::string &data_, const std::string &prevHash_, const std::string &mode)
        : index(idx), data(data_), prevHash(prevHash_), nonce(0), hashMode(mode) {
        timestamp = currentTime();
        hash = calculateHash();
    }

    static std::string currentTime() {
        std::time_t now = std::time(nullptr);
        std::tm *ptm = std::localtime(&now);
        char buffer[32];
        std::strftime(buffer, 32, "%Y-%m-%d %H:%M:%S", ptm);
        return std::string(buffer);
    }

    // Calcul du hash selon le mode choisi
    std::string calculateHash() const {
        std::string payload = std::to_string(index) + "|" + timestamp + "|" + data +
                              "|" + std::to_string(nonce) + "|" + prevHash;
        if (hashMode == "AC_HASH") {
            // exemple : rule 30, 100 steps (paramétrable selon besoin)
            return ac_hash(payload, 30u, 100u);
        } else {
            // SHA256 simulé
            return simulated_sha256(payload);
        }
    }

    // Minage (preuve de travail : hash commence par difficulty zéros hex)
    void mineBlock(int difficulty) {
        std::string target(difficulty, '0');
        do {
            ++nonce;
            hash = calculateHash();
        } while (hash.substr(0, static_cast<size_t>(difficulty)) != target);
        std::cout << "✅ Bloc miné #" << index << " : " << hash << std::endl;
    }
};

// -------------------------------------------------------
// Classe Blockchain simplifiée
// -------------------------------------------------------
class Blockchain {
private:
    std::vector<Block> chain;
    int difficulty;
    std::string mode;

public:
    Blockchain(int diff = 3, const std::string &mode_ = "SHA256")
        : difficulty(diff), mode(mode_) {
        chain.push_back(createGenesisBlock());
    }

    Block createGenesisBlock() {
        return Block(0, "Genesis Block", "0", mode);
    }

    Block getLatestBlock() const {
        return chain.back();
    }

    void addBlock(const std::string &data) {
        Block newBlock(static_cast<int>(chain.size()), data, getLatestBlock().hash, mode);
        std::cout << "\n⛏️  Minage du bloc " << newBlock.index << " (" << mode << ") ..." << std::endl;
        auto t0 = std::chrono::high_resolution_clock::now();
        newBlock.mineBlock(difficulty);
        auto t1 = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> dur = t1 - t0;
        std::cout << "   -> Temps de minage : " << dur.count() << " s" << std::endl;
        chain.push_back(newBlock);
    }

    void printChain() const {
        std::cout << "\n=== Blockchain (" << mode << ") ===\n";
        for (const auto &b : chain) {
            std::cout << "Bloc #" << b.index << " | hash(prefix) : " << b.hash.substr(0, 24) << "...\n";
        }
    }
};

// -------------------------------------------------------
// Programme principal : tests comparatifs
// -------------------------------------------------------
int main() {
    std::cout << "=== Test Blockchain (mode simulé SHA256) ===" << std::endl;
    Blockchain bc_sha(3, "SHA256");
    bc_sha.addBlock("Alice -> Bob : 10");
    bc_sha.addBlock("Carol -> Dave : 5");
    bc_sha.printChain();

    std::cout << "\n\n=== Test Blockchain (mode AC_HASH) ===" << std::endl;
    Blockchain bc_ac(3, "AC_HASH");
    bc_ac.addBlock("Alice -> Bob : 10");
    bc_ac.addBlock("Carol -> Dave : 5");
    bc_ac.printChain();

    // Test rapide de collision / différence entre deux messages proches
    std::cout << "\n\n=== Test d'AC Hash : effet avalanche (2 messages proches) ===" << std::endl;
    std::string m1 = "HELLO_WORLD";
    std::string m2 = "HELLo_WORLD"; // petite différence
    std::string h1 = ac_hash(m1, 30u, 100u);
    std::string h2 = ac_hash(m2, 30u, 100u);
    std::cout << "m1: " << m1 << " -> " << h1 << std::endl;
    std::cout << "m2: " << m2 << " -> " << h2 << std::endl;

    int diff_chars = 0;
    for (size_t i = 0; i < h1.size() && i < h2.size(); ++i)
        if (h1[i] != h2[i]) ++diff_chars;
    std::cout << "Différences hex digits : " << diff_chars << " / " << h1.size()
              << " -> " << (100.0 * diff_chars / h1.size()) << " %\n";

    return 0;
}
