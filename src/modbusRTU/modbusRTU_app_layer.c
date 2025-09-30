//////////////////////////////////////////////////////////////////////////////////////////
////                                modbus_app_layer.c                                ////
////                                                                                  ////
////    Application layer of the MODBUS protocol driver for serial communications.    ////
////                                                                                  ////
////  Refer to documentation at http://www.modbus.org for more information on MODBUS. ////
////                                                                                  ////
//////////////////////////////////////////////////////////////////////////////////////////
////                (C) Copyright 1996, 2013 Custom Computer Services                 ////
////        This source code may only be used by licensed users of the CCS            ////
////        C compiler.  This source code may only be distributed to other            ////
////        licensed users of the CCS C compiler.  No other use,                      ////
////        reproduction or distribution is permitted without written                 ////
////        permission.  Derivative programs created using this software              ////
////        in object code form are not restricted in any way.                        ////
//////////////////////////////////////////////////////////////////////////////////////////

#include "modbusRTU_app_layer.h"
#include "mbRTU_master.h"
#include "mbRTU_slave.h"
uint8_t mbCurrentRow = 0;
bool mbFinish;
MBTypeOfData mbTypeOfData;
//////////////////////////////////////////////////////////////////////////////////////////
//// Shared Api                                                                       ////
//////////////////////////////////////////////////////////////////////////////////////////

// Purpose:    Initialize RS485 communication. Call this before
//             using any other RS485 functions.
// Inputs:     None
// Outputs:    None
//010300000001840A

void modbus_init() {
    PGD_EN_OutputEnable();
    RCV_ON();
    mbstate = MODBUS_IDLE;
    modbus_serial.new = false;
    modbus_serial.state = MODBUS_GETADDY;
    modbus_serial.crc.d = 0xFFFF;
}

// Purpose:    Get a message from the RS485 bus and store it in a buffer
// Inputs:     None
// Outputs:    true if a message was received
//             FALSE if no message is available
// Note:       Data will be filled in at the modbus_rx struct:

bool modbus_kbhit() {
#if (MODBUS_SERIAL_TYPE == MODBUS_RTU)
    modbus_check_timeout();
#endif

    if (!modbus_serial.new) {
        return false;
    } else if (modbus_rx.func & 0x80) //did we receive an error?
    {
        modbus_rx.error = modbus_rx.data[0]; //if so grab the error and return true
        modbus_rx.len = 1;
    }
    mbFinish = true;
    modbus_serial.new = false;

    return true;
}

// use modbus master. master recevier.

/*MODBUS Master Functions*/

/********************************************************************
The following structs are used for read/write_sub_request.  These
functions take in one of these structs.
Please refer to the MODBUS protocol specification if you do not
understand the members of the structure.
 ********************************************************************/

/********************************************************************
The following functions are defined in the MODBUS protocol.  Please
refer to http://www.modbus.org for the purpose of each of these.
All functions take the slaves address as their first parameter.
Each function returns the exception code received from the response.
The function will return 0 if there were no errors in transmission.
 ********************************************************************/

/*
read_coils
Input:     int8       address            Slave Address
           int16      start_address      Address to start reading from
           int16      quantity           Amount of addresses to read
Output:    exception                     0 if no error, else the exception
 

 */
