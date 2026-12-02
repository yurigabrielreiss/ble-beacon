#include "gap.h"
#include "common.h"

void ble_store_config_init(void);

static void on_stack_reset(int reason);
static void on_stack_sync(void);
static void nimble_host_config_init(void);
static void nimble_host_task(void *param);

/**
 * Chamado se a stack Bluetooth sofrer uma reinicialização inesperada.
 */ 
static void on_stack_reset(int reason) {
    ESP_LOGE(TAG, "NimBLE stack sofreu reset: %d", reason);
}

/**
 * Chamado quando a stack NimBLE conclui a sincronização com o hardware de RF.
 */
static void on_stack_sync(void) {
    ESP_LOGI(TAG, "Iniciando iBeacon...");
    adv_init();
}

/**
 * Configuração dos ponteiros de callback e persistência da stack.
 */
static void nimble_host_config_init(void) {
    /* Define os callbacks de sincronização e reset */
    ble_hs_cfg.reset_cb = on_stack_reset;
    ble_hs_cfg.sync_cb = on_stack_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    /* Inicializa armazenamento persistente do NimBLE (chaves/vínculos) */
    ble_store_config_init();
}

/**
 * Task dedicada à execução contínua do NimBLE em segundo plano.
 */
static void nimble_host_task(void *param) {
    ESP_LOGI(TAG, "Task NimBLE Host em execucao no FreeRTOS!");

    /* Roda o loop de processamento do NimBLE (só retorna se o NimBLE for parado) */
    nimble_port_run();

    /* Caso o NimBLE seja finalizado, limpa os recursos da task */
    nimble_port_freertos_deinit();
}

void app_main(void)
{
    esp_err_t ret = ESP_OK;

    ESP_LOGI(TAG, "Iniciando Firmware do Beacon BLE...");

    // Inicializa o NVS
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if(ret != ESP_OK){
        ESP_LOGE(TAG, "Erro ao inicializar o NVS: %d", ret);
        return;
    }

    // Inicializa as estruturas em memória da stack NimBLE
    ret = nimble_port_init();
    if(ret != ESP_OK){
        ESP_LOGE(TAG, "Erro ao inicializar o NimBLE: %d", ret);
        return;
    }

    // Inicializa a configuração da stack NimBLE
    nimble_host_config_init();

    // Cria a task dedicada à execução do NimBLE
    nimble_port_freertos_init(nimble_host_task);

    return;
}
