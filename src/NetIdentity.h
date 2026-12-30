#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <monocypher-ed25519.h>
#include <string>
namespace proof {
inline std::string nonce(){
    std::string s(32,0);
    if(BCryptGenRandom(nullptr,(PUCHAR)s.data(),32,BCRYPT_USE_SYSTEM_PREFERRED_RNG))return {};
    return s;
}
inline bool valid(const std::string& user){
    return user.size()>=3&&user.size()<=24&&user.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")==user.npos;
}
inline std::string hex(const unsigned char* p){
    std::string out;
    for(int i=0;i<32;i++){
        constexpr char digits[]="0123456789abcdef";
        out+=digits[p[i]>>4];out+=digits[p[i]&15];
    }
    return out;
}
inline std::string verify(const std::string& challenge,const std::string& response){
    if(challenge.size()!=32||response.size()<101||response.size()>221)return {};
    auto m="EDW login 3"+challenge+response.substr(96);
    auto p=(const uint8_t*)response.data();
    return crypto_ed25519_check(p+32,p,(const uint8_t*)m.data(),m.size())?std::string{}:hex(p);
}
struct Key {
    uint8_t secret[64]{},pub[32]{};
    std::string user;
    ~Key(){clear();}
    void clear(){SecureZeroMemory(secret,sizeof secret);SecureZeroMemory(pub,sizeof pub);user.clear();}
    bool open(std::string login,const std::string& password){
        clear();
        if(!valid(login)||password.size()<8||password.size()>512)return false;
        BCRYPT_ALG_HANDLE alg{};
        if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG))return false;
        auto salt="Eternal Darkness World account v1/"+login;
        uint8_t seed[32]{};
        auto rc=BCryptDeriveKeyPBKDF2(alg,(PUCHAR)password.data(),ULONG(password.size()),(PUCHAR)salt.data(),ULONG(salt.size()),600000,seed,32,0);
        BCryptCloseAlgorithmProvider(alg,0);
        if(rc){SecureZeroMemory(seed,32);return false;}
        crypto_ed25519_key_pair(secret,pub,seed);SecureZeroMemory(seed,32);
        user=login;return true;
    }
    std::string sign(const std::string& challenge,const std::string& name){
        if(challenge.size()!=32||user.empty())return {};
        auto payload=user+" "+name;
        auto msg="EDW login 3"+challenge+payload;
        std::string result((const char*)pub,32);result.resize(96);
        crypto_ed25519_sign((uint8_t*)result.data()+32,secret,(const uint8_t*)msg.data(),msg.size());
        return result+payload;
    }
};
}
