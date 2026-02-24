#ifndef VIRTUAL_GPS_NODE_H
#define VIRTUAL_GPS_NODE_H

#include "sensor/BaseGPS.h"
#include "rclcpp/rclcpp.hpp"

/**
 * @class VirtualGPSNode
 * @brief Class for virtual GPS sensor node
 * 
 * This class extends rclcpp::Node and BaseGPS to provide virtual GPS functionality for testing as a ROS 2 node.
 */
class VirtualGPSNode : public rclcpp::Node, public BaseGPS {
public:
    /**
     * @brief Constructor
     */
    VirtualGPSNode();
    
    /**
     * @brief Destructor
     */
    virtual ~VirtualGPSNode();
    
    /**
     * @brief Initialize the virtual GPS
     * @return true if initialization succeeds, false otherwise
     */
    virtual bool initialize() override;
    
    /**
     * @brief Start the virtual GPS
     * @return true if GPS starts successfully, false otherwise
     */
    virtual bool start() override;
    
    /**
     * @brief Stop the virtual GPS
     */
    virtual void stop() override;
    
    /**
     * @brief Check if the virtual GPS is running
     * @return true if GPS is running, false otherwise
     */
    virtual bool isRunning() const override;
    
    /**
     * @brief Get the current GPS position
     * @param[out] latitude Latitude in degrees
     * @param[out] longitude Longitude in degrees
     * @param[out] altitude Altitude in meters
     * @return true if position is available, false otherwise
     */
    virtual bool getPosition(double& latitude, double& longitude, double& altitude) override;
    
    /**
     * @brief Get the current GPS velocity
     * @param[out] speed Speed in meters per second
     * @param[out] heading Heading in degrees
     * @return true if velocity is available, false otherwise
     */
    virtual bool getVelocity(double& speed, double& heading) override;
    
    /**
     * @brief Get the sensor status
     * @return String representation of the sensor status
     */
    virtual const char* getStatus() const override;
    
private:
    /**
     * @brief Current latitude
     */
    double m_latitude;
    
    /**
     * @brief Current longitude
     */
    double m_longitude;
    
    /**
     * @brief Current altitude
     */
    double m_altitude;
    
    /**
     * @brief Current speed
     */
    double m_speed;
    
    /**
     * @brief Current heading
     */
    double m_heading;
};

#endif // VIRTUAL_GPS_H