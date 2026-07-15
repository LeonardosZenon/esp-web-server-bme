#pragma once
#include <stdint.h>

struct PinInfo {
    const char* capabilities;  // IOMUX / peripheral functions, nullptr if plain GPIO only
    const char* onboard;       // label of onboard component, nullptr if none
    const char* reserved;      // firmware-reserved purpose (from our code), nullptr if none
};

// Returns a populated PinInfo for a given GPIO number.
// All fields are nullptr for pins with no known roles.
PinInfo pin_get_info(int pin);
