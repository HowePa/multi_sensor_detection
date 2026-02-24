#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <std_msgs/msg/string.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <string>
#include <memory>
#include <vector>
#include <map>

class VisualizationRendererNode : public rclcpp::Node
{
private:
    // Subscribers
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_subscriber_;
    rclcpp::Subscription<vision_msgs::msg::Detection2DArray>::SharedPtr detections_subscriber_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr alert_subscriber_;
    // Publishers for rendered images
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_publisher_;
    // Parameters
    std::string layout_;
    std::string output_topic_prefix_;
    // Render configuration
    bool enable_bounding_box_;
    int line_width_;
    std::map<std::string, cv::Scalar> color_map_;
    bool enable_label_;
    int font_size_;
    bool show_confidence_;
    bool enable_alert_overlay_;
    int show_level_;
    bool enable_gps_overlay_;
    // Latest data
    cv::Mat latest_image_;
    std::vector<vision_msgs::msg::Detection2D> latest_detections_;
    std::vector<std::string> active_alerts_;

public:
    VisualizationRendererNode() : Node("visualization_renderer_node")
    {
        // Declare parameters
        declare_parameter("layout", "dual_view");
        declare_parameter("output_topic_prefix", "/visualization");
        // Render configuration
        declare_parameter("render_config.bounding_box.enabled", true);
        declare_parameter("render_config.bounding_box.line_width", 2);
        declare_parameter("render_config.label.enabled", true);
        declare_parameter("render_config.label.font_size", 12);
        declare_parameter("render_config.label.show_confidence", true);
        declare_parameter("render_config.alert_overlay.enabled", true);
        declare_parameter("render_config.alert_overlay.show_level", 1);
        declare_parameter("render_config.gps_overlay.enabled", true);

        // Get parameters
        layout_ = get_parameter("layout").as_string();
        output_topic_prefix_ = get_parameter("output_topic_prefix").as_string();
        // Render configuration
        enable_bounding_box_ = get_parameter("render_config.bounding_box.enabled").as_bool();
        line_width_ = get_parameter("render_config.bounding_box.line_width").as_int();
        enable_label_ = get_parameter("render_config.label.enabled").as_bool();
        font_size_ = get_parameter("render_config.label.font_size").as_int();
        show_confidence_ = get_parameter("render_config.label.show_confidence").as_bool();
        enable_alert_overlay_ = get_parameter("render_config.alert_overlay.enabled").as_bool();
        show_level_ = get_parameter("render_config.alert_overlay.show_level").as_int();
        enable_gps_overlay_ = get_parameter("render_config.gps_overlay.enabled").as_bool();

        // Initialize color map
        color_map_["person"] = cv::Scalar(0, 255, 0);    // Green
        color_map_["car"] = cv::Scalar(255, 0, 0);        // Red
        color_map_["truck"] = cv::Scalar(0, 0, 255);      // Blue
        color_map_["bicycle"] = cv::Scalar(255, 255, 0);  // Yellow

        // Create subscribers
        image_subscriber_ = create_subscription<sensor_msgs::msg::Image>(
            "/pipeline/synced/image", 10, 
            std::bind(&VisualizationRendererNode::image_callback, this, std::placeholders::_1));

        detections_subscriber_ = create_subscription<vision_msgs::msg::Detection2DArray>(
            "/inference/result", 10, 
            std::bind(&VisualizationRendererNode::detections_callback, this, std::placeholders::_1));

        alert_subscriber_ = create_subscription<std_msgs::msg::String>(
            "/system/alerts", 10, 
            std::bind(&VisualizationRendererNode::alert_callback, this, std::placeholders::_1));

        // Create publisher
        image_publisher_ = create_publisher<sensor_msgs::msg::Image>("/visualization/rendered_image", 10);

        RCLCPP_INFO(get_logger(), "Visualization renderer node initialized with layout: %s", layout_.c_str());
    }

