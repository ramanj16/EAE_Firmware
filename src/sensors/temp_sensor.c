#include "temp_sensor.h"

static int temp_sensor = 0;

//*************************************************************************************************
//  GetTempSensor()
//*************************************************************************************************
//! @brief    Get the current temperature sensor 
//! @details  
//!
//! @return   return temperature sensor value
//*************************************************************************************************
int GetTempSensor()
{
    return temp_sensor;
}

//*************************************************************************************************
//  SetTempSensor()
//*************************************************************************************************
//! @brief               Set the current temperature sensor 
//! @details  
//!
//! @param[in]  data:    value to set for temperature sensor 
//!
//*************************************************************************************************
void SetTempSensor(int data)
{

    // if data is negative then use random value
    // during controller simulation, this may or may not be used

    if(data < 0)
    {
        // placeholder for random/simulated value
        temp_sensor = 25;
        return;
    }

    // otherwise use the provided value
    temp_sensor = data;
}