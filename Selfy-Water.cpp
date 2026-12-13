#include <stdio.h>
#include "pico/stdlib.h"
#include "wifi_utils.h"


/*
  Selfy-Water is the main orchestrator of this project. This is the where the magic starts and ends.
  @author: ManoliDenis
*/

int main()
{
    stdio_init_all();
    sleep_ms(2000);
    initialize_network_mode();
    while(1)
    {
        tight_loop_contents();
    }

}