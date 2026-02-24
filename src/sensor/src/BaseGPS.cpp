#include "sensor/BaseGPS.h"

BaseGPS::BaseGPS() {
}

BaseGPS::~BaseGPS() {
}

const char* BaseGPS::getType() const {
    return "GPS";
}