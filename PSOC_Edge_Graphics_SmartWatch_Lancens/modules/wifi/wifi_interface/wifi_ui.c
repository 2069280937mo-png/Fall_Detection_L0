#include "wifi_task.h"
#include "hia_ota.h"
#include "aws.h"
#include "stdio.h"
#include <string.h>
#include "wifi_ui.h"
#include "wifi_service.h"
#include "hia_log.h"
#include "mqtt_report.h"

#include "main_screens.h"

bool hia_interface_get_network_is_connected(void)
{
    //HIA_LOG_DEBUG("hia_interface_get_network_is_connected");
    return hia_get_network_is_connected();
}

bool hia_interface_get_mqtt_is_connected(void)
{
    // HIA_LOG_DEBUG("hia_interface_get_mqtt_is_connected");
    return aws_is_connected();
}

bool hia_interface_get_wifi_signal_strength(int16_t* rssi)
{
    // HIA_LOG_DEBUG("hia_interface_get_wifi_signal_strength");
    return hia_get_wifi_signal_strength(rssi);
}

bool hia_interface_get_wifi_packet_error_rate(float* per)
{
    // HIA_LOG_DEBUG("hia_interface_get_wifi_packet_error_rate");
    return hia_get_wifi_packet_error_rate(per);
}

bool hia_interface_get_wifi_band(uint8_t* band)
{
    // HIA_LOG_DEBUG("hia_interface_get_wifi_band");
    return hia_get_wifi_band(band);
}

bool hia_interface_set_mac_request(const char* mac)
{
    // HIA_LOG_DEBUG("hia_interface_set_mac_request");
    return false;
}

void hia_interface_get_mac(char* mac)
{
    // HIA_LOG_DEBUG("hia_interface_get_mac");
    hia_service_get_mac_to_NVS(mac);
}





void hia_interface_set_ota_status(uint8_t status)
{
    // HIA_LOG_DEBUG("hia_interface_set_ota_status");
    
}

void hia_interface_ota_start_request(void)
{
    // HIA_LOG_DEBUG("hia_interface_ota_start_request");
    hia_update_request();
}
void hia_interface_factory_reset(void)
{
    hia_report_factory_reset();
}

void hia_interface_clear_uid(void)
{
    hia_service_set_uid("");
}






//wifi主动调用wifi模块接口
/*******************************wifi->ui status**************************************** */
//ota
void hia_interface_ota_event_callback(OTA_UI_EVENT event, int progress)
{
    // HIA_LOG_DEBUG("hia_interface_ota_event_callback");
    ota_event_callback(event, progress);
}

/*******************************wifi->ui end**************************************** */
