/* 
 * File:   mbTCP_client.h
 * Author: syxn
 *
 * Created on March 11, 2025, 11:40 AM
 */

#ifndef MBTCP_CLIENT_H
#define	MBTCP_CLIENT_H

#include <stdio.h>
#include <string.h>
#include "definitions.h"

#ifdef	__cplusplus
extern "C" {
#endif
#define MBTCP_PDU_SIZE                      252
    typedef struct __attribute__((packed)) {
        uint16_t TransactionIdentifier;
        uint16_t ProtocolIdentifier;
        uint16_t Length;
        uint8_t UnitIdentifier;
    }
    CLT_MBAP_HEADER;

    typedef struct __attribute__((packed)) {
        CLT_MBAP_HEADER *MBAP_header;
        uint8_t *FunctionCode;
        uint8_t *data; //data of the message received
    }
    MODBUS_TCP_TX;

    typedef enum {
        MBTCP_CLT_IDLE = 0,
        MBTCP_CLT_NEW_CONN,
        MBTCP_CLT_WAIT_CONN,
        MBTCP_CLT_HANDLE_REQUEST,
        MBTCP_CLT_HANDLE_RESPONSE,
        MBTCP_CLT_CLOSE_SKT,
    } MBTCP_CLT_STATES;

    typedef union {

        struct {
            unsigned int timeout : 1;
            unsigned int ready : 1;
            unsigned int trigg : 1;
            unsigned int reserved : 5;
        } Flags;
        uint8_t Val;
    } MBTCP_CLT_Flag;

    typedef struct {
        MBTCP_CLT_Flag f;
        MBTCP_CLT_STATES state;
        uint8_t idxSkt;
        MODBUS_TCP_TX rxPkt;
        bool isReinit;

        uint32_t sendPktCount;
        uint32_t recvPktCount;
    } MBTCP_CLT_DATA;

    void MBTCP_CLT_Initialize(void);
    void MBTCP_CLT_Tasks(void);

    extern MBTCP_CLT_DATA mbTCPclt_Dt;


#ifdef	__cplusplus
}
#endif

#endif	/* MBTCP_CLIENT_H */

