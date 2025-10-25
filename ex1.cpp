#include <iostream>
#include <vector>
#include <random>
#include <chrono>

// ---------------------------
// 1.1  Initialisation de l’état
// ---------------------------
std::vector<int> init_state(size_t size, bool randomize = false) {
    std::vector<int> state(size, 0);
    if (randomize) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, 1);
        for (size_t i = 0; i < size; ++i)
            state[i] = dist(gen);
    } else {
        // Exemple : une cellule vivante au centre
        state[size / 2] = 1;
    }
    return state;
}

// ---------------------------
// 1.2  Application de la règle d’évolution
// ---------------------------
std::vector<int> evolve(const std::vector<int>& state, uint32_t rule) {
    size_t n = state.size();
    std::vector<int> new_state(n, 0);
    for (size_t i = 0; i < n; ++i) {
        int left  = state[(i == 0) ? n - 1 : i - 1];
        int mid   = state[i];
        int right = state[(i == n - 1) ? 0 : i + 1];
        int pattern = (left << 2) | (mid << 1) | right; // pattern binaire
        new_state[i] = (rule >> pattern) & 1;
    }
    return new_state;
}

// ---------------------------
//  Fonction d’affichage
// ---------------------------
void print_state(const std::vector<int>& state) {
    for (int bit : state)
        std::cout << (bit ? "█" : " ");
    std::cout << std::endl;
}

// ---------------------------
// 1.3  Vérification : test d’un petit état
// ---------------------------
void test_rule(uint32_t rule, int steps, size_t size) {
    std::cout << "\n=== Test de la règle " << rule << " ===" << std::endl;
    auto state = init_state(size, false);

    for (int step = 0; step < steps; ++step) {
        print_state(state);
        state = evolve(state, rule);
    }
}

int main() {
    using namespace std::chrono;

    size_t size = 41;   // nombre de cellules
    int steps = 20;     // nombre d’itérations

    auto start = high_resolution_clock::now();
    test_rule(30, steps, size);   // Rule 30
    test_rule(90, steps, size);   // Rule 90
    test_rule(110, steps, size);  // Rule 110
    auto end = high_resolution_clock::now();

    std::cout << "\nDurée totale : "
              << duration_cast<milliseconds>(end - start).count()
              << " ms" << std::endl;

    return 0;
}
