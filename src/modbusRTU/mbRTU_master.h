/* 
 * File:   app_mb_master.h
 * Author: Syxn
 *
 * Created on June 14, 2024, 9:58 AM
 */

#ifndef MB_MASTER_H
#define	MB_MASTER_H

#include <stdio.h>
#include <string.h>
#include "definitions.h"
#include <math.h>

#ifdef	__cplusplus
extern "C" {
#endif

    typedef enum {
        MBRTU_MASTER_IDLE = 0,
        MBRTU_MASTER_REQUEST,
        MBRTU_MASTER_RESPONSE,
        MBRTU_MASTER_COMPLETE,
    } MBRTU_MASTER_STATES;

    typedef struct {
        uint8_t address;
        uint8_t len; 
        uint8_t func; 
        uint8_t data[255];
    } MBRTU_MST_RX;

    typedef union {

        struct {
            unsigned int timeout : 1;
            unsigned int ready : 1;
            unsigned int trigg : 1;
            unsigned int reserved : 5;
        } Flags;
        uint8_t Val;
    } MBRTU_MST_Flag;

    typedef struct {
        MBRTU_MASTER_STATES state;
        MBRTU_MST_Flag f;
        bool isReinit;

        MBRTU_MST_RX rxPkt;

        uint32_t sendPktCount;
        uint32_t recvPktCount;
    } MBRTU_MASTER_DATA;


    void MBRTU_MASTER_Initialize(void);
    void MBRTU_MASTER_Tasks(void);

    extern MBRTU_MASTER_DATA mbRTUmst_Dt;


#ifdef	__cplusplus
}
#endif

#endif	/* MB_MASTER_H */

