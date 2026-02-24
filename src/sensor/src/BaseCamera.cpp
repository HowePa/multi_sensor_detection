#include "sensor/BaseCamera.h"

BaseCamera::BaseCamera() {
}

BaseCamera::~BaseCamera() {
}

const char* BaseCamera::getType() const {
    return "Camera";
}