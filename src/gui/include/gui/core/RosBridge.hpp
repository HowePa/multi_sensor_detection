#ifndef GUI__CORE__ROS_BRIDGE_HPP_
#define GUI__CORE__ROS_BRIDGE_HPP_

#include <QObject>
#include <QImage>
#include <QString>
#include <QVariant>
#include <QDateTime>
#include <memory>
#include <functional>
#include <map>
#include <thread>
#include <mutex>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <std_msgs/msg/bool.hpp>
#include <diagnostic_msgs/msg/diagnostic_array.hpp>
#include <message/msg/alert.hpp>
#include <message/msg/alert_array.hpp>
#include <message/msg/inference_result.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <inference/srv/switch_model.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <std_srvs/srv/set_bool.hpp>

class RosBridge : public QObject
{
    Q_OBJECT

public:
    static RosBridge* instance();
    
    void initialize(int argc, char* argv[]);
    void shutdown();
    void spin();
    
    void subscribeImage(const QString& topic, const QString& sensorId);
    void subscribeRenderedImage(const QString& topic, const QString& cameraId);
    void subscribeAlert(const QString& topic);
    void subscribeAlertArray(const QString& topic);
    void subscribeInferenceResult(const QString& topic);
    void subscribeSyncStatus(const QString& topic);
    void subscribeGPS(const QString& topic);
    void subscribeDiagnostics(const QString& topic);
    
    void unsubscribe(const QString& topic);
    
    void publishAlertEnable(bool enable);
    
    void callSwitchModel(const QString& modelType, const QString& modelPath, const QString& device,
                         std::function<void(bool success, const QString& message)> callback);
    void callQueryLogs(std::function<void(bool success, const QString& result)> callback);
    void callExportLogs(const QString& exportPath, std::function<void(bool success, const QString& result)> callback);
    void callCleanupLogs(std::function<void(bool success, const QString& result)> callback);
    
    void setParameter(const QString& node, const QString& param, const QVariant& value);
    QVariant getParameter(const QString& node, const QString& param, const QVariant& defaultValue = QVariant());
    
    bool isInitialized() const { return initialized_; }
    rclcpp::Node::SharedPtr getNode() const { return ros_node_; }

signals:
    void imageReceived(QString sensorId, QImage image, qint64 timestamp);
    void renderedImageReceived(QString cameraId, QImage image, qint64 timestamp);
    void alertReceived(message::msg::Alert alert);
    void alertArrayReceived(message::msg::AlertArray alerts);
    void inferenceReceived(QString cameraId, message::msg::InferenceResult result);
    void syncStatusChanged(bool isSyncing);
    void gpsUpdated(double lat, double lon, double alt, double speed, double heading);
    void diagnosticReceived(QString node, QString level, QString message);
    void connectionStatusChanged(bool connected);
    void errorOccurred(QString error);

private:
    RosBridge();
    ~RosBridge();
    
    QImage toQImage(const sensor_msgs::msg::Image& msg);
    
    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg, const QString& sensorId);
    void renderedImageCallback(const sensor_msgs::msg::Image::SharedPtr msg, const QString& cameraId);
    void alertCallback(const message::msg::Alert::SharedPtr msg);
    void alertArrayCallback(const message::msg::AlertArray::SharedPtr msg);
    void inferenceCallback(const message::msg::InferenceResult::SharedPtr msg);
    void syncStatusCallback(const std_msgs::msg::Bool::SharedPtr msg);
    void gpsCallback(const sensor_msgs::msg::NavSatFix::SharedPtr msg);
    void diagnosticCallback(const diagnostic_msgs::msg::DiagnosticArray::SharedPtr msg);
    
    rclcpp::Node::SharedPtr ros_node_;
    std::map<QString, rclcpp::SubscriptionBase::SharedPtr> subscriptions_;
    std::map<QString, rclcpp::PublisherBase::SharedPtr> publishers_;
    std::map<QString, rclcpp::ClientBase::SharedPtr> clients_;
    
    std::thread spin_thread_;
    std::mutex mutex_;
    bool initialized_;
    bool spinning_;
    
    static RosBridge* instance_;
};

#endif
