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

// --- Conversion hex → binaire (pour comparer bit à bit)
std::string hex_to_bin(const std::string& hex){
    std::string bin;
    for(char c:hex){
        int v = (c>='0'&&c<='9')?c-'0':10+(tolower(c)-'a');
        for(int i=3;i>=0;--i) bin += ((v>>i)&1)?'1':'0';
    }
    return bin;
}

// --- Test avalanche : compare deux chaînes
void test_avalanche(const std::string& msg1, const std::string& msg2){
    uint32_t rule = 30;
    size_t steps = 100;
    std::string h1 = ac_hash(msg1, rule, steps);
    std::string h2 = ac_hash(msg2, rule, steps);

    std::string b1 = hex_to_bin(h1);
    std::string b2 = hex_to_bin(h2);

    int diff=0;
    for(size_t i=0;i<b1.size();++i)
        if(b1[i]!=b2[i]) diff++;

    double perc = 100.0*diff/b1.size();

    std::cout << "Message 1 : " << msg1 << "\nMessage 2 : " << msg2 << "\n";
    std::cout << "Hash 1 : " << h1 << "\nHash 2 : " << h2 << "\n";
    std::cout << "Bits différents : " << diff << "/" << b1.size()
              << "  (" << std::fixed << std::setprecision(2) << perc << "%)\n";
}

int main(){
    std::string msg1 = "HELLO_WORLD";
    std::string msg2 = "HELLO_WORLd"; // 1 bit différent (dernier caractère)
    test_avalanche(msg1, msg2);
    return 0;
}
