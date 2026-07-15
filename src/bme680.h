#pragma once

struct Bme680Reading {
    float temperature;    // °C
    float humidity;       // %
    float pressure;       // hPa
    float gas_kohm;       // kΩ
    float altitude;       // m (estimated from pressure)
    bool  ok;
};

void bme680_init();
void bme680_update();
const Bme680Reading& bme680_get();
