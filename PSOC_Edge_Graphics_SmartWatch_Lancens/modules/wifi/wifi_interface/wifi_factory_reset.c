#include "wifi_factory_reset.h"

#include "wifi_Provision.h"
#include "wifi_service.h"
#include "aws.h"
#include "cy_syslib.h"
#include "app_bt_bonding.h"

bool wifi_factory_reset_clear_wifi_data(void)
{
    bool ok = true;
    bool step_ok = false;

    printf("wifi_factory_reset_clear_wifi_data start\n");
    /* Clear BLE bonding data */
    step_ok = (app_bt_delete_bond_info() == CY_RSLT_SUCCESS);
    printf("[factory_reset] clear bt bond info: %d\n", step_ok ? 1 : 0);
    ok = ok && step_ok;

    step_ok = hia_remove_provision_all_network();
    printf("[factory_reset] clear wifi list: %d\n", step_ok ? 1 : 0);
    ok = ok && step_ok;

    step_ok = hia_service_set_aws_thingName("");
    printf("[factory_reset] clear thingName: %d\n", step_ok ? 1 : 0);
    ok = ok && step_ok;

    step_ok = hia_service_set_aws_certificateValidityTs(0);
    printf("[factory_reset] clear cert ts: %d\n", step_ok ? 1 : 0);
    ok = ok && step_ok;

    hia_service_SetNode(HIA_NODE_UNKNOWN);
    printf("[factory_reset] set node unknown: 1\n");

    step_ok = aws_factory_reset_clear_flash();
    printf("[factory_reset] clear aws flash: %d\n", step_ok ? 1 : 0);
    ok = ok && step_ok;

    printf("wifi_factory_reset_clear_wifi_data result=%d\n", ok ? 1 : 0);
    return ok;
}
