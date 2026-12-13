#include "flash_utils.h"
#include "pico/stdlib.h"
#include <stdint.h>
#include <stdio.h>
#include "hardware/flash.h"
#include "pico/flash.h"

#define LAST_SECTOR_OFFSET (((PICO_FLASH_SIZE_BYTES/FLASH_SECTOR_SIZE)-1)*FLASH_SECTOR_SIZE)
#define LAST_SECTOR_ADDR (XIP_BASE + LAST_SECTOR_OFFSET)

volatile uint32_t* last_sector_ptr = (volatile uint32_t*)(LAST_SECTOR_ADDR);

/*
* @note: To all the sons and daughters of the great memory alliance. NEVER ever forget that u need to allow 64 or more BYTES to any
    of the FUNCTIONS that are parte of this file. ESPECIALLY those that require characters arrays. Good luck :thumbsup:
*/


// Clears network login data
int clear_nfdt()
{
    flash_range_erase(LAST_SECTOR_OFFSET, FLASH_SECTOR_SIZE);
}
// Save  network login data
int save_nfdt(unsigned char* ssid, unsigned char* psswd)
{
    if(ssid == 0 || psswd == 0)
    {
        printf("flash_utils:either ssid or psswd is nullptr\r\n");
        return -1;
    }
    
    uint8_t ssid_page[256], psswd_page[256];
    bool ssid_done = false, passwd_done = false;
    uint8_t i=0;
   

    /* 
    *@note: Im just sorry, I couldn't have written it in a simpler and faster manner. Time is relative, ways are infinite.
    */
    while(!ssid_done && !passwd_done && i<64) 
    {
        if(ssid[i] == '\0')
            ssid_done = true;
        if(psswd[i] == '\0')
            passwd_done = true;

        if(!ssid_done)
            ssid_page[i] = ssid[i];
        if(!psswd_page)
            psswd_page[i] = psswd[i];

        ++i;
    }

    clear_nfdt();

    flash_range_program(LAST_SECTOR_OFFSET, ssid_page,1);
    flash_range_program(LAST_SECTOR_OFFSET + (1u<<8), psswd_page,1);

    return 0;
}
// Get network login data
int get_nfdt(unsigned char* ssid, unsigned char* psswd)
{
    if(ssid == 0 || psswd == 0)
    {
        printf("flash_utils:either ssid or psswd is nullptr\r\n");
        return -1;
    }
    volatile uint8_t *left_hand_of_god = (volatile uint8_t*)(last_sector_ptr);
    volatile uint8_t *right_hand_of_god = (volatile uint8_t*)(last_sector_ptr + (1u<<8));
    bool ssid_done=false, psswd_done = false;
    uint8_t i = 0;
    

    /*
    * @note: Once again I ask for forgiveness. May sins of computer science disappear forever.
    */
    while( i<64 && !ssid_done && !psswd_done) 
    {
        if(*left_hand_of_god == '\0')
            ssid_done = true;
        if(*right_hand_of_god == '\0')
            psswd_done = true;

        if(!ssid_done)
            ssid[i] = left_hand_of_god[i];
        if(!psswd_done)
            psswd[i] = right_hand_of_god[i];

        ++i;
    }
    return 0;
}