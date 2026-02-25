#ifndef BASE_SENSOR_H
#define BASE_SENSOR_H

#include <string>
#include <memory>
#include <functional>
#include <mutex>

namespace rclcpp {
class Node;
class TimerBase;
}

class BaseSensor {
public:
    enum class ConnectionStatus {
        DISCONNECTED,
        CONNECTING,
        CONNECTED,
        RECONNECTING,
        ERROR
    };
    
    using StatusCallback = std::function<void(ConnectionStatus, const std::string&)>;
    
    BaseSensor();
    
    virtual ~BaseSensor();
    
    virtual bool initialize() = 0;
    
    virtual bool start() = 0;
    
    virtual void stop() = 0;
    
    virtual bool isRunning() const = 0;
    
    virtual const char* getType() const = 0;
    
    virtual const char* getStatus() const = 0;
    
    void setNodeHandle(std::shared_ptr<rclcpp::Node> node);
    
    std::shared_ptr<rclcpp::Node> getNodeHandle() const;
    
    std::string getSensorName() const;
    
    std::string getSensorType() const;
    
    std::string getSensorId() const;
    
    std::string getTopicName() const;
    
    std::string getFrameId() const;
    
    void setSensorName(const std::string& name);
    
    void setSensorType(const std::string& type);
    
    void setSensorId(const std::string& id);
    
    void setTopicName(const std::string& topic);
    
    void setFrameId(const std::string& frame_id);
    
    virtual ConnectionStatus getConnectionStatus() const;
    
    virtual bool isConnected() const;
    
    virtual bool reconnect();
    
    void setMaxReconnectAttempts(int max);
    
    int getMaxReconnectAttempts() const;
    
    void setReconnectInterval(int ms);
    
    int getReconnectInterval() const;
    
    int getReconnectCount() const;
    
    void resetReconnectCount();
    
    std::string getLastError() const;
    
    void clearLastError();
    
    void setStatusCallback(StatusCallback callback);
    
    static const char* connectionStatusToString(ConnectionStatus status);

protected:
    std::shared_ptr<rclcpp::Node> node_handle_;
    
    std::string sensor_name_;
    
    std::string sensor_type_;
    
    std::string sensor_id_;
    
    std::string topic_name_;
    
    std::string frame_id_;
    
    bool m_running;
    
    ConnectionStatus connection_status_ = ConnectionStatus::DISCONNECTED;
    
    int reconnect_attempts_ = 0;
    
    int max_reconnect_attempts_ = 5;
    
    int reconnect_interval_ms_ = 1000;
    
    std::string last_error_;
    
    StatusCallback status_callback_;
    
    std::shared_ptr<rclcpp::TimerBase> reconnect_timer_;
    
    mutable std::mutex status_mutex_;
    
    virtual bool tryReconnect() = 0;
    
    void setConnectionStatus(ConnectionStatus status, const std::string& message = "");
    
    void startReconnectTimer();
    
    void stopReconnectTimer();
    
    void reconnectTimerCallback();
};

#endif // BASE_SENSOR_H