exception modbus_read_coils(uint8_t address, uint16_t start_address, uint16_t quantity) {
    modbus_serial_send_start(address, FUNC_READ_COILS);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
read_discrete_input
Input:     int8       address            Slave Address
           int16      start_address      Address to start reading from
           int16      quantity           Amount of addresses to read
Output:    exception                     0 if no error, else the exception
 */
exception modbus_read_discrete_input(uint8_t address, uint16_t start_address, uint16_t quantity) {
    modbus_serial_send_start(address, FUNC_READ_DISCRETE_INPUT);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_send_stop();

    //MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    //set_ticks(MODBUS_TIMEOUT,0);
    return modbus_rx.error;
}

/*
read_holding_registers
Input:     int8       address            Slave Address
           int16      start_address      Address to start reading from
           int16      quantity           Amount of addresses to read
Output:    exception                     0 if no error, else the exception
 */
exception modbus_read_holding_registers(uint8_t address, uint16_t start_address, uint16_t quantity) {

    modbus_serial_send_start(address, FUNC_READ_HOLDING_REGISTERS);
    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
read_input_registers
Input:     int8       address            Slave Address
           int16      start_address      Address to start reading from
           int16      quantity           Amount of addresses to read
Output:    exception                     0 if no error, else the exception
 */
exception modbus_read_input_registers(uint8_t address, uint16_t start_address, uint16_t quantity) {
    modbus_serial_send_start(address, FUNC_READ_INPUT_REGISTERS);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_send_stop();

    //  MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
write_single_coil
Input:     int8       address            Slave Address
           int16      output_address     Address to write into
           int1       on                 true for on, false for off
Output:    exception                     0 if no error, else the exception
 */
exception modbus_write_single_coil(uint8_t address, uint16_t output_address, uint16_t output_value) {
    modbus_serial_send_start(address, FUNC_WRITE_SINGLE_COIL);

    modbus_serial_putc((uint8_t) (output_address >> 8));
    modbus_serial_putc((uint8_t) (output_address));

    //  if(on)
    //      modbus_serial_putc(0xFF);
    //  else
    //      modbus_serial_putc(0x00);

    modbus_serial_putc((uint8_t) (output_value >> 8));
    modbus_serial_putc((uint8_t) (output_value));

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    //set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
write_single_register
Input:     int8       address            Slave Address
           int16      reg_address        Address to write into
           int16      reg_value          Value to write
Output:    exception                     0 if no error, else the exception
 */
exception modbus_write_single_register(uint8_t address, uint16_t reg_address, uint16_t reg_value) {
    modbus_serial_send_start(address, FUNC_WRITE_SINGLE_REGISTER);

    modbus_serial_putc((uint8_t) (reg_address >> 8));
    modbus_serial_putc((uint8_t) (reg_address));

    modbus_serial_putc((uint8_t) (reg_value >> 8));
    modbus_serial_putc((uint8_t) (reg_value));

    modbus_serial_send_stop();

    //MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
read_exception_status
Input:     int8       address            Slave Address
Output:    exception                     0 if no error, else the exception
 */
exception modbus_read_exception_status(uint8_t address) {
    modbus_serial_send_start(address, FUNC_READ_EXCEPTION_STATUS);
    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
diagnostics
Input:     int8       address            Slave Address
           int16      sub_func           Subfunction to send
           int16      data               Data to send, changes based on subfunction
Output:    exception                     0 if no error, else the exception
 */
exception modbus_diagnostics(uint8_t address, uint16_t sub_func, uint16_t data) {
    modbus_serial_send_start(address, FUNC_DIAGNOSTICS);

    modbus_serial_putc(make8(sub_func, 1));
    modbus_serial_putc(make8(sub_func, 0));

    modbus_serial_putc(make8(data, 1));
    modbus_serial_putc(make8(data, 0));

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
get_comm_event_couter
Input:     int8       address            Slave Address
Output:    exception                     0 if no error, else the exception
 */
exception modbus_get_comm_event_counter(uint8_t address) {
    modbus_serial_send_start(address, FUNC_GET_COMM_EVENT_COUNTER);
    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    //set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
get_comm_event_log
Input:     int8       address            Slave Address
Output:    exception                     0 if no error, else the exception
 */
exception modbus_get_comm_event_log(uint8_t address) {
    modbus_serial_send_start(address, FUNC_GET_COMM_EVENT_LOG);
    modbus_serial_send_stop();

    //  MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
write_multiple_coils
Input:     int8       address            Slave Address
           int16      start_address      Address to start at
           int16      quantity           Amount of coils to write to
           int1*      values             A pointer to an array holding the values to write
Output:    exception                     0 if no error, else the exception
 */
exception modbus_write_multiple_coils(uint8_t address, uint16_t start_address, uint16_t quantity,
        uint8_t * values) {
    uint8_t i, count;

    count = (uint8_t) ((quantity / 8));

    if (quantity % 8)
        count++;

    modbus_serial_send_start(address, FUNC_WRITE_MULTIPLE_COILS);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_putc(count);

    for (i = 0; i < count; i++) {
        modbus_serial_putc(*values);
        values++;
    }

    modbus_serial_send_stop();

    //MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    //  set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
write_multiple_registers
Input:     int8       address            Slave Address
           int16      start_address      Address to start at
           int16      quantity           Amount of coils to write to
           int16*     values             A pointer to an array holding the data to write
Output:    exception                     0 if no error, else the exception
 */
exception modbus_write_multiple_registers(uint8_t address, uint16_t start_address, uint16_t quantity,
        uint8_t * values) {
    uint8_t i, count;

    count = quantity * 2;

    modbus_serial_send_start(address, FUNC_WRITE_MULTIPLE_REGISTERS);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_putc(count);

    for (i = 0; i < count; i++) {
        modbus_serial_putc(*values);
        values++;
    }

    modbus_serial_send_stop();

    //   MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
report_slave_id
Input:     int8       address            Slave Address
Output:    exception                     0 if no error, else the exception
 */
exception modbus_report_slave_id(uint8_t address) {
    modbus_serial_send_start(address, FUNC_REPORT_SLAVE_ID);
    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
read_file_record
Input:     int8                address            Slave Address
           int8                byte_count         Number of bytes to read
           read_sub_request*   request            Structure holding record information
Output:    exception                              0 if no error, else the exception
 */
exception modbus_read_file_record(uint8_t address, uint8_t byte_count,
        modbus_read_sub_request * request) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_READ_FILE_RECORD);

    modbus_serial_putc(byte_count);

    for (i = 0; i < (byte_count / 7); i += 7) {
        modbus_serial_putc(request->reference_type);
        modbus_serial_putc(make8(request->file_number, 1));
        modbus_serial_putc(make8(request->file_number, 0));
        modbus_serial_putc(make8(request->record_number, 1));
        modbus_serial_putc(make8(request->record_number, 0));
        modbus_serial_putc(make8(request->record_length, 1));
        modbus_serial_putc(make8(request->record_length, 0));
        request++;
    }

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
write_file_record
Input:     int8                address            Slave Address
           int8                byte_count         Number of bytes to read
           read_sub_request*   request            Structure holding record/data information
Output:    exception                              0 if no error, else the exception
 */
exception modbus_write_file_record(uint8_t address, uint8_t byte_count,
        modbus_write_sub_request * request) {
    uint8_t i, j = 0;

    modbus_serial_send_start(address, FUNC_WRITE_FILE_RECORD);

    modbus_serial_putc(byte_count);

    for (i = 0; i < byte_count; i += (7 + (j * 2))) {
        modbus_serial_putc(request->reference_type);
        modbus_serial_putc(make8(request->file_number, 1));
        modbus_serial_putc(make8(request->file_number, 0));
        modbus_serial_putc(make8(request->record_number, 1));
        modbus_serial_putc(make8(request->record_number, 0));
        modbus_serial_putc(make8(request->record_length, 1));
        modbus_serial_putc(make8(request->record_length, 0));

        for (j = 0; (j < request->record_length) &&
                (j < MODBUS_SERIAL_RX_BUFFER_SIZE - 8);
                j += 2) {
            modbus_serial_putc(make8(request->data[j], 1));
            modbus_serial_putc(make8(request->data[j], 0));
        }
        request++;
    }

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
mask_write_register
Input:     int8       address            Slave Address
           int16      reference_address  Address to mask
           int16      AND_mask           A mask to AND with the data at reference_address
           int16      OR_mask            A mask to OR with the data at reference_address
Output:    exception                              0 if no error, else the exception
 */
exception modbus_mask_write_register(uint8_t address, uint16_t reference_address,
        uint16_t AND_mask, uint16_t OR_mask) {
    modbus_serial_send_start(address, FUNC_MASK_WRITE_REGISTER);

    modbus_serial_putc(make8(reference_address, 1));
    modbus_serial_putc(make8(reference_address, 0));

    modbus_serial_putc(make8(AND_mask, 1));
    modbus_serial_putc(make8(AND_mask, 0));

    modbus_serial_putc(make8(OR_mask, 1));
    modbus_serial_putc(make8(OR_mask, 0));

    modbus_serial_send_stop();

    //MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

/*
read_write_multiple_registers
Input:     int8       address                Slave Address
           int16      read_start             Address to start reading
           int16      read_quantity          Amount of registers to read
           int16      write_start            Address to start writing
           int16      write_quantity         Amount of registers to write
           int16*     write_registers_value  Pointer to an aray us to write
Output:    exception                         0 if no error, else the exception
 */
exception modbus_read_write_multiple_registers(uint8_t address, uint16_t read_start,
        uint16_t read_quantity, uint16_t write_start,
        uint16_t write_quantity,
        uint16_t * write_registers_value) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_READ_WRITE_MULTIPLE_REGISTERS);

    modbus_serial_putc(make8(read_start, 1));
    modbus_serial_putc(make8(read_start, 0));

    modbus_serial_putc(make8(read_quantity, 1));
    modbus_serial_putc(make8(read_quantity, 0));

    modbus_serial_putc(make8(write_start, 1));
    modbus_serial_putc(make8(write_start, 0));

    modbus_serial_putc(make8(write_quantity, 1));
    modbus_serial_putc(make8(write_quantity, 0));

    modbus_serial_putc((uint8_t) (2 * write_quantity));

    for (i = 0; i < write_quantity; i += 2) {
        modbus_serial_putc(make8(write_registers_value[i], 1));
        modbus_serial_putc(make8(write_registers_value[i + 1], 0));
    }

    modbus_serial_send_stop();

    //  MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    //set_ticks(MODBUS_TIMEOUT,0);
    return modbus_rx.error;
}

/*
read_FIFO_queue
Input:     int8       address           Slave Address
           int16      FIFO_address      FIFO address
Output:    exception                    0 if no error, else the exception
 */
exception modbus_read_FIFO_queue(uint8_t address, uint16_t FIFO_address) {
    modbus_serial_send_start(address, FUNC_READ_FIFO_QUEUE);

    modbus_serial_putc(make8(FIFO_address, 1));
    modbus_serial_putc(make8(FIFO_address, 0));

    modbus_serial_send_stop();

    // MODBUS_SERIAL_WAIT_FOR_RESPONSE();
    // set_ticks(MODBUS_TIMEOUT,0);

    return modbus_rx.error;
}

void modbus_master_task() {
    //    uint64_t res_tmp = 0;
    //    int64_t res_tmp_int = 0;

    switch (mbstate) {
        case MODBUS_IDLE:
            break;

        case TASK_FUNC_READ_COILS:
            modbus_read_coils(transfer_data.address, transfer_data.start_address, transfer_data.quantity);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_READ_DISCRETE_INPUT:
            modbus_read_discrete_input(transfer_data.address, transfer_data.start_address, transfer_data.quantity);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_READ_HOLDING_REGISTERS:
            modbus_read_holding_registers(transfer_data.address, transfer_data.start_address, transfer_data.quantity);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_READ_INPUT_REGISTERS:
            modbus_read_input_registers(transfer_data.address, transfer_data.start_address, transfer_data.quantity);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_WRITE_SINGLE_COIL:
            modbus_write_single_coil(transfer_data.address, transfer_data.output_address, transfer_data.output_value);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_WRITE_SINGLE_REGISTER:
            modbus_write_single_register(transfer_data.address, transfer_data.reg_address, transfer_data.reg_value);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_WRITE_MULTIPLE_COILS:
            modbus_write_multiple_coils(transfer_data.address, transfer_data.start_address, transfer_data.quantity,
                    transfer_data.values);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;

        case TASK_FUNC_WRITE_MULTIPLE_REGISTERS:
            modbus_write_multiple_registers(transfer_data.address, transfer_data.start_address, transfer_data.quantity,
                    transfer_data.values);
            mbstate = TASK_RESPONSE;
            modbus_enable_timeout(true);
            break;
        case TASK_RESPONSE:
            if (modbus_kbhit()) {
                //                SYS_CONSOLE_PRINT("addr: %x \r\n", modbus_rx.address);
                //                SYS_CONSOLE_PRINT("func: %x \r\n", modbus_rx.func);
                //                SYS_CONSOLE_PRINT("data0: %x \r\n", modbus_rx.data[0]);
                //                SYS_CONSOLE_PRINT("data1: %x \r\n", modbus_rx.data[1]);
                //                SYS_CONSOLE_PRINT("data2: %x \r\n", modbus_rx.data[2]);
                //                SYS_CONSOLE_PRINT("data3: %x \r\n", modbus_rx.data[3]);

                if (transfer_data.address == modbus_rx.address) {
                    //                    SYS_CONSOLE_MESSAGE("rtu recv ok");
                    RCV_OFF();
                    MB_TRANSMIT_ENABLE();

                    mbRTUmst_Dt.rxPkt.address = modbus_rx.address;
                    mbRTUmst_Dt.rxPkt.func = modbus_rx.func;
                    mbRTUmst_Dt.rxPkt.len = modbus_rx.len - 2;
                    MODBUS_RX temp = modbus_rx;
                    memcpy(&mbRTUmst_Dt.rxPkt.data, &temp.data, modbus_rx.len);
                    modbus_rx.len = 0;

                    RCV_ON();

                    mbstate = MODBUS_IDLE;
                }
            }
            break;
        default:
            break;
    }
};

//>>>>>>> cff824e019dfc3332462a7859da9546a135fb64d
//////////////////////////////////////////////////////////////////////////////////////////
//// Slave API                                                                        ////
//////////////////////////////////////////////////////////////////////////////////////////

void modbus_slave_task() {
    if (modbus_kbhit()) {
        //                SYS_CONSOLE_PRINT("bytecount: %x \r\n", modbus_rx.data[0]);
        //                SYS_CONSOLE_PRINT("data1: %x \r\n", modbus_rx.data[1]);
        //                SYS_CONSOLE_PRINT("data2: %x \r\n", modbus_rx.data[2]);
        //                SYS_CONSOLE_PRINT("data3: %x \r\n", modbus_rx.data[3]);
        //                SYS_CONSOLE_PRINT("data4: %x \r\n", modbus_rx.data[4]);

        RCV_OFF();
        MB_TRANSMIT_ENABLE();

        mbRTUslv_Dt.rxPkt.address = modbus_rx.address;
        mbRTUslv_Dt.rxPkt.func = modbus_rx.func;
        mbRTUslv_Dt.rxPkt.len = modbus_rx.len - 2;

        MODBUS_RX temp = modbus_rx;
        memcpy(&mbRTUslv_Dt.rxPkt.data, &temp.data, modbus_rx.len);
        modbus_rx.len = 0;

        RCV_ON();
    }
}
/********************************************************************
The following slave functions are defined in the MODBUS protocol.
Please refer to http://www.modbus.org for the purpose of each of
these.  All functions take the slaves address as their first
parameter.
 ********************************************************************/

/*
read_coils_rsp
Input:     int8       address            Slave Address
           int8       byte_count         Number of bytes being sent
           int8*      coil_data          Pointer to an array of data to send
Output:    void
 */
void modbus_read_coils_rsp(uint8_t address, uint8_t byte_count, uint8_t * coil_data) {
    uint8_t i;
    modbus_serial_send_start(address, FUNC_READ_COILS);

    modbus_serial_putc(byte_count);

    for (i = 0; i < byte_count; ++i) {

        modbus_serial_putc(*coil_data);
        coil_data++;
    }

    modbus_serial_send_stop();
}

/*
read_discrete_input_rsp
Input:     int8       address            Slave Address
           int8       byte_count         Number of bytes being sent
           int8*      input_data         Pointer to an array of data to send
Output:    void
 */
void modbus_read_discrete_input_rsp(uint8_t address, uint8_t byte_count,
        uint8_t * input_data) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_READ_DISCRETE_INPUT);

    modbus_serial_putc(byte_count);

    for (i = 0; i < byte_count; ++i) {

        modbus_serial_putc(*input_data);
        input_data++;
    }

    modbus_serial_send_stop();
}

/*
read_holding_registers_rsp
Input:     int8       address            Slave Address
           int8       byte_count         Number of bytes being sent
           int8*      reg_data           Pointer to an array of data to send
Output:    void
 */
void modbus_read_holding_registers_rsp(uint8_t address, uint8_t byte_count,
        uint16_t * reg_data) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_READ_HOLDING_REGISTERS);

    modbus_serial_putc(byte_count);

    for (i = 0; i < byte_count; i += 2) {

        modbus_serial_putc((uint8_t) (*reg_data >> 8));
        modbus_serial_putc((uint8_t) (*reg_data));
        reg_data++;
    }
    modbus_serial_send_stop();
}

/*
read_input_registers_rsp
Input:     int8       address            Slave Address
           int8       byte_count         Number of bytes being sent
           int8*      input_data         Pointer to an array of data to send
Output:    void
 */
void modbus_read_input_registers_rsp(uint8_t address, uint8_t byte_count,
        uint16_t * input_data) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_READ_INPUT_REGISTERS);

    modbus_serial_putc(byte_count);

    for (i = 0; i < byte_count; i += 2) {

        modbus_serial_putc((uint8_t) (*input_data >> 8));
        modbus_serial_putc((uint8_t) (*input_data));
        input_data++;
    }

    modbus_serial_send_stop();
}

/*
write_single_coil_rsp
Input:     int8       address            Slave Address
           int16      output_address     Echo of output address received
           int16      output_value       Echo of output value received
Output:    void
 */
void modbus_write_single_coil_rsp(uint8_t address, uint16_t output_address,
        uint16_t output_value) {

    modbus_serial_send_start(address, FUNC_WRITE_SINGLE_COIL);

    modbus_serial_putc((uint8_t) (output_address >> 8));
    modbus_serial_putc((uint8_t) (output_address));

    modbus_serial_putc((uint8_t) (output_value >> 8));
    modbus_serial_putc((uint8_t) (output_value));

    modbus_serial_send_stop();
}

/*
write_single_register_rsp
Input:     int8       address            Slave Address
           int16      reg_address        Echo of register address received
           int16      reg_value          Echo of register value received
Output:    void
 */
void modbus_write_single_register_rsp(uint8_t address, uint16_t reg_address,
        uint16_t reg_value) {

    modbus_serial_send_start(address, FUNC_WRITE_SINGLE_REGISTER);

    modbus_serial_putc((uint8_t) (reg_address >> 8));
    modbus_serial_putc((uint8_t) (reg_address));

    modbus_serial_putc((uint8_t) (reg_value >> 8));
    modbus_serial_putc((uint8_t) (reg_value));

    modbus_serial_send_stop();
}

/*
read_exception_status_rsp
Input:     int8       address            Slave Address
Output:    void
 */
void modbus_read_exception_status_rsp(uint8_t address, uint8_t data) {

    modbus_serial_send_start(address, FUNC_READ_EXCEPTION_STATUS);
    modbus_serial_send_stop();
}

/*
diagnostics_rsp
Input:     int8       address            Slave Address
           int16      sub_func           Echo of sub function received
           int16      data               Echo of data received
Output:    void
 */
void modbus_diagnostics_rsp(uint8_t address, uint16_t sub_func, uint16_t data) {

    modbus_serial_send_start(address, FUNC_DIAGNOSTICS);

    modbus_serial_putc((uint8_t) (sub_func >> 8));
    modbus_serial_putc((uint8_t) (sub_func));

    modbus_serial_putc((uint8_t) (data >> 8));
    modbus_serial_putc((uint8_t) (data));

    modbus_serial_send_stop();
}

/*
get_comm_event_counter_rsp
Input:     int8       address            Slave Address
           int16      status             Status, refer to MODBUS documentation
           int16      event_count        Count of events
Output:    void
 */
void modbus_get_comm_event_counter_rsp(uint8_t address, uint16_t status,
        uint16_t event_count) {

    modbus_serial_send_start(address, FUNC_GET_COMM_EVENT_COUNTER);

    modbus_serial_putc((uint8_t) (status >> 8));
    modbus_serial_putc((uint8_t) (status));

    modbus_serial_putc((uint8_t) (event_count >> 8));
    modbus_serial_putc((uint8_t) (event_count));

    modbus_serial_send_stop();
}

/*
get_comm_event_counter_rsp
Input:     int8       address            Slave Address
           int16      status             Status, refer to MODBUS documentation
           int16      event_count        Count of events
           int16      message_count      Count of messages
           int8*      events             Pointer to event data
           int8       events_len         Length of event data in bytes
Output:    void
 */
void modbus_get_comm_event_log_rsp(uint8_t address, uint16_t status,
        uint16_t event_count, uint16_t message_count,
        uint8_t *events, uint8_t events_len) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_GET_COMM_EVENT_LOG);

    modbus_serial_putc(events_len + 6);

    modbus_serial_putc((uint8_t) (status >> 8));
    modbus_serial_putc((uint8_t) (status));

    modbus_serial_putc((uint8_t) (event_count >> 8));
    modbus_serial_putc((uint8_t) (event_count));

    modbus_serial_putc((uint8_t) (message_count >> 8));
    modbus_serial_putc((uint8_t) (message_count));

    for (i = 0; i < events_len; ++i) {

        modbus_serial_putc(*events);
        events++;
    }

    modbus_serial_send_stop();
}

/*
write_multiple_coils_rsp
Input:     int8       address            Slave Address
           int16      start_address      Echo of address to start at
           int16      quantity           Echo of amount of coils written to
Output:    void
 */
void modbus_write_multiple_coils_rsp(uint8_t address, uint16_t start_address,
        uint16_t quantity) {

    modbus_serial_send_start(address, FUNC_WRITE_MULTIPLE_COILS);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_send_stop();
}

/*
write_multiple_registers_rsp
Input:     int8       address            Slave Address
           int16      start_address      Echo of address to start at
           int16      quantity           Echo of amount of registers written to
Output:    void
 */
void modbus_write_multiple_registers_rsp(uint8_t address, uint16_t start_address,
        uint16_t quantity) {

    modbus_serial_send_start(address, FUNC_WRITE_MULTIPLE_REGISTERS);

    modbus_serial_putc((uint8_t) (start_address >> 8));
    modbus_serial_putc((uint8_t) (start_address));

    modbus_serial_putc((uint8_t) (quantity >> 8));
    modbus_serial_putc((uint8_t) (quantity));

    modbus_serial_send_stop();
}

/*
report_slave_id_rsp
Input:     int8       address            Slave Address
           int8       slave_id           Slave Address
           int8       run_status         Are we running?
           int8*      data               Pointer to an array holding the data
           int8       data_len           Length of data in bytes
Output:    void
 */
void modbus_report_slave_id_rsp(uint8_t address, uint8_t slave_id, bool run_status,
        uint8_t *data, uint8_t data_len) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_REPORT_SLAVE_ID);

    modbus_serial_putc(data_len + 2);
    modbus_serial_putc(slave_id);

    if (run_status)
        modbus_serial_putc(0xFF);
    else
        modbus_serial_putc(0x00);

    for (i = 0; i < data_len; ++i) {

        modbus_serial_putc(*data);
        data++;
    }

    modbus_serial_send_stop();
}

/*
read_file_record_rsp
Input:     int8                     address            Slave Address
           int8                     byte_count         Number of bytes to send
           read_sub_request_rsp*    request            Structure holding record/data information
Output:    void
 */
void modbus_read_file_record_rsp(uint8_t address, uint8_t byte_count,
        modbus_read_sub_request_rsp * request) {
    uint8_t i = 0, j;

    modbus_serial_send_start(address, FUNC_READ_FILE_RECORD);

    modbus_serial_putc(byte_count);

    while (i < byte_count)
        ;
    {
        modbus_serial_putc(request->record_length);
        modbus_serial_putc(request->reference_type);

        for (j = 0; (j < request->record_length); j += 2) {

            modbus_serial_putc((uint8_t) (request->data[j] >> 8));
            modbus_serial_putc((uint8_t) (request->data[j]));
        }

        i += (request->record_length) + 1;
        request++;
    }

    modbus_serial_send_stop();
}

/*
write_file_record_rsp
Input:     int8                     address            Slave Address
           int8                     byte_count         Echo of number of bytes sent
           write_sub_request_rsp*   request            Echo of Structure holding record information
Output:    void
 */
void modbus_write_file_record_rsp(uint8_t address, uint8_t byte_count,
        modbus_write_sub_request_rsp * request) {
    uint8_t i, j = 0;

    modbus_serial_send_start(address, FUNC_WRITE_FILE_RECORD);

    modbus_serial_putc(byte_count);

    for (i = 0; i < byte_count; i += (7 + (j * 2))) {
        modbus_serial_putc(request->reference_type);
        modbus_serial_putc((uint8_t) (request->file_number >> 8));
        modbus_serial_putc((uint8_t) (request->file_number));
        modbus_serial_putc((uint8_t) (request->record_number >> 8));
        modbus_serial_putc((uint8_t) (request->record_number));
        modbus_serial_putc((uint8_t) (request->record_length >> 8));
        modbus_serial_putc((uint8_t) (request->record_length));

        for (j = 0; (j < request->record_length); j += 2) {

            modbus_serial_putc((uint8_t) (request->data[j] >> 8));
            modbus_serial_putc((uint8_t) (request->data[j]));
        }
    }

    modbus_serial_send_stop();
}

/*
mask_write_register_rsp
Input:     int8        address            Slave Address
           int16       reference_address  Echo of reference address
           int16       AND_mask           Echo of AND mask
           int16       OR_mask            Echo or OR mask
Output:    void
 */
void modbus_mask_write_register_rsp(uint8_t address, uint16_t reference_address,
        uint16_t AND_mask, uint16_t OR_mask) {

    modbus_serial_send_start(address, FUNC_MASK_WRITE_REGISTER);

    modbus_serial_putc((uint8_t) (reference_address >> 8));
    modbus_serial_putc((uint8_t) (reference_address));

    modbus_serial_putc((uint8_t) (AND_mask >> 8));
    modbus_serial_putc((uint8_t) (AND_mask));

    modbus_serial_putc((uint8_t) (OR_mask >> 8));
    modbus_serial_putc((uint8_t) (OR_mask));

    modbus_serial_send_stop();
}

/*
read_write_multiple_registers_rsp
Input:     int8        address            Slave Address
           int16*      data               Pointer to an array of data
           int8        data_len           Length of data in bytes
Output:    void
 */
void modbus_read_write_multiple_registers_rsp(uint8_t address, uint8_t data_len,
        uint16_t * data) {
    uint8_t i;

    modbus_serial_send_start(address, FUNC_READ_WRITE_MULTIPLE_REGISTERS);

    modbus_serial_putc(data_len * 2);

    for (i = 0; i < data_len * 2; i += 2) {

        modbus_serial_putc((uint8_t) (data[i] >> 8));
        modbus_serial_putc((uint8_t) (data[i]));
    }

    modbus_serial_send_stop();
}

/*
read_FIFO_queue_rsp
Input:     int8        address            Slave Address
           int16       FIFO_len           Length of FIFO in bytes
           int16*      data               Pointer to an array of data
Output:    void
 */
void modbus_read_FIFO_queue_rsp(uint8_t address, uint16_t FIFO_len, uint16_t * data) {
    uint8_t i;
    uint16_t byte_count;

    byte_count = ((FIFO_len * 2) + 2);

    modbus_serial_send_start(address, FUNC_READ_FIFO_QUEUE);

    modbus_serial_putc((uint8_t) (byte_count >> 8));
    modbus_serial_putc((uint8_t) (byte_count));

    modbus_serial_putc((uint8_t) (FIFO_len >> 8));
    modbus_serial_putc((uint8_t) (FIFO_len));

    for (i = 0; i < FIFO_len; i += 2) {

        modbus_serial_putc((uint8_t) (data[i] >> 8));
        modbus_serial_putc((uint8_t) (data[i]));
    }

    modbus_serial_send_stop();
}

/*
read_FIFO_queue_rsp
Input:     int8        address            Slave Address
           int16       func               function to respond to
           exception   error              exception response to send
Output:    void
 */
void modbus_exception_rsp(uint8_t address, uint16_t func, exception error) {
    modbus_serial_send_start(address, func | 0x80);
    modbus_serial_putc(error);
    modbus_serial_send_stop();
}
