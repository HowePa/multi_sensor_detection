#ifndef VIRTUAL_LIDAR_NODE_H
#define VIRTUAL_LIDAR_NODE_H

#include "sensor/BaseLidar.h"
#include "rclcpp/rclcpp.hpp"

/**
 * @class VirtualLidarNode
 * @brief Class for virtual LiDAR sensor node
 * 
 * This class extends rclcpp::Node and BaseLidar to provide virtual LiDAR functionality for testing as a ROS 2 node.
 */
class VirtualLidarNode : public rclcpp::Node, public BaseLidar {
public:
    /**
     * @brief Constructor
     */
    VirtualLidarNode();
    
    /**
     * @brief Destructor
     */
    virtual ~VirtualLidarNode();
    
    /**
     * @brief Initialize the virtual LiDAR
     * @return true if initialization succeeds, false otherwise
     */
    virtual bool initialize() override;
    
    /**
     * @brief Start the virtual LiDAR
     * @return true if LiDAR starts successfully, false otherwise
     */
    virtual bool start() override;
    
    /**
     * @brief Stop the virtual LiDAR
     */
    virtual void stop() override;
    
    /**
     * @brief Check if the virtual LiDAR is running
     * @return true if LiDAR is running, false otherwise
     */
    virtual bool isRunning() const override;
    
    /**
     * @brief Get the LiDAR point cloud data
     * @param[out] points Pointer to store point cloud data
     * @param[out] count Number of points in the cloud
     * @return true if data is available, false otherwise
     */
    virtual bool getPointCloud(float*& points, int& count) override;
    
    /**
     * @brief Get the maximum range of the LiDAR
     * @return Maximum range in meters
     */
    virtual float getMaxRange() const override;
    
    /**
     * @brief Get the sensor status
     * @return String representation of the sensor status
     */
    virtual const char* getStatus() const override;
    
private:
    /**
     * @brief Maximum range of the LiDAR
     */
    const float m_maxRange;
    
    /**
     * @brief Point cloud data buffer
     */
    float* m_points;
    
    /**
     * @brief Number of points in the cloud
     */
    int m_pointCount;
};

#endif // VIRTUAL_LIDAR_H