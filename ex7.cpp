#include <iostream>
#include <vector>
#include <bitset>
#include <string>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <cstdint>
#include <algorithm>

// === Fonctions automates (déjà connues) ===
std::vector<int> text_to_bits(const std::string& s){
    std::vector<int> bits;
    for(unsigned char c : s){
        std::bitset<8> b(c);
        for(int i=7;i>=0;--i) bits.push_back(b[i]);
    }
    return bits;
}

std::vector<int> evolve(const std::vector<int>& st, uint32_t rule){
    size_t n = st.size();
    std::vector<int> next(n,0);
    for(size_t i=0;i<n;++i){
        int l = st[(i==0)?n-1:i-1];
        int m = st[i];
        int r = st[(i==n-1)?0:i+1];
        int pat = (l<<2)|(m<<1)|r;
        next[i] = (rule >> pat) & 1;
    }
    return next;
}

std::string ac_hash(const std::string& input, uint32_t rule, size_t steps){
    auto state = text_to_bits(input);
    while(state.size()<256) state.insert(state.end(), state.begin(), state.end());
    for(size_t i=0;i<steps;++i) state = evolve(state, rule);
    std::vector<int> bits(256,0);
    for(size_t i=0;i<state.size();++i) bits[i%256]^=state[i];
    std::stringstream ss;
    for(int i=0;i<256;i+=4){
        int n=(bits[i]<<3)|(bits[i+1]<<2)|(bits[i+2]<<1)|bits[i+3];
        ss<<std::hex<<n;
    }
    return ss.str();
}

// === Conversion hex → binaire ===
std::string hex_to_bin(const std::string& hex){
    std::string bin;
    for(char c:hex){
        int v=(c>='0'&&c<='9')?c-'0':10+(tolower(c)-'a');
        for(int i=3;i>=0;--i) bin += ((v>>i)&1)?'1':'0';
    }
    return bin;
}

// === Comparaison de deux hashs ===
double bit_difference(const std::string& h1, const std::string& h2){
    std::string b1 = hex_to_bin(h1);
    std::string b2 = hex_to_bin(h2);
    int diff = 0;
    for(size_t i=0;i<b1.size();++i) if(b1[i]!=b2[i]) diff++;
    return 100.0*diff/b1.size();
}

// === Test des 3 règles ===
void test_rules(){
    std::string message = "BLOCKCHAIN_AC_HASH_TEST";
    size_t steps = 100;
    uint32_t rules[3] = {30,90,110};
    std::string hashes[3];
    double times[3];

    std::cout << "=== Comparaison des règles 30, 90, 110 ===\n";

    for(int i=0;i<3;i++){
        auto start = std::chrono::high_resolution_clock::now();
        hashes[i] = ac_hash(message, rules[i], steps);
        auto end = std::chrono::high_resolution_clock::now();
        times[i] = std::chrono::duration<double>(end - start).count();

        std::cout << "Rule " << rules[i] << " → Hash: " << hashes[i].substr(0,32)
                  << "...  (" << std::fixed << std::setprecision(4)
                  << times[i] << " s)\n";
    }

    std::cout << "\n=== Différences entre les règles ===\n";
    std::cout << "30 vs 90 : " << bit_difference(hashes[0], hashes[1]) << "% bits différents\n";
    std::cout << "30 vs 110: " << bit_difference(hashes[0], hashes[2]) << "% bits différents\n";
    std::cout << "90 vs 110: " << bit_difference(hashes[1], hashes[2]) << "% bits différents\n";

    // Résumé du temps
    double minTime = *std::min_element(times, times+3);
    int fastest = std::distance(times, std::min_element(times, times+3));
    std::cout << "\nRègle la plus rapide : Rule " << rules[fastest]
              << " (" << times[fastest] << " s)\n";
}

int main(){
    test_rules();
    return 0;
}
