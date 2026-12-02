#ifndef GAP_H
#define GAP_H

#define TAG "NIMBLE_BEACON_3"
#define DEVICE_NAME "BEACON_3"

// Major (2 bytes) - Identificador do grupo de beacons
#define BEACON_MAJOR 1

// Minor (2 bytes) - Identificador individual do beacon
#define BEACON_MINOR 3

// Power (1 byte) - RSSI do sinal a 1 metro de distância
#define POWER -50

/**
 * @brief Inicializa o módulo GAP. 
 * 
 * @param void
 * @return void 
 */
void adv_init(void);

#endif // GAP_H