#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"

#define BLINK_GPIO GPIO_NUM_33
#define BUTTON_GPIO GPIO_NUM_22

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

const uint8_t MAX_ROUNDS = 5;
const char* ERROR_TAG = "Error occurred";

static volatile uint32_t timer_count_milliseconds = 0;

static volatile uint32_t best_time = 0;
static volatile uint32_t elapsed = 0;
static volatile uint32_t start_time = 0;
static volatile uint32_t end_time = 0;
static volatile uint32_t reaction_time = 0;

static int current_round = 0;


void timer_callback (void* arg) {
    portENTER_CRITICAL(&mux);
    timer_count_milliseconds++;
    portEXIT_CRITICAL(&mux);
}

void timer_read_callback() {
    portENTER_CRITICAL(&mux);
    elapsed = timer_count_milliseconds;
    portEXIT_CRITICAL(&mux);
}

void play_round(const uint8_t max_rounds){

    gpio_set_level(BLINK_GPIO, 1);
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Round %d\n", current_round);
    current_round++;
    // capture start time for round
    timer_read_callback();
    start_time = elapsed;

    if(current_round == max_rounds) {
        printf("Game over!");
        end_time = elapsed;
        vTaskSuspendAll();
    }
}

void button_press() {

}

void start_hardware_clock(esp_timer_create_args_t* timer_args, esp_timer_handle_t* timer) {

    esp_err_t start_timer_result = 0;
    esp_err_t create_timer_result = 0;

    create_timer_result = esp_timer_create(timer_args, timer);

    // Check timer create did not fail
    if(create_timer_result != ESP_OK){
        //esplog here
        ESP_LOGE(ERROR_TAG, "Timer creation failed");
        vTaskSuspendAll();
    }

    start_timer_result = esp_timer_start_periodic(*timer, 1000);

    // Check timer start did not fail
    if(start_timer_result != ESP_OK) {
        // esplog here
        ESP_LOGE(ERROR_TAG, "Timer start failed");
        vTaskSuspendAll();
    }
}

void app_main(void)
{
    esp_timer_handle_t timer;

    esp_timer_create_args_t timer_args = {
        .callback = timer_callback,
        .arg = NULL
    };

    start_hardware_clock(&timer_args,&timer);

    gpio_reset_pin(BLINK_GPIO);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);

    // set the button pins
    gpio_reset_pin(BUTTON_GPIO);
    gpio_set_direction(BUTTON_GPIO,GPIO_MODE_INPUT);
    // Not sure how to setup the pull up resistor her 

    while (1) {
        play_round(MAX_ROUNDS);
        gpio_set_level(BLINK_GPIO, 0); // set to false
        vTaskDelay(pdMS_TO_TICKS(1000));

        // Check for button press here
    }
}
