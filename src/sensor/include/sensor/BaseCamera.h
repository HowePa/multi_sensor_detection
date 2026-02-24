#ifndef BASE_CAMERA_H
#define BASE_CAMERA_H

#include "sensor/BaseSensor.h"

/**
 * @class BaseCamera
 * @brief Base class for all camera sensors
 * 
 * This class extends BaseSensor to provide camera-specific functionality.
 */
class BaseCamera : public BaseSensor {
public:
    /**
     * @brief Constructor
     */
    BaseCamera();
    
    /**
     * @brief Destructor
     */
    virtual ~BaseCamera();
    
    /**
     * @brief Capture an image
     * @return true if capture succeeds, false otherwise
     */
    virtual bool capture() = 0;
    
    /**
     * @brief Get the captured image data
     * @param[out] data Pointer to store image data
     * @param[out] width Width of the image
     * @param[out] height Height of the image
     * @return true if data is available, false otherwise
     */
    virtual bool getImageData(unsigned char*& data, int& width, int& height) = 0;
    
    /**
     * @brief Set the camera resolution
     * @param width Desired width
     * @param height Desired height
     * @return true if resolution is set successfully, false otherwise
     */
    virtual bool setResolution(int width, int height) = 0;
    
    /**
     * @brief Get the sensor type
     * @return String representation of the sensor type
     */
    virtual const char* getType() const override;
};

#endif // CAMERA_BASE_H