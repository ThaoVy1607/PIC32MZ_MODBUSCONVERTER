/* 
 * File:   mbRTU_slave.h
 * Author: ngoxu
 *
 * Created on February 10, 2025, 3:54 PM
 */

#ifndef MBRTU_SLAVE_H
#define	MBRTU_SLAVE_H

#include <stdio.h>
#include <string.h>
#include "definitions.h"

#ifdef	__cplusplus
extern "C" {
#endif

    typedef struct {
        uint8_t address;
        uint8_t len;
        uint8_t func;
        uint8_t data[255];
    } MBRTU_SLV_RX;

    typedef enum {
        MBRTU_SLV_IDLE = 0,
        MBRTU_SLV_HANDLE_REQUEST,
        MBRTU_SLV_HANDLE_RESPONSE,
    } MBRTU_SLAVE_STATE;

    typedef struct {
        MBRTU_SLAVE_STATE state;
        MBRTU_SLV_RX rxPkt;
        bool isReinit;

        uint32_t sendPktCount;
        uint32_t recvPktCount;
    } MBRTU_SLAVE_DATA;

    void MBRTU_SLAVE_Initialize(void);
    void MBRTU_SLAVE_Tasks(void);

    extern MBRTU_SLAVE_DATA mbRTUslv_Dt;

#ifdef	__cplusplus
}
#endif

#endif	/* MBRTU_SLAVE_H */

