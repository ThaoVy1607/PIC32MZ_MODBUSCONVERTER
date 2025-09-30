#include "boot_config.h"
#include "common.h"

uint8_t lenLog;
char logs[100];

APP_CONFIG glbAppCfg;
APP_CONFIG_DEVICE glbAppDev;

static APP_CONFIG _appConfig;
static APP_CONFIG_DEVICE _appConfigDevice;

static BOOT_CONFIG_DATA bootCfg_Dt;
NVM_VALIDATION_STRUCT NVMValidationStruct;
unsigned short wOriginalglbAppCfgChecksum; // Checksum of the ROM defaults for glbAppCfg
static DRV_HANDLE driver;
static uint32_t _lockSaveFlash = 0;
static uint8_t _firstSave = 7;

static bool isLockSaveFlash();

void BOOT_CONFIG_Initialize() {
    //    FLASH_RST_Set();

    bootCfg_Dt.state = BOOT_CONFIG_INIT;
    bootCfg_Dt.driverHandle = driver;
    bootCfg_Dt.proactiveSaveFlag = false;
    bootCfg_Dt.currentAddrFlash = 0;

    memset((void *) &_appConfig, 0x00, sizeof (_appConfig));
    memset((void *) &_appConfigDevice, 0x00, sizeof (_appConfigDevice));

    memset((void *) &glbAppCfg, 0x00, sizeof (glbAppCfg));
    memset((void *) &glbAppDev, 0x00, sizeof (glbAppDev));

    // _________ config network ___________
    glbAppCfg.network.isDHCPEn = true;
    TCPIP_Helper_StringToIPAddress(TCPIP_NETWORK_DEFAULT_IP_ADDRESS_IDX0, &glbAppCfg.network.ipAddr);
    TCPIP_Helper_StringToIPAddress(TCPIP_NETWORK_DEFAULT_IP_MASK_IDX0, &glbAppCfg.network.ipMask);
    TCPIP_Helper_StringToIPAddress(TCPIP_NETWORK_DEFAULT_GATEWAY_IDX0, &glbAppCfg.network.gateway);
    TCPIP_Helper_StringToIPAddress(TCPIP_NETWORK_DEFAULT_DNS_IDX0, &glbAppCfg.network.priDNS);
    TCPIP_Helper_StringToIPAddress(TCPIP_NETWORK_DEFAULT_SECOND_DNS_IDX0, &glbAppCfg.network.secondDNS);
    sprintf(glbAppCfg.network.NetBIOSName, "%s", SERIAL);

    sprintf(glbAppCfg.network.appUsername, "%s", DEFAULT_USERNAME_DEVICE); // user name device
    sprintf(glbAppCfg.network.appPassword, "%s", DEFAULT_PASSWORD_DEVICE); // password name device
    // _________ config network ___________

    // _________ config modbus ___________
    glbAppCfg.mode = TCP_TO_RTU;
    glbAppCfg.mbRTU.baudRate = MBRTU_BAUD_RATE; // baud modbus
    glbAppCfg.mbRTU.stopbits = MBRTU_STOP_BITS;
    glbAppCfg.mbRTU.parity = MBRTU_PARITY;
    glbAppCfg.mbRTU.pollInterval = MBRTU_POLL_INTV;
    glbAppCfg.mbRTU.timeout = MBRTU_TIMEOUT;

    glbAppCfg.mbTCP.myPort = MBTCP_SVPORT;
    glbAppCfg.mbTCP.timeout = MBTCP_TIMEOUT;
    TCPIP_Helper_StringToIPAddress(MBTCP_IPADDR, &glbAppCfg.mbTCP.remoteIpAddr);
    glbAppCfg.mbTCP.remotePort = MBTCP_SVPORT;
//    glbAppCfg.mbTCP.numRemoteSvr = 0;
    // _________ config modbus ___________

    // _________ config device descript ___________
    sprintf(glbAppDev.manufacturer, "%s", MANUFACTURER);
    sprintf(glbAppDev.fw_code, "%s", FW_CODE);
    sprintf(glbAppDev.hw_code, "%s", HW_CODE);
    sprintf(glbAppDev.date, "%s", DATE);
    sprintf(glbAppDev.model, "%s", MODEL);
    sprintf(glbAppDev.serial, "%s", SERIAL);
    sprintf(glbAppDev.describe_device, "%s", DESCRIBE_DEVICE);
    // _________ config device descript ___________

    wOriginalglbAppCfgChecksum = TCPIP_Helper_CalcIPChecksum((uint8_t *) & glbAppCfg, (uint16_t)sizeof (APP_CONFIG), 0);
}

