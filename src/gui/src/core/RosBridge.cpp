#include "gui/core/RosBridge.hpp"
#include <QApplication>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <rclcpp/parameter_client.hpp>

RosBridge *RosBridge::instance_ = nullptr;

RosBridge::RosBridge() : initialized_(false), spinning_(false) {}

RosBridge::~RosBridge() { shutdown(); }

RosBridge *RosBridge::instance() {
  if (!instance_) {
    instance_ = new RosBridge();
  }
  return instance_;
}

void RosBridge::initialize(int argc, char *argv[]) {
  if (initialized_) {
    return;
  }

  if (!rclcpp::ok()) {
    rclcpp::init(argc, argv);
  }

  ros_node_ = rclcpp::Node::make_shared("gui_node");
  initialized_ = true;

  emit connectionStatusChanged(true);
  RCLCPP_INFO(ros_node_->get_logger(), "RosBridge initialized");
}

void RosBridge::shutdown() {
  if (!initialized_) {
    return;
  }

  spinning_ = false;

  if (spin_thread_.joinable()) {
    spin_thread_.join();
  }

  subscriptions_.clear();
  publishers_.clear();
  clients_.clear();

  ros_node_.reset();

  if (rclcpp::ok()) {
    rclcpp::shutdown();
  }

  initialized_ = false;
  emit connectionStatusChanged(false);
}

void RosBridge::spin() {
  if (!initialized_ || spinning_) {
    return;
  }

  spinning_ = true;
  spin_thread_ = std::thread([this]() {
    while (spinning_ && rclcpp::ok()) {
      rclcpp::spin_some(ros_node_);
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  });
}

void RosBridge::subscribeImage(const QString &topic, const QString &sensorId) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<sensor_msgs::msg::Image>(
      topic.toStdString(), rclcpp::QoS(10),
      [this, sensorId](const sensor_msgs::msg::Image::SharedPtr msg) {
        imageCallback(msg, sensorId);
      });

  subscriptions_[topic] = sub;
  RCLCPP_INFO(ros_node_->get_logger(), "Subscribed to image topic: %s",
              topic.toStdString().c_str());
}

void RosBridge::subscribeRenderedImage(const QString &topic, const QString &cameraId) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<sensor_msgs::msg::Image>(
      topic.toStdString(), rclcpp::QoS(10),
      [this, cameraId](const sensor_msgs::msg::Image::SharedPtr msg) {
        renderedImageCallback(msg, cameraId);
      });

  subscriptions_[topic] = sub;
  RCLCPP_INFO(ros_node_->get_logger(), "Subscribed to rendered image topic: %s for camera: %s",
              topic.toStdString().c_str(), cameraId.toStdString().c_str());
}

void RosBridge::subscribeAlert(const QString &topic) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<message::msg::Alert>(
      topic.toStdString(), rclcpp::QoS(10),
      [this](const message::msg::Alert::SharedPtr msg) { alertCallback(msg); });

  subscriptions_[topic] = sub;
}

void RosBridge::subscribeAlertArray(const QString &topic) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<message::msg::AlertArray>(
      topic.toStdString(), rclcpp::QoS(10),
      [this](const message::msg::AlertArray::SharedPtr msg) {
        alertArrayCallback(msg);
      });

  subscriptions_[topic] = sub;
}

void RosBridge::subscribeInferenceResult(const QString &topic) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<message::msg::InferenceResult>(
      topic.toStdString(), rclcpp::QoS(10),
      [this](const message::msg::InferenceResult::SharedPtr msg) {
        inferenceCallback(msg);
      });

  subscriptions_[topic] = sub;
  RCLCPP_INFO(ros_node_->get_logger(),
              "Subscribed to inference result topic: %s",
              topic.toStdString().c_str());
}

void RosBridge::subscribeSyncStatus(const QString &topic) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<std_msgs::msg::Bool>(
      topic.toStdString(), rclcpp::QoS(10),
      [this](const std_msgs::msg::Bool::SharedPtr msg) {
        syncStatusCallback(msg);
      });

  subscriptions_[topic] = sub;
}

void RosBridge::subscribeGPS(const QString &topic) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub = ros_node_->create_subscription<sensor_msgs::msg::NavSatFix>(
      topic.toStdString(), rclcpp::QoS(10),
      [this](const sensor_msgs::msg::NavSatFix::SharedPtr msg) {
        gpsCallback(msg);
      });

  subscriptions_[topic] = sub;
}

void RosBridge::subscribeDiagnostics(const QString &topic) {
  if (!initialized_)
    return;

  std::lock_guard<std::mutex> lock(mutex_);

  if (subscriptions_.find(topic) != subscriptions_.end()) {
    return;
  }

  auto sub =
      ros_node_->create_subscription<diagnostic_msgs::msg::DiagnosticArray>(
          topic.toStdString(), rclcpp::QoS(10),
          [this](const diagnostic_msgs::msg::DiagnosticArray::SharedPtr msg) {
            diagnosticCallback(msg);
          });

  subscriptions_[topic] = sub;
}

