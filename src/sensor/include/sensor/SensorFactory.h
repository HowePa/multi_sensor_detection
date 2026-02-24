#ifndef SENSOR_FACTORY_H
#define SENSOR_FACTORY_H

#include "rclcpp/rclcpp.hpp"

/**
 * @class SensorFactory
 * @brief Factory class for creating sensor nodes
 * 
 * This class provides a factory pattern implementation to create different types of sensor nodes.
 */
class SensorFactory {
public:
    /**
     * @brief Create a USB camera node
     * @return Shared pointer to the created USB camera node
     */
    static std::shared_ptr<rclcpp::Node> createUsbCamera();
    
    /**
     * @brief Create a virtual camera node
     * @return Shared pointer to the created virtual camera node
     */
    static std::shared_ptr<rclcpp::Node> createVirtualCamera();
    
    /**
     * @brief Create a virtual GPS node
     * @return Shared pointer to the created virtual GPS node
     */
    static std::shared_ptr<rclcpp::Node> createVirtualGPS();
    
    /**
     * @brief Create a virtual LiDAR node
     * @return Shared pointer to the created virtual LiDAR node
     */
    static std::shared_ptr<rclcpp::Node> createVirtualLidar();
    
    /**
     * @brief Create a sensor node based on type
     * @param sensor_type Type of sensor to create
     * @return Shared pointer to the created sensor node, or nullptr if type is not supported
     */
    static std::shared_ptr<rclcpp::Node> createSensor(const std::string& sensor_type);
};

#endif // SENSOR_FACTORY_H