#pragma once

/*
  Flash_Utils contains a set of functions/data types serving as a simple interface for interacting with the NAND MEMORY on the board.
  These tools are mainly configurations oriented around the needs of the project and only for the project.
  @author: ManoliDenis
*/

#define SSID_FDATA_MAX_LEN 64
#define NET_PSSWD_FDATA_MAX_LEN 64


// nfdt - net flash data
// Clears network login data
int clear_nfdt();
// Save  network login data
int save_nfdt();
// Get network login data
int get_nfdt();