    void image_callback(const sensor_msgs::msg::Image::SharedPtr image_msg)
    {
        // Convert sensor_msgs/Image to cv::Mat
        cv_bridge::CvImagePtr cv_ptr;
        try {
            cv_ptr = cv_bridge::toCvCopy(image_msg, sensor_msgs::image_encodings::BGR8);
        } catch (cv_bridge::Exception& e) {
            RCLCPP_ERROR(get_logger(), "cv_bridge exception: %s", e.what());
            return;
        }

        // Store latest image
        latest_image_ = cv_ptr->image;

        // Render image
        cv::Mat rendered_image = render_image(cv_ptr->image, latest_detections_);

        // Publish rendered image
        sensor_msgs::msg::Image::SharedPtr rendered_msg = cv_bridge::CvImage(
            image_msg->header, sensor_msgs::image_encodings::BGR8, rendered_image).toImageMsg();
        image_publisher_->publish(*rendered_msg);
    }

    void detections_callback(const vision_msgs::msg::Detection2DArray::SharedPtr detections_msg)
    {
        // Store latest detections
        latest_detections_ = detections_msg->detections;
    }

    void alert_callback(const std_msgs::msg::String::SharedPtr alert_msg)
    {
        // Add alert to active alerts
        active_alerts_.push_back(alert_msg->data);
        // Limit number of active alerts
        if (active_alerts_.size() > 10) {
            active_alerts_.erase(active_alerts_.begin());
        }
    }

    cv::Mat render_image(const cv::Mat& image, const std::vector<vision_msgs::msg::Detection2D>& detections)
    {
        // Create a copy of the image for rendering
        cv::Mat rendered = image.clone();

        // Draw bounding boxes
        if (enable_bounding_box_) {
            for (const auto& detection : detections) {
                // Get class name and confidence
                std::string class_name = "unknown";
                float confidence = 0.0;
                if (!detection.results.empty()) {
                    class_name = detection.results[0].hypothesis.class_id;
                    confidence = detection.results[0].hypothesis.score;
                }

                // Calculate bounding box coordinates
                int x = static_cast<int>(detection.bbox.center.position.x - detection.bbox.size_x / 2.0);
                int y = static_cast<int>(detection.bbox.center.position.y - detection.bbox.size_y / 2.0);
                int width = static_cast<int>(detection.bbox.size_x);
                int height = static_cast<int>(detection.bbox.size_y);

                // Get color for this class
                cv::Scalar color = cv::Scalar(255, 255, 255);  // Default white
                auto color_it = color_map_.find(class_name);
                if (color_it != color_map_.end()) {
                    color = color_it->second;
                }

                // Draw rectangle
                cv::rectangle(rendered, cv::Point(x, y), cv::Point(x + width, y + height), color, line_width_);

                // Draw label
                if (enable_label_) {
                    std::string label = class_name;
                    if (show_confidence_) {
                        label += " " + std::to_string(confidence);
                    }
                    cv::putText(rendered, label, cv::Point(x, y - 10),
                                cv::FONT_HERSHEY_SIMPLEX, font_size_ / 10.0, color, 2);
                }
            }
        }

        // Draw GPS overlay (placeholder)
        if (enable_gps_overlay_) {
            std::string gps_text = "GPS: N/A";
            cv::putText(rendered, gps_text, cv::Point(10, 30),
                        cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);
        }

        // Draw alert overlay
        if (enable_alert_overlay_ && !active_alerts_.empty()) {
            int y_offset = 60;
            for (const auto& alert : active_alerts_) {
                std::string alert_text = "Alert: " + alert;
                cv::Scalar alert_color = cv::Scalar(255, 0, 0);  // Default red
                cv::putText(rendered, alert_text, cv::Point(10, y_offset),
                            cv::FONT_HERSHEY_SIMPLEX, 0.7, alert_color, 2);
                y_offset += 30;
            }
        }

        return rendered;
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VisualizationRendererNode>());
    rclcpp::shutdown();
    return 0;
}
