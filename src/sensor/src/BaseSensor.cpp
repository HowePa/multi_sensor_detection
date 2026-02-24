#include "sensor/BaseSensor.h"

BaseSensor::BaseSensor() : m_running(false) {
}

BaseSensor::~BaseSensor() {
    // Derived classes should handle stopping in their destructors
}