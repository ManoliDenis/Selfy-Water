#include <stdio.h>
#include "pico/stdlib.h"
#include "wifi_utils.h"
#include "flash_utils.h"

/*
  Selfy-Water is the main orchestrator of this project. This is the where the magic starts and ends.
  @author: ManoliDenis
*/

int main()
{
    stdio_init_all();
    //clear_nfdt_safe(); //To be removed later
    sleep_ms(15000);
    initialize_network_mode();
    while(1)
    {
        board_should_reset();
    }

}