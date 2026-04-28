/**
 * @file mqtt_json.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-23
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "mqtt_json.h"
#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "hal_dr_io_control.h"
#include "c_defs.h"


void shutdown_gsensor()
{
    hal_sensor_en(OFF);
}
void poweron_gsensor()
{
    hal_sensor_en(ON);
}

void do_speaker(uint8_t type, char *data)
{
}
