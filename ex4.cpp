#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <cstdint>
#include <bitset>
#include <functional>
#include <sstream>

// --- SHA256 simulé (portable, non-cryptographique)
std::string simulated_sha256(const std::string &input) {
    std::hash<std::string> h;
    size_t hv = h(input);
    std::ostringstream ss;
    ss << std::hex << std::setw(64) << std::setfill('0') << hv;
    return ss.str().substr(0, 64);
}

// --- Fonctions Automate Cellulaire
std::vector<int> text_to_bits(const std::string &input) {
    std::vector<int> bits;
    for (unsigned char c : input) {
        std::bitset<8> b(c);
        for (int i = 7; i >= 0; --i)
            bits.push_back(b[i]);
    }
    return bits;
}

std::vector<int> evolve(const std::vector<int> &state, uint32_t rule) {
    size_t n = state.size();
    std::vector<int> new_state(n);
    for (size_t i = 0; i < n; ++i) {
        int l = state[(i == 0) ? n - 1 : i - 1];
        int m = state[i];
        int r = state[(i == n - 1) ? 0 : i + 1];
        int pattern = (l << 2) | (m << 1) | r;
        new_state[i] = (rule >> pattern) & 1;
    }
    return new_state;
}

std::string ac_hash(const std::string &input, uint32_t rule, size_t steps) {
    auto state = text_to_bits(input);
    while (state.size() < 256)
        state.insert(state.end(), state.begin(), state.end());
    for (size_t i = 0; i < steps; ++i)
        state = evolve(state, rule);
    std::vector<int> bits(256);
    for (size_t i = 0; i < state.size(); ++i)
        bits[i % 256] ^= state[i];
    std::ostringstream ss;
    for (int i = 0; i < 256; i += 4) {
        int nib = (bits[i] << 3) | (bits[i+1] << 2) | (bits[i+2] << 1) | bits[i+3];
        ss << std::hex << nib;
    }
    return ss.str();
}

// --- Structure simplifiée de bloc
struct Block {
    int index;
    std::string data;
    std::string prevHash;
    uint64_t nonce = 0;
    std::string hash;
};

// --- Fonction de minage générique
uint64_t mine(Block &b, int diff, const std::string &mode) {
    std::string target(diff, '0');
    uint64_t iterations = 0;
    auto start = std::chrono::high_resolution_clock::now();

    do {
        iterations++;
        b.nonce++;
        if (mode == "AC_HASH")
            b.hash = ac_hash(b.data + std::to_string(b.nonce), 30, 100);
        else
            b.hash = simulated_sha256(b.data + std::to_string(b.nonce));
    } while (b.hash.substr(0, diff) != target);

    auto end = std::chrono::high_resolution_clock::now();
    double t = std::chrono::duration<double>(end - start).count();
    std::cout << "Bloc " << b.index << " miné (" << mode << ") en "
              << std::fixed << std::setprecision(3) << t
              << " s après " << iterations << " itérations\n";
    return iterations;
}

// --- Fonction de test comparative
void compare_algos(int nBlocks, int diff) {
    double totalTimeSHA = 0, totalTimeAC = 0;
    uint64_t totalIterSHA = 0, totalIterAC = 0;

    for (int i = 1; i <= nBlocks; ++i) {
        Block b1{i, "Bloc " + std::to_string(i), "0"};
        Block b2{i, "Bloc " + std::to_string(i), "0"};

        auto t1 = std::chrono::high_resolution_clock::now();
        totalIterSHA += mine(b1, diff, "SHA256");
        auto t2 = std::chrono::high_resolution_clock::now();

        auto t3 = std::chrono::high_resolution_clock::now();
        totalIterAC += mine(b2, diff, "AC_HASH");
        auto t4 = std::chrono::high_resolution_clock::now();

        totalTimeSHA += std::chrono::duration<double>(t2 - t1).count();
        totalTimeAC  += std::chrono::duration<double>(t4 - t3).count();
    }

    std::cout << "\n=== Résumé comparatif sur " << nBlocks << " blocs ===\n";
    std::cout << std::setw(12) << "Méthode" << std::setw(20) << "Temps moyen (s)"
              << std::setw(25) << "Itérations moyennes\n";
    std::cout << std::string(60, '-') << "\n";
    std::cout << std::setw(12) << "SHA256" << std::setw(20)
              << totalTimeSHA / nBlocks << std::setw(25)
              << totalIterSHA / nBlocks << "\n";
    std::cout << std::setw(12) << "AC_HASH" << std::setw(20)
              << totalTimeAC / nBlocks << std::setw(25)
              << totalIterAC / nBlocks << "\n";
}

int main() {
    compare_algos(10, 3);  // 10 blocs, difficulté 3
    return 0;
}
