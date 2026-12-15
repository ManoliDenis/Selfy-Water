#pragma once

/*
  Wifi_Utils contains a set of functions/data types serving as a simple interface for interacting with the infineon chip on the board.
  These tools are mainly configurations oriented around the needs of the project and only for the project.
  @author: ManoliDenis
*/


int initialize_network_mode(void);
void core1_worker(void);
void board_should_reset();