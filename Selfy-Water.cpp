#include <stdio.h>
#include "pico/stdlib.h"
#include "wifi_utils.h"
#include "flash_utils.h"
#include "planta.h"

/*
  Selfy-Water is the main orchestrator of this project. This is the where the magic starts and ends.
  @author: ManoliDenis
*/

int main()
{
    stdio_init_all();
    planta_init();
    //clear_nfdt_safe(); //To be removed later
    sleep_ms(15000);
    initialize_network_mode();// Enters in a loop
}