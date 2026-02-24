#include "sensor/BaseLidar.h"

BaseLidar::BaseLidar() {
}

BaseLidar::~BaseLidar() {
}

const char* BaseLidar::getType() const {
    return "LiDAR";
}