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
#include "model_settings.h"

using namespace std; 
#define HALT_CORE_1() while (1) { tight_loop_contents(); }

Model ml_model;

mutex_t mutex;  // Declare a mutex


// run core0 loop that displays UI and handle user interaction
void core1_entry() {
    
    // TODO: Implement core1 logic if needed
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

        // Acquire the mutex (blocking)
        mutex_enter_blocking(&mutex);  

        // Run inference and set predicted result
        // This for loop is used for debugging purpose.
        for (int index=0; index<DIGIT_INPUT_COUNT; index++) {
            
            // TODO: Copy input data to model input tensor
            memcpy(test_image_input, NULL, byte_size);

            absolute_time_t inference_start = get_absolute_time();

            int result = ml_model.predict();

            int64_t inference_time_us = absolute_time_diff_us(inference_start, get_absolute_time());
            float inference_time_ms = inference_time_us / 1000.0f;

            if (result == -1) {
                printf("Failed to run inference\n");
                
            } else {
                printf("Predicted: %d\n", result);
                printf("Inference time: %.2f ms\n", inference_time_ms);
                
            }
            sleep_ms(200);
        }

        printf("Login process finished.\n");
        
        //Return the resource
        mutex_exit(&mutex);
    }
    return 0;
}
