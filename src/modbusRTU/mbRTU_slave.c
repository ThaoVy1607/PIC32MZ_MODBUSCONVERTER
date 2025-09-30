#include "mbRTU_slave.h"
#include "modbusRTU_app_layer.h"
#include "../boot_config.h"
#include "../common.h"
#include "../modbusTCP/mbTCP_client.h"
#include "../utils.h"


MBRTU_SLAVE_DATA mbRTUslv_Dt;
static UART_ERROR _uartErr = 0;
static bool _sendValid = false;

void MBRTU_SLAVE_Initialize() {
    mbRTUslv_Dt.state = MBRTU_SLV_IDLE;
    modbus_init();
    mbRTUslv_Dt.isReinit = true;
    mbRTUslv_Dt.sendPktCount = 0;
    mbRTUslv_Dt.recvPktCount = 0;
}

void MBRTU_SLAVE_Tasks() {
    if (mbRTUslv_Dt.isReinit) {
        UART_SERIAL_SETUP setup;
        setup.baudRate = glbAppCfg.mbRTU.baudRate;
        setup.parity = glbAppCfg.mbRTU.parity;
        setup.stopBits = glbAppCfg.mbRTU.stopbits;
        setup.dataWidth = UART_DATA_8_BIT;
        UART3_ReadAbort();

        int16_t wait = 1000;
        while (UART3_ReadIsBusy() || UART3_WriteIsBusy())
            if (--wait <= 0) return;

        UART3_SerialSetup(&setup, 0);
        mbRTUslv_Dt.isReinit = false;
        modbus_init();
    }
    _uartErr = UART3_ErrorGet();
    if (_uartErr != 0)
        modbus_init();

    switch (mbRTUslv_Dt.state) {
        case MBRTU_SLV_IDLE:
            modbus_slave_task();
            if (mbFinish == true) {
                mbFinish = false;
                LED_RTU_Clear();
                mbRTUslv_Dt.recvPktCount += (mbRTUslv_Dt.recvPktCount < UINT32_MAX) ? 1 : 0;

                if (mbRTUslv_Dt.rxPkt.func != FUNC_READ_HOLDING_REGISTERS &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_READ_COILS &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_READ_DISCRETE_INPUT &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_READ_INPUT_REGISTERS &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_WRITE_SINGLE_REGISTER &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_WRITE_SINGLE_COIL &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_WRITE_MULTIPLE_COILS &&
                        mbRTUslv_Dt.rxPkt.func != FUNC_WRITE_MULTIPLE_REGISTERS) {
                    modbus_exception_rsp(mbRTUslv_Dt.rxPkt.address, mbRTUslv_Dt.rxPkt.func, ILLEGAL_FUNCTION);
                    break;
                }

                //                SYS_CONSOLE_MESSAGE("RTU recv\r\n");
                mbTCPclt_Dt.f.Val = 0;
                mbTCPclt_Dt.f.Flags.trigg = 1;
                mbRTUslv_Dt.state = MBRTU_SLV_HANDLE_REQUEST;
            }
            break;

        case MBRTU_SLV_HANDLE_REQUEST:
        {
            if (mbTCPclt_Dt.f.Flags.timeout) {
                mbRTUslv_Dt.state = MBRTU_SLV_IDLE;
                break;
            }
            if (mbTCPclt_Dt.f.Flags.ready) {
                mbRTUslv_Dt.state = MBRTU_SLV_HANDLE_RESPONSE;
                break;
            }
            break;
        }
        case MBRTU_SLV_HANDLE_RESPONSE:
        {
            if ((*(mbTCPclt_Dt.rxPkt.FunctionCode) >> 7)&0x01) {
                modbus_exception_rsp(mbTCPclt_Dt.rxPkt.MBAP_header->UnitIdentifier, *(mbTCPclt_Dt.rxPkt.FunctionCode), mbTCPclt_Dt.rxPkt.data[0]);
                mbRTUslv_Dt.state = MBRTU_SLV_IDLE;
                break;
            }

            _sendValid = false;

            uint8_t *data = mbTCPclt_Dt.rxPkt.data;
            uint8_t addr = mbTCPclt_Dt.rxPkt.MBAP_header->UnitIdentifier;
            switch (*(mbTCPclt_Dt.rxPkt.FunctionCode)) {
                case FUNC_READ_COILS:
                    modbus_read_coils_rsp(addr, data[0], &data[1]);
                    _sendValid = true;
                    break;
                case FUNC_READ_DISCRETE_INPUT:
                    modbus_read_discrete_input_rsp(addr, data[0], &data[1]);
                    _sendValid = true;
                    break;
                case FUNC_READ_HOLDING_REGISTERS:
                {
                    uint16_t temp[data[0] / 2];
                    for (uint8_t i = 0; i < data[0]; i++)
                        temp[i] = utils_Make16(data[2 * i + 1], data[2 * i + 2]);
                    modbus_read_holding_registers_rsp(addr, data[0], temp);
                    _sendValid = true;
                    break;
                }
                case FUNC_READ_INPUT_REGISTERS:
                {
                    uint16_t temp[data[0] / 2];
                    for (uint8_t i = 0; i < data[0]; i++)
                        temp[i] = utils_Make16(data[2 * i + 1], data[2 * i + 2]);
                    modbus_read_input_registers_rsp(addr, data[0], temp);
                    _sendValid = true;
                    break;
                }
                case FUNC_WRITE_SINGLE_COIL:
                    modbus_write_single_coil_rsp(addr, utils_Make16(data[0], data[1]), utils_Make16(data[2], data[3]));
                    _sendValid = true;
                    break;
                case FUNC_WRITE_SINGLE_REGISTER:
                    modbus_write_single_register_rsp(addr, utils_Make16(data[0], data[1]), utils_Make16(data[2], data[3]));
                    _sendValid = true;
                    break;
                case FUNC_WRITE_MULTIPLE_COILS:
                    modbus_write_multiple_coils_rsp(addr, utils_Make16(data[0], data[1]), utils_Make16(data[2], data[3]));
                    _sendValid = true;
                    break;
                case FUNC_WRITE_MULTIPLE_REGISTERS:
                    modbus_write_multiple_registers_rsp(addr, utils_Make16(data[0], data[1]), utils_Make16(data[2], data[3]));
                    _sendValid = true;
                    break;
                default:
                    break;
            }

            if (_sendValid) {
                LED_RTU_Set();
                mbRTUslv_Dt.sendPktCount += (mbRTUslv_Dt.sendPktCount < UINT32_MAX) ? 1 : 0;
            }

            mbRTUslv_Dt.state = MBRTU_SLV_IDLE;
            break;
        }
    }
}