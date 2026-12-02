#include "gap.h"
#include "common.h"
#include "esp_bt.h" // teste para definir o TX Power no máximo (esp_ble_tx_power_set)

static void format_addr(char *addr_str, uint8_t addr_int[]);
static void adv_config(void);
static void adv_start(struct ble_gap_adv_params *adv_params);

static uint8_t own_addr_type;
static uint8_t addr_value[6] = {0};

// UUID (16 bytes) - ID único do projeto
// Gerado aleatoriameente: 47e64f89-1f74-4793-b55a-9675732b9742
// https://www.uuidtools.com/generate/v4
static const uint8_t beacon_uuid[16] = {0x47, 0xe6, 0x4f, 0x89, 0x1f, 0x74, 0x47, 0x93, 0xb5, 0x5a, 0x96, 0x75, 0x73, 0x2b, 0x97, 0x42};

/**
 * @brief Formata o endereço MAC do beacon em uma string legível.
 * 
 * @param addr_str Ponteiro para a string onde o endereço formatado será armazenado.
 * @param addr_int Array de bytes contendo o endereço MAC do beacon.
 * @return void
 */
inline static void format_addr(char *addr_str, uint8_t addr_int[])
{
    sprintf(addr_str, "%02X:%02X:%02X:%02X:%02X:%02X", addr_int[0], addr_int[1], addr_int[2], addr_int[3], addr_int[4], addr_int[5]);
}

/**
 * @brief Configura os parâmetros de publicação do beacon BLE.
 * 
 * @param void
 * @return void 
 */
static void adv_config(void)
{
    int rc = 0;
    esp_err_t err;
    struct ble_gap_adv_params adv_params = {0};
    //struct ble_hs_adv_fields adv_fields = {0};

    /// FUNÇÃO TESTE AQ !!!
    err = esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_P3); // ESP_PWR_LVL_P9 = 9dBm, ESP_PWR_LVL_P3 = 3dBm
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao mudar o poder de transmissão do beacon: %d", err);
        return;
    }

    // Monta o payload padrão de iBeacon
    rc = ble_ibeacon_set_adv_data(beacon_uuid, BEACON_MAJOR, BEACON_MINOR, POWER);
    if(rc != 0){
        ESP_LOGE(TAG, "Erro ao configurar os dados de publicação do beacon: %d", rc);
        return;
    }

    // Configura a resposta de scan apenos com o nome do dispositivo
    /*
    adv_fields.name = (uint8_t *)DEVICE_NAME;
    adv_fields.name_len = strlen(DEVICE_NAME);
    adv_fields.name_is_complete = 1;

    rc = ble_gap_adv_rsp_set_fields(&adv_fields);
    if (rc != 0){
        ESP_LOGE(TAG, "Erro ao configurar resposta de scan: %d", rc);
        return;
    }
    */

    // Configura os parâmetros de publicação
    adv_params.conn_mode = BLE_GAP_CONN_MODE_NON; // não conectável
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN; // descoberta geral

    // ref da biblioteca: #define BLE_GAP_ADV_ITVL_MS(t) ((t) * 1000 / BLE_HCI_ADV_ITVL)
    // BLE_HCI_ADV_ITVL = 625usec, então exemplo: para t = 100ms = 160 (slots de 625us) 
    adv_params.itvl_min = BLE_GAP_ADV_ITVL_MS(100); // 100ms
    adv_params.itvl_max = BLE_GAP_ADV_ITVL_MS(110); // 110ms


    adv_start(&adv_params);
}

/**
 * @brief Inicia a publicação do beacon BLE.
 * 
 * @param adv_params Ponteiro para os parâmetros de publicação.
 * @return void 
 */
static void adv_start(struct ble_gap_adv_params *adv_params)
{
    int rc = 0;

    // Inicia a publicação do beacon
    rc = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER, adv_params, NULL, NULL);
    if (rc != 0){
        ESP_LOGE(TAG, "Erro ao iniciar a publicação do beacon: %d", rc);
        return;
    }

    ESP_LOGI(TAG, "Publicação do beacon iniciada!");
}

void adv_init(void){
    int rc = 0;
    char addr_str[18] = {0}; // para guardar o endereço MAC formatado (AA:BB:CC:DD:EE:FF\0)

    // Garante que existe um endereço MAC válido para o dispositivo
    rc = ble_hs_util_ensure_addr(0);
    if(rc != 0){
        ESP_LOGE(TAG, "Erro ao garantir o endereço do beacon: %d", rc);
        return;
    }

    // Descobre o endereço MAC válido (0 -> endereço público)
    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if(rc != 0){
        ESP_LOGE(TAG, "Erro ao descobrir o endereço do beacon: %d", rc);
        return;
    }
    
    // Obtém o endereço MAC
    rc = ble_hs_id_copy_addr(own_addr_type, addr_value, NULL);
    if(rc != 0){
        ESP_LOGE(TAG, "Erro ao copiar o endereço do beacon: %d", rc);
        return;
    }
    format_addr(addr_str, addr_value);
    ESP_LOGI(TAG, "Endereço MAC do beacon: %s", addr_str);
    
    // Configura e inicia a publicação do beacon
    adv_config();
}