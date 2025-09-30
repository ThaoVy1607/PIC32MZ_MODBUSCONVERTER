#include "mbTCP_client.h"
#include "../boot_config.h"
#include "../common.h"
#include "../consoleLogs.h"
#include "../utils.h"
#include "../modbusRTU/mbRTU_slave.h"
MBTCP_CLT_DATA mbTCPclt_Dt;

static TCP_SOCKET _socket;
static uint8_t _mbRxBuff[MBTCP_PDU_SIZE + sizeof (CLT_MBAP_HEADER)];
static uint16_t _TID = 0;
static uint16_t _PID = 0;
static uint32_t _timeout = 0;
static uint16_t getLen = 0;

static bool _MbTCPclt_GetMsg(uint16_t wMaxGet);

void MBTCP_CLT_Initialize() {
    mbTCPclt_Dt.state = MBTCP_CLT_NEW_CONN;
    mbTCPclt_Dt.f.Val = 0;
    _socket = INVALID_SOCKET;

    mbTCPclt_Dt.recvPktCount = 0;
    mbTCPclt_Dt.sendPktCount = 0;
    mbTCPclt_Dt.isReinit = false;
}

void MBTCP_CLT_Tasks() {
    static uint32_t _retryConnect = 0;

    if (mbTCPclt_Dt.isReinit) {
        mbTCPclt_Dt.isReinit = false;
        mbTCPclt_Dt.state = MBTCP_CLT_CLOSE_SKT;
        mbTCPclt_Dt.f.Val = 0;
    }

    switch (mbTCPclt_Dt.state) {
        case MBTCP_CLT_IDLE:
            if (SYS_TMR_TickCountGet() - _retryConnect >= (SYS_TMR_TickCounterFrequencyGet()*5)) {
                _retryConnect = SYS_TMR_TickCountGet();
                mbTCPclt_Dt.state = MBTCP_CLT_NEW_CONN;
            }
            break;
        case MBTCP_CLT_NEW_CONN:
            if (_socket == INVALID_SOCKET) {
                _socket = TCPIP_TCP_ClientOpen(IP_ADDRESS_TYPE_IPV4,
                        glbAppCfg.mbTCP.remotePort,
                        (IP_MULTI_ADDRESS*) & glbAppCfg.mbTCP.remoteIpAddr);
            }
            if (_socket == INVALID_SOCKET) {
                //                SYS_CONSOLE_MESSAGE("Could not start connection\r\n");
                mbTCPclt_Dt.state = MBTCP_CLT_IDLE;
                _retryConnect = SYS_TMR_TickCountGet();
                break;
            }
            bool delaySendAllAck = false;
            TCPIP_TCP_OptionsSet(_socket, TCP_OPTION_DELAY_SEND_ALL_ACK, &delaySendAllAck);
            //            SYS_CONSOLE_MESSAGE("Starting connection\r\n");
            lenLog = sprintf(logs, "Starting connection");
            ConsoleLos_Push(logs, lenLog, CONSOLE_INFO);
            mbTCPclt_Dt.state = MBTCP_CLT_WAIT_CONN;
            TCPIP_TCP_WasReset(_socket); // clear the reset flag
            _timeout = SYS_TMR_TickCountGet() + (SYS_TMR_TickCounterFrequencyGet() / 1000 * glbAppCfg.mbTCP.timeout);
            break;
        case MBTCP_CLT_WAIT_CONN:
            if (SYS_TMR_TickCountGet() > _timeout) {
                lenLog = sprintf(logs, "Connect Timeout");
                ConsoleLos_Push(logs, lenLog, CONSOLE_WARNING);
                //                SYS_CONSOLE_MESSAGE("\r\nConnect Timeout\r\n");
                TCPIP_TCP_Close(_socket);
                _socket = INVALID_SOCKET;
                mbTCPclt_Dt.state = MBTCP_CLT_IDLE;
                _retryConnect = SYS_TMR_TickCountGet();
                break;
            }

            if (!TCPIP_TCP_IsConnected(_socket))break;
            else {
                lenLog = sprintf(logs, "Connect Success");
                ConsoleLos_Push(logs, lenLog, CONSOLE_SUCCESS);
                mbTCPclt_Dt.state = MBTCP_CLT_HANDLE_REQUEST;
            }
            break;
        case MBTCP_CLT_HANDLE_REQUEST:
            if (TCPIP_TCP_WasDisconnected(_socket)) {
                lenLog = sprintf(logs, "Connect Closed");
                ConsoleLos_Push(logs, lenLog, CONSOLE_WARNING);
                //                SYS_CONSOLE_MESSAGE("\r\nConnection Closed\r\n");
                TCPIP_TCP_Close(_socket);
                _socket = INVALID_SOCKET;
                mbTCPclt_Dt.state = MBTCP_CLT_IDLE;
                _retryConnect = SYS_TMR_TickCountGet();
                break;
            }

            if (!mbTCPclt_Dt.f.Flags.trigg) break;

            mbTCPclt_Dt.f.Flags.trigg = 0;

            _TID = ((_TID + 1) % UINT16_MAX);

            TCPIP_TCP_Put(_socket, utils_Make8(_TID, 1));
            TCPIP_TCP_Put(_socket, utils_Make8(_TID, 0));

            TCPIP_TCP_Put(_socket, utils_Make8(_PID, 1));
            TCPIP_TCP_Put(_socket, utils_Make8(_PID, 0));

            uint16_t length = 0x02 + mbRTUslv_Dt.rxPkt.len;
            TCPIP_TCP_Put(_socket, utils_Make8(length, 1));
            TCPIP_TCP_Put(_socket, utils_Make8(length, 0));
            TCPIP_TCP_Put(_socket, mbRTUslv_Dt.rxPkt.address);
            TCPIP_TCP_Put(_socket, mbRTUslv_Dt.rxPkt.func);
            TCPIP_TCP_ArrayPut(_socket, mbRTUslv_Dt.rxPkt.data, mbRTUslv_Dt.rxPkt.len);

            TCPIP_TCP_Flush(_socket);

            mbTCPclt_Dt.sendPktCount += (mbTCPclt_Dt.sendPktCount < (UINT32_MAX)) ? 1 : 0;
            LED_TCP_Set();

            mbTCPclt_Dt.state = MBTCP_CLT_HANDLE_RESPONSE;
            _timeout = SYS_TMR_TickCountGet() + (SYS_TMR_TickCounterFrequencyGet() / 1000 * glbAppCfg.mbTCP.timeout);
            break;
        case MBTCP_CLT_HANDLE_RESPONSE:
        {
            if (SYS_TMR_TickCountGet() > _timeout) {
                mbTCPclt_Dt.f.Flags.timeout = 1;
                mbTCPclt_Dt.state = MBTCP_CLT_HANDLE_REQUEST;
                break;
            }

            uint16_t wMaxGet = TCPIP_TCP_GetIsReady(_socket);
            if (wMaxGet != 0) {
                if (_MbTCPclt_GetMsg(wMaxGet)) {
                    if (mbTCPclt_Dt.rxPkt.MBAP_header->TransactionIdentifier == _TID &&
                            mbTCPclt_Dt.rxPkt.MBAP_header->UnitIdentifier == mbRTUslv_Dt.rxPkt.address)
                        mbTCPclt_Dt.f.Flags.ready = 1;
                }

                mbTCPclt_Dt.state = MBTCP_CLT_HANDLE_REQUEST;
            }
            break;
        }
        case MBTCP_CLT_CLOSE_SKT:
            if (_socket == INVALID_SOCKET)
                TCPIP_TCP_Close(_socket);
            _socket = INVALID_SOCKET;
            mbTCPclt_Dt.state = MBTCP_CLT_NEW_CONN;

            break;
    }
}