bool BOOT_CONFIG_Tasks(void) {
    static uint32_t _bootTick = 0;
    static uint32_t _timeBlink = 0;

    switch (bootCfg_Dt.state) {
        case BOOT_CONFIG_INIT:
            if (!CONFIG_Get()) bootCfg_Dt.state = BOOT_CONFIG_BTN_HOLD;
            else bootCfg_Dt.state = BOOT_CONFIG_LOAD;
            break;
        case BOOT_CONFIG_BTN_HOLD:
            if (SYS_TMR_TickCountGet() - _timeBlink >= SYS_TMR_TickCounterFrequencyGet() / 2ul) {
                _timeBlink = SYS_TMR_TickCountGet();
                LED_RTU_Toggle();
                LED_TCP_Toggle();
            }

            if (SYS_TMR_TickCountGet() - _bootTick >= SYS_TMR_TickCounterFrequencyGet()*10) {
                _bootTick = SYS_TMR_TickCountGet();
                bootCfg_Dt.state = BOOT_CONFIG_WAIT;
            }
            if (CONFIG_Get()) bootCfg_Dt.state = BOOT_CONFIG_LOAD;
            break;
        case BOOT_CONFIG_WAIT:
            if (SYS_TMR_TickCountGet() - _timeBlink >= SYS_TMR_TickCounterFrequencyGet() / 10ul) {
                _timeBlink = SYS_TMR_TickCountGet();
                LED_RTU_Toggle();
                LED_TCP_Toggle();
            }

            if (SYS_TMR_TickCountGet() - _bootTick >= SYS_TMR_TickCounterFrequencyGet()*10) {
                _bootTick = SYS_TMR_TickCountGet();
                bootCfg_Dt.state = BOOT_CONFIG_LOAD;
            }
            if (CONFIG_Get()) bootCfg_Dt.state = BOOT_CONFIG_WAIT_COMFIRM;
            break;
        case BOOT_CONFIG_WAIT_COMFIRM:
            if (SYS_TMR_TickCountGet() - _timeBlink >= SYS_TMR_TickCounterFrequencyGet() / 10ul) {
                _timeBlink = SYS_TMR_TickCountGet();
                LED_RTU_Toggle();
                LED_TCP_Toggle();
            }
            if (!CONFIG_Get()) {
                bootCfg_Dt.proactiveSaveFlag = true;
                bootCfg_Dt.state = BOOT_CONFIG_SAVE;
            }
            break;
        case BOOT_CONFIG_SAVE:
#if defined(DEBUG_MODULE_BOOT_CFG) || defined(DEBUG_MODULE_ALL)
            SYS_CONSOLE_MESSAGE("BOOT-CONFIG: Save \n\r");
#endif
            SaveAppConfig(false);
            while (DRV_SST26_TransferStatusGet(bootCfg_Dt.driverHandle) == DRV_SST26_TRANSFER_BUSY);

            bootCfg_Dt.state = BOOT_CONFIG_LOAD;
            break;
        case BOOT_CONFIG_LOAD:
#if defined(DEBUG_MODULE_BOOT_CFG) || defined(DEBUG_MODULE_ALL)
            SYS_CONSOLE_MESSAGE("BOOT-CONFIG: Load \n\r");
#endif
            DRV_SST26_Read(bootCfg_Dt.driverHandle, &NVMValidationStruct, sizeof (NVMValidationStruct), (uint32_t) BOOT_CONFIG_START_ADDRESS);
            DRV_SST26_Read(bootCfg_Dt.driverHandle, &_appConfig, sizeof (_appConfig), (uint32_t) BOOT_CONFIG_START_ADDRESS + sizeof (NVMValidationStruct));
            DRV_SST26_Read(bootCfg_Dt.driverHandle, &_appConfigDevice, sizeof (_appConfigDevice), (uint32_t) BOOT_CONFIG_START_ADDRESS + sizeof (NVMValidationStruct) + sizeof (_appConfig));

            while (DRV_SST26_TransferStatusGet(bootCfg_Dt.driverHandle) == DRV_SST26_TRANSFER_BUSY);

            bootCfg_Dt.state = BOOT_CONFIG_VALIDATE;
            break;
        case BOOT_CONFIG_VALIDATE:
#if defined(DEBUG_MODULE_BOOT_CFG) || defined(DEBUG_MODULE_ALL)
            SYS_CONSOLE_MESSAGE("BOOT-CONFIG: Validate \n\r");
#endif
            if ((NVMValidationStruct.wConfigurationLength != ((uint16_t)sizeof (APP_CONFIG) + (uint16_t)sizeof (APP_CONFIG_DEVICE))) ||
                    (NVMValidationStruct.wOriginalChecksum != wOriginalglbAppCfgChecksum) ||
                    (NVMValidationStruct.wCurrentChecksum != TCPIP_Helper_CalcIPChecksum((uint8_t *) & _appConfig, sizeof (APP_CONFIG), 0))) {
                if (bootCfg_Dt.proactiveSaveFlag) {
                    while (1) {
                        LED_RTU_Toggle();
                        LED_TCP_Toggle();
                        CORETIMER_DelayMs(100);
                    }
                } else
                    bootCfg_Dt.state = BOOT_CONFIG_SAVE;

            } else bootCfg_Dt.state = BOOT_CONFIG_COMPLETE;
            break;
        case BOOT_CONFIG_COMPLETE:
            LED_RTU_Clear();
            LED_TCP_Clear();
#if defined(DEBUG_MODULE_BOOT_CFG) || defined(DEBUG_MODULE_ALL)
            SYS_CONSOLE_MESSAGE("BOOT-CONFIG: Complete \n\r");
#endif
            memcpy(&glbAppCfg, &_appConfig, sizeof (glbAppCfg));
            memcpy(&glbAppDev, &_appConfigDevice, sizeof (glbAppDev));

            CORETIMER_DelayMs(1000);

            LED_RTU_Set();
            LED_TCP_Set();
            return true;
            break;
    }
    return false;
}

