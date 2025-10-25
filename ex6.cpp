#include <iostream>
#include <vector>
#include <bitset>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>

// --- Fonctions de l’automate cellulaire
std::vector<int> text_to_bits(const std::string& s){
    std::vector<int> bits;
    for (unsigned char c : s){
        std::bitset<8> b(c);
        for (int i=7;i>=0;--i) bits.push_back(b[i]);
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
        int n = (bits[i]<<3)|(bits[i+1]<<2)|(bits[i+2]<<1)|bits[i+3];
        ss<<std::hex<<n;
    }
    return ss.str();
}

// --- Conversion hex → binaire
std::string hex_to_bin(const std::string& hex){
    std::string bin;
    for(char c:hex){
        int v = (c>='0'&&c<='9')?c-'0':10+(tolower(c)-'a');
        for(int i=3;i>=0;--i) bin += ((v>>i)&1)?'1':'0';
    }
    return bin;
}

// --- Analyse de la distribution
void analyse_distribution(){
    uint32_t rule = 30;
    size_t steps = 100;
    const int nHashes = 500;  // nombre de hash (500*256 = 128000 bits)
    long long count1 = 0;
    long long total = 0;

    for(int i=0;i<nHashes;i++){
        std::string msg = "MSG_" + std::to_string(i);
        std::string h = ac_hash(msg, rule, steps);
        std::string bits = hex_to_bin(h);
        for(char b : bits){
            total++;
            if (b=='1') count1++;
        }
    }

    double ratio = 100.0 * count1 / total;
    std::cout << "Total bits : " << total << "\n";
    std::cout << "Bits à 1 : " << count1 << " (" << std::fixed << std::setprecision(2)
              << ratio << "%)\n";

    if (ratio > 48 && ratio < 52)
        std::cout << "✅ Distribution équilibrée (~50%)\n";
    else
        std::cout << "⚠️  Distribution biaisée\n";
}

int main(){
    analyse_distribution();
    return 0;
}
