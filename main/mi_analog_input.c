#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h" // Librería moderna para ADC en ESP-IDF
#include "driver/ledc.h"         // Librería para control de PWM (LEDC) en ESP-IDF
#include "esp_err.h"             // Manejo de errores en ESP-IDF

// Configuración de Entrada Analógica (ADC)
#define EJEMPLO_ADC_GPIO ADC_CHANNEL_4 // Canal ADC para el ESP32-C6 (GPIO 4)
#define ADC_ATTEN        ADC_ATTEN_DB_12 // Rango de voltaje (0V a ~3.3V)

// Configuración de Salida Analógica / PWM (LEDC)
#define LEDC_OUTPUT_IO   (2)                 // Pin GPIO donde se conecta el LED (GPIO 2)
#define LEDC_CHANNEL     LEDC_CHANNEL_0      // Canal 0 de PWM
#define LEDC_MODE        LEDC_LOW_SPEED_MODE // Modo de velocidad para ESP32-C6
#define LEDC_TIMER       LEDC_TIMER_0        // Temporizador 0 asignado al PWM
#define LEDC_DUTY_RES    LEDC_TIMER_12_BIT   // Resolución de 12 bits (0 - 4095) igual que el ADC
#define LEDC_FREQUENCY   (5000)              // Frecuencia PWM de 5 kHz

void app_main(void) {
    // 1. Configurar el temporizador y canal PWM (LEDC) para la salida analógica (LED)
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_MODE,
        .timer_num        = LEDC_TIMER,
        .duty_resolution  = LEDC_DUTY_RES,
        .freq_hz          = LEDC_FREQUENCY,
        .clk_cfg          = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_MODE,
        .channel        = LEDC_CHANNEL,
        .timer_sel      = LEDC_TIMER,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = LEDC_OUTPUT_IO,
        .duty           = 0, // Inicia con el LED apagado (0%)
        .hpoint         = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));

    // 2. Configurar la unidad ADC (ADC1)
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .clk_src = 0, // 0 asigna el reloj por defecto
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    // 3. Configurar el canal analógico (Atenuación y resolución default de 12 bits)
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT, // Resolución por defecto de 12 bits (0 - 4095)
        .atten = ADC_ATTEN,               // Rango de voltaje para ESP-IDF v6 (0V a ~3.3V)
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, EJEMPLO_ADC_GPIO, &config));

    int raw_value = 0;

    while (1) {
        // 4. Leer el valor analógico del potenciómetro (0 - 4095)
        ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, EJEMPLO_ADC_GPIO, &raw_value));

        // 5. Enviar la lectura analógica como señal de salida PWM para regular el brillo del LED
        // Como tanto el ADC como el PWM tienen 12 bits de resolución (0 - 4095), el valor se pasa directo
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, raw_value));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL));

        // Mostrar los valores en el monitor serial
        printf("Valor ADC leído: %d | Voltaje: %.2f V | Duty PWM (Brillo): %d (%.1f%%)\n",
               raw_value,
               raw_value * 3.3 / 4095.0,
               raw_value,
               (raw_value * 100.0) / 4095.0);

        // Pausa de 50 ms para una respuesta fluida al girar el potenciómetro
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
