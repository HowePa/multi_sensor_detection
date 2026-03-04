#ifndef GUI__WIDGETS__DETECTION_PANEL_HPP_
#define GUI__WIDGETS__DETECTION_PANEL_HPP_

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFrame>
#include <message/msg/inference_result.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>

class DetectionPanel : public QWidget
{
    Q_OBJECT

public:
    explicit DetectionPanel(QWidget* parent = nullptr);
    ~DetectionPanel() = default;
    
    void updateInferenceResult(const message::msg::InferenceResult& result);
    void clear();
    
    void setMaxDetections(int max) { maxDetections_ = max; }
    int maxDetections() const { return maxDetections_; }

signals:
    void detectionClicked(int index);
    void detectionHovered(int index);

private:
    void setupUI();
    void updateDetectionList(const message::msg::InferenceResult& result);
    void updatePoseList(const message::msg::InferenceResult& result);
    QWidget* createDetectionItem(const vision_msgs::msg::Detection2D& detection, int index);
    QWidget* createPoseItem(const message::msg::Pose2D& pose, int index);

    QVBoxLayout* mainLayout_;
    QScrollArea* scrollArea_;
    QWidget* contentWidget_;
    QVBoxLayout* contentLayout_;
    
    QLabel* headerLabel_;
    QLabel* timestampLabel_;
    QLabel* modelLabel_;
    QLabel* latencyLabel_;
    QWidget* detectionListWidget_;
    
    int maxDetections_;
    int detectionCount_;
    int poseCount_;
};

#endif
