#ifndef RADIO_CONFIG_H
#define RADIO_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

// Removi o include que estava dando erro. 
// As definições virão do smtc_rac_api.h que incluiremos primeiro no .c

#define RF_FREQ_IN_HZ            915000000
#define TX_OUTPUT_POWER_DBM      14

// Usando os nomes padrões da camada de abstração (RAL)
#define LORA_SPREADING_FACTOR    RAL_LORA_SF7
#define LORA_BANDWIDTH           RAL_LORA_BW_125_KHZ
#define LORA_CODING_RATE         RAL_LORA_CR_4_5
#define LORA_PREAMBLE_LENGTH     8
#define LORA_PKT_LEN_MODE        RAL_LORA_PKT_EXPLICIT
#define LORA_IQ                  false
#define LORA_CRC                 true
#define APP_MAX_PAYLOAD_SIZE     64

#endif