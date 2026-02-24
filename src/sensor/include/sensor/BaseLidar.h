#ifndef BASE_LIDAR_H
#define BASE_LIDAR_H

#include "sensor/BaseSensor.h"

/**
 * @class BaseLidar
 * @brief Base class for all LiDAR sensors
 * 
 * This class extends BaseSensor to provide LiDAR-specific functionality.
 */
class BaseLidar : public BaseSensor {
public:
    /**
     * @brief Constructor
     */
    BaseLidar();
    
    /**
     * @brief Destructor
     */
    virtual ~BaseLidar();
    
    /**
     * @brief Get the LiDAR point cloud data
     * @param[out] points Pointer to store point cloud data
     * @param[out] count Number of points in the cloud
     * @return true if data is available, false otherwise
     */
    virtual bool getPointCloud(float*& points, int& count) = 0;
    
    /**
     * @brief Get the maximum range of the LiDAR
     * @return Maximum range in meters
     */
    virtual float getMaxRange() const = 0;
    
    /**
     * @brief Get the sensor type
     * @return String representation of the sensor type
     */
    virtual const char* getType() const override;
};

#endif // LIDAR_BASE_H