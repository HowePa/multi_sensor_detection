#ifndef BASE_SENSOR_H
#define BASE_SENSOR_H

/**
 * @class BaseSensor
 * @brief Base class for all sensor types
 * 
 * This class provides a common interface for all sensor types, including
 * initialization, data collection, and sensor state management.
 */
class BaseSensor {
public:
    /**
     * @brief Constructor
     */
    BaseSensor();
    
    /**
     * @brief Destructor
     */
    virtual ~BaseSensor();
    
    /**
     * @brief Initialize the sensor
     * @return true if initialization succeeds, false otherwise
     */
    virtual bool initialize() = 0;
    
    /**
     * @brief Start the sensor
     * @return true if sensor starts successfully, false otherwise
     */
    virtual bool start() = 0;
    
    /**
     * @brief Stop the sensor
     */
    virtual void stop() = 0;
    
    /**
     * @brief Check if the sensor is running
     * @return true if sensor is running, false otherwise
     */
    virtual bool isRunning() const = 0;
    
    /**
     * @brief Get the sensor type
     * @return String representation of the sensor type
     */
    virtual const char* getType() const = 0;
    
    /**
     * @brief Get the sensor status
     * @return String representation of the sensor status
     */
    virtual const char* getStatus() const = 0;
    
protected:
    /**
     * @brief Sensor running status
     */
    bool m_running;
};

#endif // BASE_SENSOR_H