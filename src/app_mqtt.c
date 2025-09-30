#include "definitions.h"
#include "third_party/wolfMQTT/wolfmqtt/mqtt_client.h"
#include "third_party/wolfMQTT/wolfmqtt/mqtt_socket.h"
#include "third_party/wolfMQTT/wolfmqtt/mqtt_types.h"

static MqttClient mqttClient;
static MqttNet mqttNet;
static byte tx_buf[1024], rx_buf[1024];

void MQTT_ConnectTask(void)
{
    int rc;
    MqttClient_Init(&mqttClient, &mqttNet, MqttClient_DefaultRecv,
                    tx_buf, sizeof(tx_buf), rx_buf, sizeof(rx_buf),
                    MQTT_BROKER_HOST);

    MqttConnect connect;
    XMEMSET(&connect, 0, sizeof(connect));
    connect.keep_alive_sec = MQTT_KEEP_ALIVE;
    connect.clean_session = 1;
    connect.client_id = MQTT_CLIENT_ID;
    connect.username = MQTT_USERNAME;
    connect.password = MQTT_PASSWORD;

    rc = MqttClient_NetConnect(&mqttClient, MQTT_BROKER_HOST, MQTT_BROKER_PORT,
                               MQTT_CONFLAG_TLS, 5000, NULL);
    if (rc != MQTT_CODE_SUCCESS) {
        SYS_CONSOLE_PRINT("NetConnect failed: %d\r\n", rc);
        return;
    }

    rc = MqttClient_Connect(&mqttClient, &connect);
    if (rc != MQTT_CODE_SUCCESS) {
        SYS_CONSOLE_PRINT("MQTT Connect failed: %d\r\n", rc);
    } else {
        SYS_CONSOLE_PRINT("MQTT Connected OK!\r\n");
    }
}