void RosBridge::unsubscribe(const QString &topic) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto it = subscriptions_.find(topic);
  if (it != subscriptions_.end()) {
    subscriptions_.erase(it);
  }
}

void RosBridge::publishAlertEnable(bool enable) {
  if (!initialized_)
    return;

  QString topic = "/alert_rule_engine_node/enable";

  if (publishers_.find(topic) == publishers_.end()) {
    auto pub = ros_node_->create_publisher<std_msgs::msg::Bool>(
        topic.toStdString(), rclcpp::QoS(10));
    publishers_[topic] = pub;
  }

  auto msg = std_msgs::msg::Bool();
  msg.data = enable;

  auto pub = std::dynamic_pointer_cast<rclcpp::Publisher<std_msgs::msg::Bool>>(
      publishers_[topic]);
  if (pub) {
    pub->publish(msg);
  }
}

void RosBridge::callSwitchModel(
    const QString &modelType, const QString &modelPath, const QString &device,
    std::function<void(bool success, const QString &message)> callback) {
  if (!initialized_) {
    if (callback)
      callback(false, "ROS not initialized");
    return;
  }

  auto client = ros_node_->create_client<inference::srv::SwitchModel>(
      "/inference_node/switch_model");

  if (!client->wait_for_service(std::chrono::seconds(5))) {
    if (callback)
      callback(false, "Service not available");
    return;
  }

  auto request = std::make_shared<inference::srv::SwitchModel::Request>();
  request->model_type = modelType.toStdString();
  request->model_path = modelPath.toStdString();
  request->device = device.toStdString();

  client->async_send_request(
      request,
      [callback](
          rclcpp::Client<inference::srv::SwitchModel>::SharedFuture future) {
        auto response = future.get();
        if (callback) {
          callback(response->success,
                   QString::fromStdString(response->message));
        }
      });
}

void RosBridge::callQueryLogs(
    std::function<void(bool success, const QString &result)> callback) {
  if (!initialized_) {
    if (callback)
      callback(false, "ROS not initialized");
    return;
  }

  auto client = ros_node_->create_client<std_srvs::srv::Trigger>(
      "/audit_logger_node/query");

  if (!client->wait_for_service(std::chrono::seconds(5))) {
    if (callback)
      callback(false, "Service not available");
    return;
  }

  auto request = std::make_shared<std_srvs::srv::Trigger::Request>();

  client->async_send_request(
      request,
      [callback](rclcpp::Client<std_srvs::srv::Trigger>::SharedFuture future) {
        auto response = future.get();
        if (callback) {
          callback(response->success,
                   QString::fromStdString(response->message));
        }
      });
}

void RosBridge::callExportLogs(
    const QString &exportPath,
    std::function<void(bool success, const QString &result)> callback) {
  if (!initialized_) {
    if (callback)
      callback(false, "ROS not initialized");
    return;
  }

  (void)exportPath; // 避免未使用参数警告

  auto client = ros_node_->create_client<std_srvs::srv::Trigger>(
      "/audit_logger_node/export");

  if (!client->wait_for_service(std::chrono::seconds(5))) {
    if (callback)
      callback(false, "Service not available");
    return;
  }

  auto request = std::make_shared<std_srvs::srv::Trigger::Request>();

  client->async_send_request(
      request,
      [callback](rclcpp::Client<std_srvs::srv::Trigger>::SharedFuture future) {
        auto response = future.get();
        if (callback) {
          callback(response->success,
                   QString::fromStdString(response->message));
        }
      });
}

void RosBridge::callCleanupLogs(
    std::function<void(bool success, const QString &result)> callback) {
  if (!initialized_) {
    if (callback)
      callback(false, "ROS not initialized");
    return;
  }

  auto client = ros_node_->create_client<std_srvs::srv::Trigger>(
      "/audit_logger_node/cleanup");

  if (!client->wait_for_service(std::chrono::seconds(5))) {
    if (callback)
      callback(false, "Service not available");
    return;
  }

  auto request = std::make_shared<std_srvs::srv::Trigger::Request>();

  client->async_send_request(
      request,
      [callback](rclcpp::Client<std_srvs::srv::Trigger>::SharedFuture future) {
        auto response = future.get();
        if (callback) {
          callback(response->success,
                   QString::fromStdString(response->message));
        }
      });
}

void RosBridge::setParameter(const QString &node, const QString &param,
                             const QVariant &value) {
  if (!initialized_)
    return;

  auto client = std::make_shared<rclcpp::AsyncParametersClient>(
      ros_node_, node.toStdString());

  if (!client->wait_for_service(std::chrono::seconds(2))) {
    RCLCPP_WARN(ros_node_->get_logger(),
                "Parameter service not available for node: %s",
                node.toStdString().c_str());
    return;
  }

  rclcpp::Parameter ros_param;

  if (value.typeId() == QMetaType::Type::Bool) {
    ros_param = rclcpp::Parameter(param.toStdString(), value.toBool());
  } else if (value.typeId() == QMetaType::Type::Int) {
    ros_param = rclcpp::Parameter(param.toStdString(), value.toInt());
  } else if (value.typeId() == QMetaType::Type::Double) {
    ros_param = rclcpp::Parameter(param.toStdString(), value.toDouble());
  } else if (value.typeId() == QMetaType::Type::QString) {
    ros_param =
        rclcpp::Parameter(param.toStdString(), value.toString().toStdString());
  } else {
    RCLCPP_WARN(ros_node_->get_logger(), "Unsupported parameter type for: %s",
                param.toStdString().c_str());
    return;
  }

  client->set_parameters({ros_param});
}

