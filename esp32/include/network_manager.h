#pragma once

void setupNetwork();
void keepNetworkAlive();
void publishFoodLevel(int percentage);
void publishDeviceStatus(bool pirDetected, bool servoOpen);
void publishCurrentConfig();