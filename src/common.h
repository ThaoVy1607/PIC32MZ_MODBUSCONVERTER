/* 
 * File:   common.h
 * Author: Syxn
 *
 * Created on March 28, 2024, 8:19 AM
 */


#ifndef COMMON_H
#define	COMMON_H

#include "config/default/library/tcpip/tcpip.h"

#define     DEBUG_MODULE_ALL
//#define     DEBUG_MODULE_BOOT_CFG
//#define     DEBUG_MODULE_ADC
//#define     DEBUG_MODULE_HTTP
//#define     DEBUG_MODULE_MBRTU
//#define     DEBUG_MODULE_MAIN

#define MANUFACTURER_SIZE (30u)
#define FW_CODE_SIZE      (10u)
#define HW_CODE_SIZE      (10u)
#define DATE_SIZE         (20u)
#define MODEL_SIZE        (16u)
#define SERIAL_SIZE       (20u)
#define DESCRIBE_SIZE     (20u)

#define MBTCP_MAX_CLIENTS                   (10u)

#ifdef	__cplusplus
extern "C" {
#endif

    typedef enum {
        GOOD = 0,
        CALIB,
        BAD,
        UNKNOWN
    } STATUS;

    typedef enum {
        TCP_TO_RTU,
        RTU_TO_TCP
    } CONVERT_MODE;

    typedef struct __attribute__((__packed__)) {
        IP_ADDR ipAddr;
        IP_ADDR ipMask;
        IP_ADDR gateway;
        IP_ADDR priDNS;
        IP_ADDR secondDNS;
        char NetBIOSName[16];
        TCPIP_MAC_ADDR MyMACAddr;

        bool isDHCPEn;

        char appUsername[24];
        char appPassword[24];
    }
    NETWORK_CONFIG;

    typedef struct __attribute__((__packed__)) {
        uint32_t baudRate;
        uint8_t parity;
        uint8_t stopbits;
        uint16_t pollInterval;
        uint16_t timeout;
    }
    MODBUSRTU_CONFIG;

    typedef struct __attribute__((__packed__)) {
        uint8_t _padding;
        uint16_t myPort;

        IP_ADDR remoteIpAddr;
        uint16_t remotePort;
        uint16_t timeout;
    }
    MODBUSTCP_CONFIG;

    typedef struct __attribute__((__packed__)) {
        NETWORK_CONFIG network;
        MODBUSRTU_CONFIG mbRTU;
        MODBUSTCP_CONFIG mbTCP;
        CONVERT_MODE mode;
    }
    APP_CONFIG;

    typedef struct __attribute__((__packed__)) {
        char manufacturer[MANUFACTURER_SIZE]; //
        char fw_code[FW_CODE_SIZE]; // 
        char hw_code[HW_CODE_SIZE]; // 
        char date[DATE_SIZE]; //
        char model[MODEL_SIZE]; //
        char serial[SERIAL_SIZE]; //
        char describe_device[DESCRIBE_SIZE];
    }
    APP_CONFIG_DEVICE;

    extern APP_CONFIG glbAppCfg;
    extern APP_CONFIG_DEVICE glbAppDev;

    extern uint8_t lenLog;
    extern char logs[100];


#ifdef	__cplusplus
}
#endif

#endif	/* COMMON_H */