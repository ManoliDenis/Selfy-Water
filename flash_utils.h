#pragma once

/*
  Flash_Utils contains a set of functions/data types serving as a simple interface for interacting with the NAND MEMORY on the board.
  These tools are mainly configurations oriented around the needs of the project and only for the project.
  @author: ManoliDenis
*/

#define SSID_FDATA_MAX_LEN 64
#define NET_PSSWD_FDATA_MAX_LEN 64

typedef struct{
    unsigned char* ssid;
    unsigned char* pswd;
    bool operator!(){return (this==nullptr)?1:0;}
} login_packet;


// nfdt - net flash data
// Clears network login data
void clear_nfdt_safe();
// Save  network login data
int save_nfdt_th_safe(login_packet* credentials);
// Get network login data
int get_nfdt(unsigned char* ssid, unsigned char* psswd);