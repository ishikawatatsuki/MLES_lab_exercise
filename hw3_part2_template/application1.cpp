#include <cmath> 
#include<iostream>
#include <cstdlib> 
#include <iostream>
#include <stdio.h>

#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/sync.h"
#include "hardware/watchdog.h"
#include "hardware/sync.h"

extern "C" {
    #include "DEV_Config.h"
}

#include "model.h"
#include "context.h"
#include "model_settings.h"

using namespace std; 
#define HALT_CORE_1() while (1) { tight_loop_contents(); }
#define ONE_SECOND_IN_US 1000000

#define CORE1_EXIT_FLAG 0xDEADBEEF

Model ml_model;
mutex_t mutex;  // Declare a mutex


// run core0 loop that displays UI and handle user interaction
void core1_entry() {
    // TODO: Implement your own Application 1 data acquisition logic here

    for (int count = 0; count < 10; count++) {    
        sleep_ms(1000);
    }


    multicore_fifo_push_blocking(CORE1_EXIT_FLAG);
    sleep_ms(1000);
    printf("Core1 done, halting...\n");
    HALT_CORE_1();
}

int main(void) 
{
    System_Init();
    mutex_init(&mutex);  // Initialize the mutex

    sleep_ms(3000);

    // run core1 loop that handles user interface
    multicore_launch_core1(core1_entry);

        // initialize ML model
    if (!ml_model.setup()) {
        printf("Failed to initialize ML model!\n");
        HALT_CORE_1();
    }
    printf("Model initialized\n");
    
    uint8_t* test_image_input = ml_model.input_data();
    if (test_image_input == nullptr) {
        printf("Cannot set input\n");
        HALT_CORE_1();
    }
    
    int byte_size = ml_model.byte_size();
    if (!byte_size) {
        printf("Byte size not found\n");
        HALT_CORE_1();
    }

    while (true) {

        // Block the process until data being filled
        uint32_t g = multicore_fifo_pop_blocking();
        if (g == CORE1_EXIT_FLAG) {
            break; // Exit the loop if the exit flag is received
        }

        // TODO: Implement your own Application 1 logic for data processing, run inference, success handling here.

        // Acquire the mutex (blocking)
        mutex_enter_blocking(&mutex);  

        inference.state = PROCESSING;

        memcpy(test_image_input,  NULL, byte_size);

        absolute_time_t inference_start = get_absolute_time();

        int result = ml_model.predict();

        int64_t inference_time_us = absolute_time_diff_us(inference_start, get_absolute_time());
        float inference_time_ms = inference_time_us / 1000.0f;
        if (result == -1) {
            printf("Failed to run inference\n");
        } else {
            printf("Predicted: %d\n", result);
            printf("Inference time: %.2f ms\n", inference_time_ms);
            // Check if prediction is correct
            // If correct, release the mutex and break the loop to proceed to app2
            // If incorrect, continue the loop after releasing the mutex
        }
        sleep_ms(200);

        printf("Login process finished.\n");
        //Return the resource
        mutex_exit(&mutex);
    }

    printf("Successfully logged in!\n");
    mutex_exit(&mutex);
    multicore_reset_core1();
    sleep_ms(1000);

    printf("Jumping to the app2...\n");
    jump_to_image(APP2_OFFSET);
    return 0;
}