static bool _MbTCPclt_GetMsg(uint16_t wMaxGet) {
    memset(&_mbRxBuff, 0, sizeof (_mbRxBuff));

    if (wMaxGet < sizeof (CLT_MBAP_HEADER)) {
        (void) TCPIP_TCP_Discard(_socket);
        return false;
    }

    getLen = TCPIP_TCP_ArrayGet(_socket, _mbRxBuff, sizeof (CLT_MBAP_HEADER));
    mbTCPclt_Dt.rxPkt.MBAP_header = (CLT_MBAP_HEADER*) & _mbRxBuff;
    mbTCPclt_Dt.rxPkt.MBAP_header->Length = TCPIP_Helper_ntohs(mbTCPclt_Dt.rxPkt.MBAP_header->Length);

    getLen += TCPIP_TCP_ArrayGet(_socket, &_mbRxBuff[getLen], mbTCPclt_Dt.rxPkt.MBAP_header->Length - 1);
    mbTCPclt_Dt.rxPkt.FunctionCode = &_mbRxBuff[sizeof (CLT_MBAP_HEADER)];
    mbTCPclt_Dt.rxPkt.data = (uint8_t*) & _mbRxBuff[sizeof (CLT_MBAP_HEADER) + 1];

    mbTCPclt_Dt.rxPkt.MBAP_header->TransactionIdentifier = TCPIP_Helper_ntohs(mbTCPclt_Dt.rxPkt.MBAP_header->TransactionIdentifier);
    mbTCPclt_Dt.rxPkt.MBAP_header->ProtocolIdentifier = TCPIP_Helper_ntohs(mbTCPclt_Dt.rxPkt.MBAP_header->ProtocolIdentifier);

    LED_TCP_Clear();
    mbTCPclt_Dt.recvPktCount += (mbTCPclt_Dt.recvPktCount < (UINT32_MAX)) ? 1 : 0;
    return true;
}