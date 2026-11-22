#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_err.h"
#include "esp_log.h"

#include "gateway_doorPanel.h"


//user value : bcm to door panel
gateway_msg_t door_state;

//a mutex for protecting data
SemaphoreHandle_t mutex_door_state;


static const char* TAG = "MAIN";


//input user data
void input_user_data_task(void *pvParameters)
{
    while(1)
    {
        //get the mutex
        if(xSemaphoreTake(mutex_door_state, portMAX_DELAY) == pdTRUE)
        {    
            door_state.id					= CAN_WINDOW_CMD;
            door_state.payload.seat_number	= SIDE_ALL;
            door_state.payload.command		= WINDOW_AUTO_CLOSE;

            //give the mutex back
            xSemaphoreGive(mutex_door_state);
        }

        //delay 10ms
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

//LIN to CAN
void lin_to_can_task(void *pvParameters)
{
    gateway_msg_t local_state;

    while(1)
    {
        //get the mutex
        if(xSemaphoreTake(mutex_door_state, portMAX_DELAY) == pdTRUE)
        {    
            
            local_state = door_state;

            //give the mutex back
            xSemaphoreGive(mutex_door_state);
        }

        Gateway_LIN_to_CAN(&local_state);

        //delay 10ms
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

//CAN to LIN
void can_to_lin_task(void *pvParameters)
{
    gateway_msg_t local_state;

    while(1)
    {
        //get the mutex
        if(xSemaphoreTake(mutex_door_state, portMAX_DELAY) == pdTRUE)
        {    
            
            local_state = door_state;

            //give the mutex back
            xSemaphoreGive(mutex_door_state);
        }

        GateWay_CAN_to_LIN(&local_state);

        //delay 10ms
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


void app_main(void)
{
    //Initialize LIN and CAN and their queues and tasks
    Gateway_CAN_LIN_Init();

    //door state protect data
    mutex_door_state = xSemaphoreCreateMutex();

    if(mutex_door_state == NULL)
    {
        ESP_LOGE(TAG, "The mutext of protecting data is not create successfully!");
    }


    //create gateway tasks
    xTaskCreate(input_user_data_task, "USER_DATA", 4096, &door_state, 5, NULL);
    xTaskCreate(lin_to_can_task, "LIN2CAN", 4096, &door_state, 5, NULL);
    xTaskCreate(can_to_lin_task, "CAN2LIN", 4096, &door_state, 5, NULL);

    //delay 10ms
    vTaskDelay(pdMS_TO_TICKS(10));
}
