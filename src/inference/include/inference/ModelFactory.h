#ifndef MODEL_FACTORY_H
#define MODEL_FACTORY_H

#include <string>
#include <memory>
#include "BaseModel.h"
#include "Yolov26mPoseModel.h"
#include "YOLOv8DetModel.h"

// 模型工厂类，用于创建模型实例
class ModelFactory {
public:
    // 静态工厂方法，根据模型类型创建对应模型实例
    static std::unique_ptr<BaseModel> create_model(const std::string& model_type) {
        if (model_type == "yolov26m_pose") {
            return std::make_unique<Yolov26mPoseModel>();
        } else if (model_type == "yolov8_det") {
            return std::make_unique<YOLOv8DetModel>();
        } else {
            // 未知模型类型
            return nullptr;
        }
    }
};

#endif // MODEL_FACTORY_H
