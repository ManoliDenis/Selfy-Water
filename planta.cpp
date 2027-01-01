#include "planta.h"
#include "perceptron.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include <stdio.h>

#define PIN_RELEU 14   // Active on LOW
#define PIN_SOL   26   // ADC0
#define PIN_LUM   27   // ADC1
#define PIN_WLV   28   // ADC2

// Thresholds
#define PRAG_SOL     40000   // Soil moisture threshold [SOL_APA, ..., PRAG_SOL, ..., SOL_AER]
#define PRAG_LUMINA   2000   // Light threshold

#define SOL_AER      50000   // Value of the soil humidity sensor when its dry
#define SOL_APA      20000   // Value of the soil humidity sensor when its humid

#define WATER_LEVEL_DRY   9000   // Sensor output when no water. Case SENSITIVE
#define WATER_LEVEL_FULL 21383   // Sensor output when close to maximum

#define POMPARE_MS 2000    // Pumping time
#define PAUZA_MS  10000    // Pause time to stop overflow


static Perceptron *neuron = nullptr;
static bool is_auto_on = true;
static bool is_pumping = false;
static bool is_manual_override = false;
static absolute_time_t next_read_time, pump_stop_time, pump_ready_time;


/**
 * @note reads an ADC pin and scales the value from 12 bits to 16 bits
 * @param pin gpio pin of the sensor (26, 27 or 28)
 */
static uint16_t citeste(uint pin)
{
    adc_select_input(pin - 26);
    return adc_read() << 4;
}

/**
 * @note starts or stops the pump
 * @param is_on desired state of the relay
 */
static void releu(bool is_on)
{
    gpio_put(PIN_RELEU, !is_on);
    is_pumping = is_on;
}

/**
 * @note Initializes the relay, the ADC pins and trains the perceptron
 */
void planta_init(void)
{
    gpio_init(PIN_RELEU);
    gpio_put(PIN_RELEU, 1); // Relay stopped (it's active on LOW)
    gpio_set_dir(PIN_RELEU, GPIO_OUT);

    adc_init();
    adc_gpio_init(PIN_SOL);
    adc_gpio_init(PIN_LUM);
    adc_gpio_init(PIN_WLV);

    // Perceptron's training starting set. Format LIGHT, NOTHUMID, WATER
    static double training_data[12] = { 1,1,1,  0,1,0,  1,0,0,  0,0,0 };
    static double weights[2] = { 0.3, 0.2 };
    neuron = new Perceptron(2, weights, 2, false);

    for (int i = 0; i < 5 && !(neuron->perceptron_state() & (1 << 4)); ++i)
        neuron->train_perceptron_probability(training_data, 12);

    next_read_time = pump_ready_time = get_absolute_time();
}

/**
 * @note main routine: checks the water level, stops the pump on time and asks the perceptron
 */
void planta_tick(void)
{
    uint16_t water_value = citeste(PIN_WLV);
    bool is_water = WATER_LEVEL_DRY < water_value && water_value < WATER_LEVEL_FULL;

    if ((is_pumping && time_reached(pump_stop_time)) || !is_water)
    {
        releu(false);
        pump_ready_time = make_timeout_time_ms(PAUZA_MS);
    }

    if (!is_water)
    {
        printf("[CRITICAL]planta: Water level is LOW. Please refill the CUP!\r\n");
        sleep_ms(1000);
        return;
    }

    if (!time_reached(next_read_time))
        return;
    next_read_time = make_timeout_time_ms(1000);

    uint16_t soil_value = citeste(PIN_SOL);
    uint16_t light_value = citeste(PIN_LUM);

    double inputs[2] = { light_value < PRAG_LUMINA ? 1.0 : 0.0, soil_value > PRAG_SOL ? 1.0 : 0.0 };
    double answer = neuron->ask_perceptron_probability(inputs);
    printf("[DEBUG]planta: soil: %u | light: %u | perceptron: %.2f | water level: %u\r\n", soil_value, light_value, answer, water_value);

    if (is_auto_on && !is_pumping && time_reached(pump_ready_time) && answer >= 0.5)
    {
        releu(true);
        pump_stop_time = make_timeout_time_ms(POMPARE_MS);
    }
}

/**
 * @note enables or disables automatic watering
 */
void planta_set_auto(bool on)
{
    is_auto_on = on;
    if (!on)
        releu(false);
}

/**
 * @note getter for the soil humidity
 */
unsigned int planta_umiditate(void)
{
    return citeste(PIN_SOL);
}

/**
 * @note getter for the light level
 */
unsigned int planta_lumen(void)
{
    return citeste(PIN_LUM);
}

/**
 * @note getter for the water level, in percents
 */
unsigned int planta_water_level(void)
{
    return citeste(PIN_WLV);
}

/**
 * @note manual watering
 */
bool planta_manual_water(void)
{
    releu(!is_manual_override);
    return is_manual_override;
}
