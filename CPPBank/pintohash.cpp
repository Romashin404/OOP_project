#include "pintohash.h"
#include <stdexcept>
#include <sodium.h>

std::string PinToHash::hashPIN(const std::string& pin) {
    char result[crypto_pwhash_STRBYTES]{};
    if (crypto_pwhash_str(result, pin.data(), pin.size(), crypto_pwhash_OPSLIMIT_INTERACTIVE, crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        throw std::runtime_error("Не удалось создать hash");
    }
    else {
        return std::string(result);
    }
}
bool PinToHash::verifyPIN(const std::string& pin, const std::string& hash) {
    return crypto_pwhash_str_verify(hash.c_str(), pin.data(), pin.size()) == 0;
}

