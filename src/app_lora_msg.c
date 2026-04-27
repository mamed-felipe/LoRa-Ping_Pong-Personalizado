#include <string.h>
#include <stdbool.h>
#include <stdio.h> // Necessário para o snprintf

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "smtc_rac_api.h"
#include "app_lora_msg.h"
#include "radio_config.h"

#include "smtc_sw_platform_helper.h"
#include "smtc_modem_hal.h"

static const smtc_rac_scheduling_t ASAP = SMTC_RAC_ASAP_TRANSACTION;
static const smtc_rac_lora_syncword_t SYNC_WORD = LORA_PRIVATE_NETWORK_SYNCWORD;

typedef struct
{
    uint8_t radio_access_id;
    smtc_rac_context_t* transaction;
    bool tx_requested;
    uint32_t cycle_count; // Contador de ciclos
    uint8_t payload[APP_MAX_PAYLOAD_SIZE];
} app_lora_msg_ctx_t;

static app_lora_msg_ctx_t app_ctx = {
    .radio_access_id = 0,
    .transaction = NULL,
    .tx_requested = false,
    .cycle_count = 0,
    .payload = {0},
};

static void app_lora_msg_tx(const char* text, smtc_rac_scheduling_t scheduling, uint32_t delay_ms);
static void app_lora_msg_rx(smtc_rac_scheduling_t scheduling, uint32_t delay_ms);
static void post_lora_msg_callback(rp_status_t status);

void app_lora_msg_init(void)
{
    printk("APP INIT: PING-PONG com Contador [#]\r\n");

    app_ctx.radio_access_id = SMTC_SW_PLATFORM(smtc_rac_open_radio(RAC_HIGH_PRIORITY));
    app_ctx.transaction = smtc_rac_get_context(app_ctx.radio_access_id);

    app_ctx.transaction->smtc_rac_data_buffer_setup.tx_payload_buffer = app_ctx.payload;
    app_ctx.transaction->smtc_rac_data_buffer_setup.rx_payload_buffer = app_ctx.payload;
    app_ctx.transaction->smtc_rac_data_buffer_setup.size_of_tx_payload_buffer = sizeof(app_ctx.payload);
    app_ctx.transaction->smtc_rac_data_buffer_setup.size_of_rx_payload_buffer = sizeof(app_ctx.payload);

    app_ctx.transaction->modulation_type = SMTC_RAC_MODULATION_LORA;
    app_ctx.transaction->radio_params.lora.is_ranging_exchange = false;
    app_ctx.transaction->radio_params.lora.frequency_in_hz = RF_FREQ_IN_HZ;
    app_ctx.transaction->radio_params.lora.tx_power_in_dbm = TX_OUTPUT_POWER_DBM;
    app_ctx.transaction->radio_params.lora.sf = LORA_SPREADING_FACTOR;
    app_ctx.transaction->radio_params.lora.bw = LORA_BANDWIDTH;
    app_ctx.transaction->radio_params.lora.cr = LORA_CODING_RATE;
    app_ctx.transaction->radio_params.lora.preamble_len_in_symb = LORA_PREAMBLE_LENGTH;
    app_ctx.transaction->radio_params.lora.header_type = LORA_PKT_LEN_MODE;
    app_ctx.transaction->radio_params.lora.invert_iq_is_on = LORA_IQ;
    app_ctx.transaction->radio_params.lora.crc_is_on = LORA_CRC;
    app_ctx.transaction->radio_params.lora.sync_word = SYNC_WORD;
    app_ctx.transaction->radio_params.lora.max_rx_size = sizeof(app_ctx.payload);

    app_ctx.transaction->scheduler_config.callback_pre_radio_transaction = NULL;
    app_ctx.transaction->scheduler_config.callback_post_radio_transaction = post_lora_msg_callback;

    app_lora_msg_rx(ASAP, 0);
}

void app_lora_msg_on_button_press(void)
{
    app_ctx.cycle_count++; // Incrementa o número do PING
    app_ctx.tx_requested = true;
    printk("[BOTAO] Agendando PING #%u...\n", app_ctx.cycle_count);
}

static void app_lora_msg_tx(const char* text, smtc_rac_scheduling_t scheduling, uint32_t delay_ms)
{
    memset(app_ctx.payload, 0, sizeof(app_ctx.payload));
    strncpy(app_ctx.payload, text, sizeof(app_ctx.payload) - 1);

    uint8_t size = strlen(app_ctx.payload);
    app_ctx.transaction->radio_params.lora.is_tx = true;
    app_ctx.transaction->radio_params.lora.tx_size = size;

    app_ctx.transaction->scheduler_config.scheduling = scheduling;
    app_ctx.transaction->scheduler_config.start_time_ms = smtc_modem_hal_get_time_in_ms() + delay_ms;

    smtc_rac_submit_radio_transaction(app_ctx.radio_access_id);
}

static void app_lora_msg_rx(smtc_rac_scheduling_t scheduling, uint32_t delay_ms)
{
    memset(app_ctx.payload, 0, sizeof(app_ctx.payload));
    app_ctx.transaction->radio_params.lora.is_tx = false;
    app_ctx.transaction->radio_params.lora.rx_timeout_ms = 500; // Janela curta para ser responsivo

    app_ctx.transaction->scheduler_config.scheduling = scheduling;
    app_ctx.transaction->scheduler_config.start_time_ms = smtc_modem_hal_get_time_in_ms() + delay_ms;

    smtc_rac_submit_radio_transaction(app_ctx.radio_access_id);
}

static void post_lora_msg_callback(rp_status_t status)
{
    char temp_msg[32];

    // 1. Prioridade para o botão (Inicia o PING #x)
    if (app_ctx.tx_requested) {
        app_ctx.tx_requested = false;
        snprintf(temp_msg, sizeof(temp_msg), "PING #%u", app_ctx.cycle_count);
        printk("\n>>> ENVIANDO: %s <<<\n", temp_msg);
        app_lora_msg_tx(temp_msg, ASAP, 0);
        return;
    }

    switch (status)
    {
    case RP_STATUS_TX_DONE:
        app_lora_msg_rx(ASAP, 0);
        break;

    case RP_STATUS_RX_PACKET:
        printk("\n----------------------------------");
        printk("\nRECEBIDO: [%s]", (char*)app_ctx.payload);
        printk("\n----------------------------------\n");

        // Lógica de Resposta Inteligente:
        // Se receber PING #x, responde PONG #x
        if (strstr((char*)app_ctx.payload, "PING") != NULL) {
            // Extrai o número ou apenas substitui a palavra
            snprintf(temp_msg, sizeof(temp_msg), "PONG %s", &app_ctx.payload[5]); 
            printk("Respondendo: %s\n", temp_msg);
            app_lora_msg_tx(temp_msg, ASAP, 300);
        } 
        // Se receber PONG #x, encerra o ciclo
        else if (strstr((char*)app_ctx.payload, "PONG") != NULL) {
            printk("Sucesso! Resposta confirmada. Aguardando novo botao...\n");
            app_lora_msg_rx(ASAP, 0);
        }
        else {
            app_lora_msg_rx(ASAP, 0);
        }
        break;

    case RP_STATUS_RX_TIMEOUT:
    default:
        app_lora_msg_rx(ASAP, 0);
        break;
    }
}