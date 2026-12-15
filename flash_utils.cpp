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
        of the FUNCTIONS that are parte of this file. ESPECIALLY those that require characters arrays. Good luck :thumbsup:.
    */


    /* worker: it clears de login credentials from the last XIP sector*/
    void clear_nfdt(void *params)
    {
        flash_range_erase(LAST_SECTOR_OFFSET, FLASH_SECTOR_SIZE);
    }

    /* function: calls the clear_nfdt worker*/
    void clear_nfdt_safe()
    {
        flash_safe_execute(clear_nfdt, NULL, UINT32_MAX);
    }


    /* worker: save given credential to the last XIP sector*/
    void save_nfdt(void *params)
    {
        login_packet *credentials = (login_packet*)(params);
        
        uint8_t ssid_page[256], psswd_page[256];
        bool ssid_done = false, passwd_done = false;
        uint8_t i=0;
    


        /* 
        *@note: Im just sorry, I couldn't have written it in a simpler and faster manner. Time is relative, ways are infinite.
        */
        while((!ssid_done || !passwd_done) && i<64) 
        {
            if(!ssid_done)
            {
                ssid_page[i] = credentials->ssid[i];
                if(credentials->ssid[i] == '\0')
                    ssid_done = true;
            }
                
            if(!passwd_done)
            {
                psswd_page[i] = credentials->pswd[i];
                if(credentials->pswd[i] == '\0')
                    passwd_done = true;
            }   

            ++i;
        }

        ssid_page[63]='\0';
        psswd_page[63]='\0';        

        clear_nfdt(NULL);

        flash_range_program(LAST_SECTOR_OFFSET, ssid_page,FLASH_PAGE_SIZE);
        flash_range_program(LAST_SECTOR_OFFSET + (1u<<8), psswd_page,FLASH_PAGE_SIZE);

    }

    /* function: calls the save credentials worker */
    int save_nfdt_th_safe(login_packet* credentials)
    {
        if(credentials == nullptr || credentials->ssid == nullptr || credentials->pswd == nullptr)
        {
            printf("[ERROR]flash_utils:login_pack contains null values\r\n");
            return -1;
        }
        flash_safe_execute(save_nfdt,(void*)(credentials), UINT32_MAX);

        return 0;
    }

    /* function: returns the login data by value*/
    int get_nfdt(unsigned char* ssid, unsigned char* psswd)
    {
        if(ssid == 0 || psswd == 0)
        {
            printf("[ERROR]flash_utils:either ssid or psswd is nullptr\r\n");
            return -1;
        }
        
        volatile uint8_t *left_hand_of_god = (volatile uint8_t*)(last_sector_ptr);
        volatile uint8_t *right_hand_of_god = left_hand_of_god  + (1u<<8);
        bool ssid_done=false, psswd_done = false;
        uint8_t i = 0;
        
        if (left_hand_of_god[0] == 0xFF || left_hand_of_god[0] == '\0')
        {
            printf("[WARNING]flash_utils: credentials sector is either empty(0xFF) or the first character is the terminator(\\0)\r\n");
            return -2;
        }

        /*
        * @note: Once again I ask for forgiveness. May sins of computer science disappear forever.
        */
        while( i<64 && (!ssid_done || !psswd_done)) 
        {
            if(!ssid_done)
            {
                ssid[i] = left_hand_of_god[i];
                if(left_hand_of_god[i] == '\0')
                    ssid_done = true;
            }  
            if(!psswd_done)
            {
                psswd[i] = right_hand_of_god[i];
                if(right_hand_of_god[i] == '\0')
                    psswd_done = true;
            }

            ++i;
        }
        return 0;
    }