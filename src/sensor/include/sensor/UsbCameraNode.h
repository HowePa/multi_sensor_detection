#ifndef USB_CAMERA_NODE_H
#define USB_CAMERA_NODE_H

#include "sensor/BaseCamera.h"
#include "rclcpp/rclcpp.hpp"

/**
 * @class UsbCameraNode
 * @brief Class for USB camera sensor node
 * 
 * This class extends rclcpp::Node and BaseCamera to provide USB camera-specific functionality as a ROS 2 node.
 */
class UsbCameraNode : public rclcpp::Node, public BaseCamera {
public:
    /**
     * @brief Constructor
     * @param deviceId USB device ID
     */
    explicit UsbCameraNode(int deviceId = 0);
    
    /**
     * @brief Destructor
     */
    virtual ~UsbCameraNode();
    
    /**
     * @brief Initialize the USB camera
     * @return true if initialization succeeds, false otherwise
     */
    virtual bool initialize() override;
    
    /**
     * @brief Start the USB camera
     * @return true if camera starts successfully, false otherwise
     */
    virtual bool start() override;
    
    /**
     * @brief Stop the USB camera
     */
    virtual void stop() override;
    
    /**
     * @brief Check if the USB camera is running
     * @return true if camera is running, false otherwise
     */
    virtual bool isRunning() const override;
    
    /**
     * @brief Capture an image
     * @return true if capture succeeds, false otherwise
     */
    virtual bool capture() override;
    
    /**
     * @brief Get the captured image data
     * @param[out] data Pointer to store image data
     * @param[out] width Width of the image
     * @param[out] height Height of the image
     * @return true if data is available, false otherwise
     */
    virtual bool getImageData(unsigned char*& data, int& width, int& height) override;
    
    /**
     * @brief Set the camera resolution
     * @param width Desired width
     * @param height Desired height
     * @return true if resolution is set successfully, false otherwise
     */
    virtual bool setResolution(int width, int height) override;
    
    /**
     * @brief Get the sensor status
     * @return String representation of the sensor status
     */
    virtual const char* getStatus() const override;
    
private:
    /**
     * @brief USB device ID
     */
    int m_deviceId;
    
    /**
     * @brief Current width of the camera
     */
    int m_width;
    
    /**
     * @brief Current height of the camera
     */
    int m_height;
    
    /**
     * @brief Image data buffer
     */
    unsigned char* m_imageData;
    
    /**
     * @brief Flag indicating if image is available
     */
    bool m_imageAvailable;
};

#endif // USB_CAMERA_H