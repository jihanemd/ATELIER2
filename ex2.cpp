#include <iostream>
#include <vector>
#include <string>
#include <bitset>
#include <sstream>
#include <iomanip>
#include <cstdint>


// ============================================================================
// 🔹 1. Conversion du texte d'entrée en bits
// ============================================================================
// Chaque caractère ASCII (8 bits) est converti en un vecteur binaire.
// Exemple : 'A' -> 01000001
std::vector<int> text_to_bits(const std::string& input) {
    std::vector<int> bits;
    for (unsigned char c : input) {
        std::bitset<8> b(c);
        for (int i = 7; i >= 0; --i)
            bits.push_back(b[i]);
    }
    return bits;
}

// ============================================================================
// 🔹 2. Fonction evolve() : évolution d’un automate cellulaire selon une règle
// ============================================================================
std::vector<int> evolve(const std::vector<int>& state, uint32_t rule) {
    size_t n = state.size();
    std::vector<int> new_state(n, 0);
    for (size_t i = 0; i < n; ++i) {
        int left  = state[(i == 0) ? n - 1 : i - 1];
        int mid   = state[i];
        int right = state[(i == n - 1) ? 0 : i + 1];
        int pattern = (left << 2) | (mid << 1) | right; // ex: 111 -> 7, 000 -> 0
        new_state[i] = (rule >> pattern) & 1;
    }
    return new_state;
}

// ============================================================================
// 🔹 3. Fonction principale ac_hash()
// ============================================================================
// Étapes :
//   1️⃣ Convertir le texte en bits
//   2️⃣ Faire évoluer l’automate pendant `steps` itérations
//   3️⃣ Combiner tous les états pour obtenir un hash de 256 bits
// ============================================================================
std::string ac_hash(const std::string& input, uint32_t rule, size_t steps) {
    // 1. Conversion du texte en bits
    std::vector<int> state = text_to_bits(input);

    // 2. Étendre à 256 bits minimum pour la stabilité
    while (state.size() < 256)
        state.insert(state.end(), state.begin(), state.end());

    // 3. Évolution sur plusieurs étapes
    for (size_t i = 0; i < steps; ++i)
        state = evolve(state, rule);

    // 4. Combinaison finale (XOR entre positions séparées)
    std::vector<int> hash_bits(256, 0);
    for (size_t i = 0; i < state.size(); ++i)
        hash_bits[i % 256] ^= state[i];

    // 5. Conversion binaire → hexadécimale
    std::stringstream ss;
    for (int i = 0; i < 256; i += 4) {
        int nibble = (hash_bits[i] << 3) | (hash_bits[i + 1] << 2)
                   | (hash_bits[i + 2] << 1) | hash_bits[i + 3];
        ss << std::hex << nibble;
    }
    return ss.str();
}

// ============================================================================
// 🔹 4. Fonction de test : comparer deux entrées
// ============================================================================
void test_ac_hash() {
    std::string msg1 = "HELLO";
    std::string msg2 = "HELLo"; // différence d’un seul bit (dernier caractère)
    uint32_t rule = 30;  // Rule 30 (chaotique)
    size_t steps = 100;  // nombre d’itérations

    std::cout << "\n=== Test de la fonction ac_hash() ===" << std::endl;
    std::string hash1 = ac_hash(msg1, rule, steps);
    std::string hash2 = ac_hash(msg2, rule, steps);

    std::cout << "Message 1 : " << msg1 << std::endl;
    std::cout << "Hash 1    : " << hash1 << std::endl << std::endl;
    std::cout << "Message 2 : " << msg2 << std::endl;
    std::cout << "Hash 2    : " << hash2 << std::endl << std::endl;

    // Vérification de la différence
    int diff_bits = 0;
    for (size_t i = 0; i < hash1.size(); ++i)
        if (hash1[i] != hash2[i])
            diff_bits++;

    std::cout << "➡️ Nombre de caractères différents : " << diff_bits << std::endl;
    std::cout << "➡️ Pourcentage de différence ≈ "
              << (100.0 * diff_bits / hash1.size()) << " %" << std::endl;
}

// ============================================================================
// 🔹 5. Programme principal
// ============================================================================
int main() {
    test_ac_hash();
    return 0;
}
