#include "User_Pin_Map.h"
uint8_t Pin_to_HW[PORT_INDEX_MAX][MAX_PIN_NUM] = {0};
uint8_t Pin_Register(SH_GPIO_Port* port,uint8_t pin_num,HW_TYPES HW_TYPE,uint8_t HW_index){
    uint8_t portindex = Port_to_Index(port);
    if(!is_Pin_Free(portindex,pin_num)) return 1;
    
    Pin_to_HW[portindex][pin_num] = ((uint8_t)(HW_TYPE)<<(4))|(HW_index);
    
    
    return 0;
}
