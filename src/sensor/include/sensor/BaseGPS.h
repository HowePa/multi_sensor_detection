#ifndef BASE_GPS_H
#define BASE_GPS_H

#include "sensor/BaseSensor.h"

/**
 * @class BaseGPS
 * @brief Base class for all GPS sensors
 * 
 * This class extends BaseSensor to provide GPS-specific functionality.
 */
class BaseGPS : public BaseSensor {
public:
    /**
     * @brief Constructor
     */
    BaseGPS();
    
    /**
     * @brief Destructor
     */
    virtual ~BaseGPS();
    
    /**
     * @brief Get the current GPS position
     * @param[out] latitude Latitude in degrees
     * @param[out] longitude Longitude in degrees
     * @param[out] altitude Altitude in meters
     * @return true if position is available, false otherwise
     */
    virtual bool getPosition(double& latitude, double& longitude, double& altitude) = 0;
    
    /**
     * @brief Get the current GPS velocity
     * @param[out] speed Speed in meters per second
     * @param[out] heading Heading in degrees
     * @return true if velocity is available, false otherwise
     */
    virtual bool getVelocity(double& speed, double& heading) = 0;
    
    /**
     * @brief Get the sensor type
     * @return String representation of the sensor type
     */
    virtual const char* getType() const override;
};

#endif // GPS_BASE_H