void _setStartAddrFlash(uint32_t addr) {
    bootCfg_Dt.currentAddrFlash = addr;
}

void _WriteStreamByte(uint8_t *pvData, uint16_t wLen) {
    if (wLen == 0u) return;

    if ((bootCfg_Dt.currentAddrFlash + wLen) > MPFS_RESERVE_BLOCK) {
        while (1) {
            LED_RTU_Toggle();
            LED_TCP_Toggle();
            CORETIMER_DelayMs(100);
        }
    }
    uint16_t byteCanWrite = (FLASH_PAGE_SIZE - (bootCfg_Dt.currentAddrFlash % FLASH_PAGE_SIZE));
    uint8_t *firstData;

    firstData = (uint8_t *) malloc(byteCanWrite * sizeof (uint8_t));
    if (firstData == NULL) {
        SYS_CONSOLE_MESSAGE("ERROR: Memory allocation failed\n");
        return;
    }

    memcpy(firstData, pvData, byteCanWrite);

    if (byteCanWrite > wLen) byteCanWrite = wLen;

    while (DRV_SST26_TransferStatusGet(bootCfg_Dt.driverHandle) != DRV_SST26_TRANSFER_COMPLETED);
    DRV_SST26_ByteWrite(bootCfg_Dt.driverHandle, firstData, (uint32_t) bootCfg_Dt.currentAddrFlash, byteCanWrite);
    bootCfg_Dt.currentAddrFlash += byteCanWrite;
    pvData += byteCanWrite;
    wLen -= byteCanWrite;

    free(firstData);

    uint16_t numBlocks = wLen / FLASH_PAGE_SIZE;

    while (numBlocks--) {
        while (DRV_SST26_TransferStatusGet(bootCfg_Dt.driverHandle) != DRV_SST26_TRANSFER_COMPLETED);
        DRV_SST26_PageWrite(bootCfg_Dt.driverHandle, pvData, (uint32_t) bootCfg_Dt.currentAddrFlash);
        bootCfg_Dt.currentAddrFlash += FLASH_PAGE_SIZE;
        pvData += FLASH_PAGE_SIZE;
        wLen -= FLASH_PAGE_SIZE;
    }
    if (wLen) {
        while (DRV_SST26_TransferStatusGet(bootCfg_Dt.driverHandle) != DRV_SST26_TRANSFER_COMPLETED);
        DRV_SST26_ByteWrite(bootCfg_Dt.driverHandle, pvData, (uint32_t) bootCfg_Dt.currentAddrFlash, wLen);
        bootCfg_Dt.currentAddrFlash += wLen;
    }
}

void SaveAppConfig(bool forceSave) {
    // Get proper values for the validation structure indicating that we can use
    // these EEPROM/Flash contents on future boot ups
    //    NVM_VALIDATION_STRUCT NVMValidationStruct;
    if (isLockSaveFlash()&& !forceSave) return;

    memcpy(&_appConfig, &glbAppCfg, sizeof (_appConfig));
    memcpy(&_appConfigDevice, &glbAppDev, sizeof (_appConfigDevice));

    NVMValidationStruct.wOriginalChecksum = wOriginalglbAppCfgChecksum;
    NVMValidationStruct.wCurrentChecksum = TCPIP_Helper_CalcIPChecksum((uint8_t *) & _appConfig, (uint16_t)sizeof (APP_CONFIG), 0);
    NVMValidationStruct.wConfigurationLength = (uint16_t)sizeof (APP_CONFIG) + (uint16_t)sizeof (APP_CONFIG_DEVICE);

    DRV_SST26_SectorErase(bootCfg_Dt.driverHandle, (uint32_t) BOOT_CONFIG_START_ADDRESS);
    _setStartAddrFlash((uint32_t) BOOT_CONFIG_START_ADDRESS);
    _WriteStreamByte((uint8_t *) & NVMValidationStruct, sizeof (NVMValidationStruct));
    _WriteStreamByte((uint8_t *) & _appConfig, sizeof (_appConfig));
    _WriteStreamByte((uint8_t *) & _appConfigDevice, sizeof (_appConfigDevice));
}

static bool isLockSaveFlash() {
    if (SYS_TMR_TickCountGet() - _lockSaveFlash >= SYS_TMR_TickCounterFrequencyGet() * 5ul ||
            _firstSave > 0) {
        _lockSaveFlash = SYS_TMR_TickCountGet();
        _firstSave -= (_firstSave == 0) ? 0 : 1;
    } else {
        return true;
    }
    return false;
}