QVariant RosBridge::getParameter(const QString &node, const QString &param,
                                 const QVariant &defaultValue) {
  if (!initialized_)
    return defaultValue;

  auto client = std::make_shared<rclcpp::AsyncParametersClient>(
      ros_node_, node.toStdString());

  if (!client->wait_for_service(std::chrono::seconds(2))) {
    return defaultValue;
  }

  auto future = client->get_parameters({param.toStdString()});

  if (future.wait_for(std::chrono::seconds(2)) == std::future_status::ready) {
    auto params = future.get();
    if (!params.empty()) {
      auto &p = params[0];
      switch (p.get_type()) {
      case rclcpp::ParameterType::PARAMETER_BOOL:
        return p.as_bool();
      case rclcpp::ParameterType::PARAMETER_INTEGER:
        return static_cast<qlonglong>(p.as_int());
      case rclcpp::ParameterType::PARAMETER_DOUBLE:
        return p.as_double();
      case rclcpp::ParameterType::PARAMETER_STRING:
        return QString::fromStdString(p.as_string());
      default:
        break;
      }
    }
  }

  return defaultValue;
}

QImage RosBridge::toQImage(const sensor_msgs::msg::Image &msg) {
  try {
    cv_bridge::CvImageConstPtr cv_ptr;

    if (msg.encoding == "rgb8" || msg.encoding == "bgr8") {
      auto msg_ptr = std::make_shared<sensor_msgs::msg::Image>(msg);
      cv_ptr = cv_bridge::toCvShare(msg_ptr);
    } else {
      cv_ptr = cv_bridge::toCvCopy(msg, "bgr8");
    }

    const cv::Mat &mat = cv_ptr->image;

    QImage::Format format;
    if (mat.type() == CV_8UC3) {
      format = QImage::Format_RGB888;
    } else if (mat.type() == CV_8UC1) {
      format = QImage::Format_Grayscale8;
    } else {
      return QImage();
    }

    QImage image(mat.data, mat.cols, mat.rows, mat.step, format);

    if (msg.encoding == "bgr8") {
      image = image.rgbSwapped();
    }

    return image.copy();

  } catch (const cv_bridge::Exception &e) {
    RCLCPP_ERROR(ros_node_->get_logger(), "cv_bridge exception: %s", e.what());
    return QImage();
  }
}

void RosBridge::imageCallback(const sensor_msgs::msg::Image::SharedPtr msg,
                              const QString &sensorId) {
  QImage image = toQImage(*msg);
  if (!image.isNull()) {
    emit imageReceived(sensorId, image,
                       static_cast<qint64>(msg->header.stamp.sec) *
                               1000000000LL +
                           msg->header.stamp.nanosec);
  }
}

void RosBridge::renderedImageCallback(
    const sensor_msgs::msg::Image::SharedPtr msg, const QString &cameraId) {
  QImage image = toQImage(*msg);
  if (!image.isNull()) {
    emit renderedImageReceived(
        cameraId, image,
        static_cast<qint64>(msg->header.stamp.sec) * 1000000000LL +
            msg->header.stamp.nanosec);
  }
}

void RosBridge::alertCallback(const message::msg::Alert::SharedPtr msg) {
  emit alertReceived(*msg);
}

void RosBridge::alertArrayCallback(
    const message::msg::AlertArray::SharedPtr msg) {
  emit alertArrayReceived(*msg);
}

void RosBridge::inferenceCallback(
    const message::msg::InferenceResult::SharedPtr msg) {
  emit inferenceReceived(QString::fromStdString(msg->source_camera_id), *msg);
}

void RosBridge::syncStatusCallback(const std_msgs::msg::Bool::SharedPtr msg) {
  emit syncStatusChanged(msg->data);
}

void RosBridge::gpsCallback(const sensor_msgs::msg::NavSatFix::SharedPtr msg) {
  emit gpsUpdated(msg->latitude, msg->longitude, msg->altitude, 0.0, 0.0);
}

void RosBridge::diagnosticCallback(
    const diagnostic_msgs::msg::DiagnosticArray::SharedPtr msg) {
  for (const auto &status : msg->status) {
    QString level;
    switch (status.level) {
    case diagnostic_msgs::msg::DiagnosticStatus::OK:
      level = "OK";
      break;
    case diagnostic_msgs::msg::DiagnosticStatus::WARN:
      level = "WARN";
      break;
    case diagnostic_msgs::msg::DiagnosticStatus::ERROR:
      level = "ERROR";
      break;
    default:
      level = "STALE";
      break;
    }
    emit diagnosticReceived(QString::fromStdString(status.name), level,
                            QString::fromStdString(status.message));
  }
}
