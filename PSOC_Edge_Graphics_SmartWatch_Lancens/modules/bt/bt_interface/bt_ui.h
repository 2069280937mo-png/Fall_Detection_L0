#ifndef __BT_UI_H_
#define __BT_UI_H_

#include <stdint.h>
#include <stdbool.h>

//ui主动调用bt模块接口

void hia_interface_get_bt_mac(char* mac);
bool hia_interface_get_bt_is_connected(void);
bool hia_interface_get_bt_signal_strength(int16_t* rssi);


#endif /* __BT_UI_H_ */
    