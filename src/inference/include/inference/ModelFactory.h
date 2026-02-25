#ifndef MODEL_FACTORY_H
#define MODEL_FACTORY_H

#include <string>
#include <memory>
#include <map>
#include <vector>
#include <algorithm>
#include "BaseModel.h"
#include "Yolov26mPoseModel.h"
#include "YOLOv8DetModel.h"

class ModelFactory {
public:
    static std::unique_ptr<BaseModel> create_model(const std::string& model_type) {
        std::string normalized_type = normalize_model_type(model_type);
        
        static const std::map<std::string, std::string> type_aliases = {
            {"yolov26m_pose", "yolov26m_pose"},
            {"yolov8_det", "yolov8_det"},
            {"yolov8", "yolov8_det"},
            {"yolov11", "yolov8_det"},
            {"yolov11s", "yolov8_det"},
            {"yolov11m", "yolov8_det"},
            {"yolov11l", "yolov8_det"},
            {"yolov11x", "yolov8_det"},
        };
        
        auto it = type_aliases.find(normalized_type);
        if (it == type_aliases.end()) {
            return nullptr;
        }
        
        const std::string& actual_type = it->second;
        
        if (actual_type == "yolov26m_pose") {
            return std::make_unique<Yolov26mPoseModel>();
        } else if (actual_type == "yolov8_det") {
            return std::make_unique<YOLOv8DetModel>();
        }
        
        return nullptr;
    }
    
    static std::vector<std::string> get_supported_models() {
        return {"yolov26m_pose", "yolov8_det", "yolov8", 
                "yolov11", "yolov11s", "yolov11m", "yolov11l", "yolov11x"};
    }

private:
    static std::string normalize_model_type(const std::string& model_type) {
        std::string result = model_type;
        std::transform(result.begin(), result.end(), result.begin(), ::tolower);
        return result;
    }
};

#endif // MODEL_FACTORY_H
