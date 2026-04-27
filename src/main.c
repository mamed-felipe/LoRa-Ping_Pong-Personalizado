#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>

#include "app_lora_msg.h"
#include "smtc_sw_platform_helper.h"
#include "smtc_rac_api.h"

LOG_MODULE_REGISTER(usp, LOG_LEVEL_INF);

#define USER_BUTTON_NODE DT_ALIAS(smtc_user_button)

#if !DT_NODE_HAS_STATUS(USER_BUTTON_NODE, okay)
#error "Unsupported board: smtc-user-button devicetree alias is not defined"
#endif

static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET_OR(USER_BUTTON_NODE, gpios, {0});
static struct gpio_callback button_cb_data;
static volatile bool user_button_is_press = false;

void button_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
    ARG_UNUSED(dev);
    ARG_UNUSED(cb);
    ARG_UNUSED(pins);
    printk("BUTTON IRQ\r\n");
    user_button_is_press = true;
}

static int configure_user_button(void)
{
    int ret;

    printk("ETAPA A\r\n");

    if (!gpio_is_ready_dt(&button)) {
        printk("ERRO BUTTON READY\r\n");
        return 1;
    }

    ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
    if (ret != 0) {
        printk("ERRO CONFIG BUTTON\r\n");
        return 1;
    }

    ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        printk("ERRO IRQ BUTTON\r\n");
        return 1;
    }

    gpio_init_callback(&button_cb_data, button_pressed, BIT(button.pin));
    gpio_add_callback(button.port, &button_cb_data);

    printk("ETAPA B\r\n");
    return 0;
}

int main(void)
{
    printk("ETAPA 1\r\n");
    k_msleep(1000);

    if (configure_user_button() != 0) {
        printk("FALHA BOTAO\r\n");
        while (1) {
            k_msleep(1000);
        }
    }

    printk("ETAPA 2\r\n");
    k_msleep(1000);

    SMTC_SW_PLATFORM_INIT();
    printk("ETAPA 3\r\n");
    k_msleep(1000);

    smtc_rac_init();
    printk("ETAPA 4\r\n");
    k_msleep(1000);

    app_lora_msg_init();
    printk("ETAPA 6\r\n");
    k_msleep(1000);

    while (1)
    {
        if (user_button_is_press)
        {
            user_button_is_press = false;
            app_lora_msg_on_button_press();
        }
        
        // Remova ou comente o print da ETAPA 7
        // printk("ETAPA 7\r\n"); 
        
        k_msleep(100); // Sleep menor para o botão responder mais rápido
    }
}