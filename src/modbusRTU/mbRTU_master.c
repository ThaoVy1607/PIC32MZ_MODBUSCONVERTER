#include "mbRTU_master.h"
#include "modbusRTU_app_layer.h"
#include "../boot_config.h"
#include "../common.h"

MBRTU_MASTER_DATA mbRTUmst_Dt;

static uint32_t _mbPollTick = 0;
static uint32_t _mbTimeoutTick = 0;

void MBRTU_MASTER_Initialize(void) {
    mbRTUmst_Dt.state = MBRTU_MASTER_IDLE;
    mbRTUmst_Dt.f.Val = 0;
    mbRTUmst_Dt.isReinit = true;
    modbus_init();
    mbRTUmst_Dt.sendPktCount = 0;
    mbRTUmst_Dt.recvPktCount = 0;
}

void MBRTU_MASTER_Tasks(void) {

    switch (mbRTUmst_Dt.state) {
        case MBRTU_MASTER_IDLE:
            if (mbRTUmst_Dt.isReinit) {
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
                mbRTUmst_Dt.isReinit = false;
            }

            if (!mbRTUmst_Dt.f.Flags.trigg) break;

            if (SYS_TMR_TickCountGet() - _mbPollTick >= (SYS_TMR_TickCounterFrequencyGet() / 1000ul) * glbAppCfg.mbRTU.pollInterval) {
                _mbPollTick = SYS_TMR_TickCountGet();
                mbRTUmst_Dt.state = MBRTU_MASTER_REQUEST;
                mbRTUmst_Dt.f.Flags.trigg = 0;
            }
            break;
        case MBRTU_MASTER_REQUEST:
        {
//        case MBRTU_MASTER_REQUEST:
//        {
//            uint8_t *data = mbTCPsvr_Dt.rxPkt[mbTCPsvr_Dt.idxSkt].data;
//            switch (*(mbTCPsvr_Dt.rxPkt[mbTCPsvr_Dt.idxSkt].FunctionCode)) {
//                case FUNC_READ_COILS: // function read coils
//                {
//                    transfer_data.start_address = utils_Make16(data[0], data[1]);
//                    transfer_data.quantity = utils_Make16(data[2], data[3]);
//                    mbstate = TASK_FUNC_READ_COILS;
//                    break;
//                }
//                case FUNC_READ_DISCRETE_INPUT: // function read input
//                {
//                    transfer_data.start_address = utils_Make16(data[0], data[1]);
//                    transfer_data.quantity = utils_Make16(data[2], data[3]);
//                    mbstate = TASK_FUNC_READ_DISCRETE_INPUT;
//                    break;
//                }
//                case FUNC_READ_HOLDING_REGISTERS: // function read holding register
//                {
//                    transfer_data.start_address = utils_Make16(data[0], data[1]);
//                    transfer_data.quantity = utils_Make16(data[2], data[3]);
//                    mbstate = TASK_FUNC_READ_HOLDING_REGISTERS;
//                    break;
//                }
//                case FUNC_READ_INPUT_REGISTERS: // function read input register
//                {
//                    transfer_data.start_address = utils_Make16(data[0], data[1]);
//                    transfer_data.quantity = utils_Make16(data[2], data[3]);
//                    mbstate = TASK_FUNC_READ_INPUT_REGISTERS;
//                    break;
//                }
//                case FUNC_WRITE_SINGLE_COIL: // function write single coil
//                {
//                    transfer_data.output_address = utils_Make16(data[0], data[1]);
//                    transfer_data.output_value = utils_Make16(data[2], data[3]);
//                    mbstate = TASK_FUNC_WRITE_SINGLE_COIL;
//                    break;
//                }
//                case FUNC_WRITE_SINGLE_REGISTER: // function write single register
//                {
//                    transfer_data.reg_address = utils_Make16(data[0], data[1]);
//                    transfer_data.reg_value = utils_Make16(data[2], data[3]);
//                    mbstate = TASK_FUNC_WRITE_SINGLE_REGISTER;
//                    break;
//                }
//                case FUNC_WRITE_MULTIPLE_COILS: // function write mutiple coils
//                {
//                    transfer_data.start_address = utils_Make16(data[0], data[1]);
//                    transfer_data.quantity = utils_Make16(data[2], data[3]);
//                    transfer_data.values = &data[5];
//                    mbstate = TASK_FUNC_WRITE_MULTIPLE_COILS;
//                    break;
//                }
//                case FUNC_WRITE_MULTIPLE_REGISTERS: // function write mutiple register
//                {
//                    transfer_data.start_address = utils_Make16(data[0], data[1]);
//                    transfer_data.quantity = utils_Make16(data[2], data[3]);
//                    transfer_data.values = &data[5];
//                    mbstate = TASK_FUNC_WRITE_MULTIPLE_REGISTERS;
//                    break;
//                }
//                default:
//                    mbRTUmst_Dt.state = MBRTU_MASTER_COMPLETE;
//                    return;
//            }
//            transfer_data.address = mbTCPsvr_Dt.rxPkt[mbTCPsvr_Dt.idxSkt].MBAP_header->UnitIdentifier;
            _mbTimeoutTick = SYS_TMR_TickCountGet();
            mbFinish = false;
            modbus_master_task();
            
            LED_RTU_Set();
            mbRTUmst_Dt.sendPktCount += (mbRTUmst_Dt.sendPktCount < UINT32_MAX) ? 1 : 0;
            mbRTUmst_Dt.state = MBRTU_MASTER_RESPONSE;
            break;
        }
        case MBRTU_MASTER_RESPONSE:
            modbus_master_task();
            if (mbFinish == true) {
                mbFinish = false;
                mbRTUmst_Dt.recvPktCount += (mbRTUmst_Dt.recvPktCount < UINT32_MAX) ? 1 : 0;
                LED_RTU_Clear();
                mbRTUmst_Dt.f.Flags.ready = 1;
                mbRTUmst_Dt.state = MBRTU_MASTER_COMPLETE;

            } else if (SYS_TMR_TickCountGet() - _mbTimeoutTick >= (SYS_TMR_TickCounterFrequencyGet() / 1000ul) * glbAppCfg.mbRTU.timeout) {
                mbRTUmst_Dt.f.Flags.timeout = 1;
                mbRTUmst_Dt.state = MBRTU_MASTER_COMPLETE;
            }
            break;

        case MBRTU_MASTER_COMPLETE:
            mbRTUmst_Dt.state = MBRTU_MASTER_IDLE;
            break;
        default:
            mbRTUmst_Dt.state = MBRTU_MASTER_IDLE;
            break;
    }
}