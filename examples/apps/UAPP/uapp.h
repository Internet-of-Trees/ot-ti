#ifndef UAPP_H
#define UAPP_H

/**
 * App Events listed in an enum.
 */
typedef enum
{
    NetworkSetup,       // OT Network Setup (on data change)
    NetworkJoined,      // OT Network Joined a Network
    NetworkJoinFailed,  // OT Network Joining failure
    DeviceRoleChanged,  // OT Network Devise changed role
    OADRegister,        // OAD Event oad/reg
    OADQueue,           // OAD Queue updated
} appEvent_e;

/**
 * @fn OAD_task
 *
 * @brief OAD task using OpenThread stack
 *
 * @param arg0 Unused.
 * @return None
 */
void OAD_task(void *pvParameters);

/**
 * @fn app_postEvt
 *
 * @brief Append an event to the queue handled by OAD_task
 *
 * @param event     The event to append.
 *
 * @return None
 */
void app_postEvt(appEvent_e event);
#endif
