#include <gtest/gtest.h>
#include "inference/ModelFactory.h"

class ModelFactoryTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(ModelFactoryTest, FactoryCreatesYolov26mPose) {
    auto model = ModelFactory::create_model("yolov26m_pose");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov26m_pose");
}

TEST_F(ModelFactoryTest, FactoryCreatesYolov8Det) {
    auto model = ModelFactory::create_model("yolov8_det");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryReturnsNullForUnknownType) {
    auto model = ModelFactory::create_model("unknown_model");
    EXPECT_EQ(model, nullptr);
}

TEST_F(ModelFactoryTest, FactoryCaseInsensitive) {
    auto model1 = ModelFactory::create_model("YOLOV26M_POSE");
    auto model2 = ModelFactory::create_model("Yolov26m_Pose");
    auto model3 = ModelFactory::create_model("YOLOV8_DET");
    
    ASSERT_NE(model1, nullptr);
    ASSERT_NE(model2, nullptr);
    ASSERT_NE(model3, nullptr);
    
    EXPECT_EQ(model1->get_model_type(), "yolov26m_pose");
    EXPECT_EQ(model2->get_model_type(), "yolov26m_pose");
    EXPECT_EQ(model3->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryYolov11Alias) {
    auto model = ModelFactory::create_model("yolov11");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryYolov11sAlias) {
    auto model = ModelFactory::create_model("yolov11s");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryYolov11mAlias) {
    auto model = ModelFactory::create_model("yolov11m");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryYolov11lAlias) {
    auto model = ModelFactory::create_model("yolov11l");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryYolov11xAlias) {
    auto model = ModelFactory::create_model("yolov11x");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, FactoryYolov8Alias) {
    auto model = ModelFactory::create_model("yolov8");
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->get_model_type(), "yolov8_det");
}

TEST_F(ModelFactoryTest, GetSupportedModels) {
    auto supported = ModelFactory::get_supported_models();
    
    EXPECT_GT(supported.size(), 0);
    
    bool has_yolov26m_pose = false;
    bool has_yolov8_det = false;
    bool has_yolov11 = false;
    
    for (const auto& type : supported) {
        if (type == "yolov26m_pose") has_yolov26m_pose = true;
        if (type == "yolov8_det") has_yolov8_det = true;
        if (type == "yolov11") has_yolov11 = true;
    }
    
    EXPECT_TRUE(has_yolov26m_pose);
    EXPECT_TRUE(has_yolov8_det);
    EXPECT_TRUE(has_yolov11);
}

TEST_F(ModelFactoryTest, MultipleCreations) {
    auto model1 = ModelFactory::create_model("yolov26m_pose");
    auto model2 = ModelFactory::create_model("yolov26m_pose");
    
    ASSERT_NE(model1, nullptr);
    ASSERT_NE(model2, nullptr);
    EXPECT_NE(model1.get(), model2.get());
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
