#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include "sensor/BaseSensor.h"

class TestableBaseSensor : public BaseSensor {
public:
    TestableBaseSensor() : BaseSensor() {
        sensor_type_ = "TestSensor";
    }
    
    virtual ~TestableBaseSensor() = default;
    
    virtual bool initialize() override {
        setConnectionStatus(ConnectionStatus::CONNECTED, "Initialized");
        return true;
    }
    
    virtual bool start() override {
        m_running = true;
        return true;
    }
    
    virtual void stop() override {
        m_running = false;
    }
    
    virtual bool isRunning() const override {
        return m_running;
    }
    
    virtual const char* getType() const override {
        return "TestSensor";
    }
    
    virtual const char* getStatus() const override {
        return "TestStatus";
    }
    
    virtual bool tryReconnect() override {
        setConnectionStatus(ConnectionStatus::CONNECTED, "Reconnected");
        return true;
    }
    
    void setTestConnectionStatus(ConnectionStatus status, const std::string& msg = "") {
        setConnectionStatus(status, msg);
    }
};

class BaseSensorTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        sensor_ = std::make_shared<TestableBaseSensor>();
    }
    
    void TearDown() override {
        sensor_.reset();
    }
    
    std::shared_ptr<TestableBaseSensor> sensor_;
};

TEST_F(BaseSensorTest, ConnectionStatusTest) {
    EXPECT_EQ(sensor_->getConnectionStatus(), BaseSensor::ConnectionStatus::DISCONNECTED);
    
    sensor_->initialize();
    EXPECT_EQ(sensor_->getConnectionStatus(), BaseSensor::ConnectionStatus::CONNECTED);
    EXPECT_TRUE(sensor_->isConnected());
}

TEST_F(BaseSensorTest, StatusCallbackTest) {
    std::vector<BaseSensor::ConnectionStatus> status_changes;
    
    sensor_->setStatusCallback([&status_changes](BaseSensor::ConnectionStatus status, const std::string&) {
        status_changes.push_back(status);
    });
    
    sensor_->initialize();
    
    EXPECT_EQ(status_changes.size(), 1);
    EXPECT_EQ(status_changes[0], BaseSensor::ConnectionStatus::CONNECTED);
}

TEST_F(BaseSensorTest, ReconnectTest) {
    sensor_->initialize();
    EXPECT_TRUE(sensor_->isConnected());
    
    sensor_->setTestConnectionStatus(BaseSensor::ConnectionStatus::DISCONNECTED, "Test disconnect");
    EXPECT_FALSE(sensor_->isConnected());
    
    EXPECT_TRUE(sensor_->reconnect());
    EXPECT_TRUE(sensor_->isConnected());
}

TEST_F(BaseSensorTest, MaxReconnectTest) {
    sensor_->setMaxReconnectAttempts(3);
    EXPECT_EQ(sensor_->getMaxReconnectAttempts(), 3);
    
    sensor_->setReconnectInterval(100);
    EXPECT_EQ(sensor_->getReconnectInterval(), 100);
}

TEST_F(BaseSensorTest, ReconnectCountTest) {
    sensor_->resetReconnectCount();
    EXPECT_EQ(sensor_->getReconnectCount(), 0);
}

TEST_F(BaseSensorTest, ErrorHandlingTest) {
    sensor_->setTestConnectionStatus(BaseSensor::ConnectionStatus::ERROR, "Test error");
    
    EXPECT_EQ(sensor_->getConnectionStatus(), BaseSensor::ConnectionStatus::ERROR);
    EXPECT_EQ(sensor_->getLastError(), "Test error");
    
    sensor_->clearLastError();
    EXPECT_TRUE(sensor_->getLastError().empty());
}

TEST_F(BaseSensorTest, StatusStringTest) {
    EXPECT_STREQ(BaseSensor::connectionStatusToString(BaseSensor::ConnectionStatus::DISCONNECTED), "Disconnected");
    EXPECT_STREQ(BaseSensor::connectionStatusToString(BaseSensor::ConnectionStatus::CONNECTING), "Connecting");
    EXPECT_STREQ(BaseSensor::connectionStatusToString(BaseSensor::ConnectionStatus::CONNECTED), "Connected");
    EXPECT_STREQ(BaseSensor::connectionStatusToString(BaseSensor::ConnectionStatus::RECONNECTING), "Reconnecting");
    EXPECT_STREQ(BaseSensor::connectionStatusToString(BaseSensor::ConnectionStatus::ERROR), "Error");
}

TEST_F(BaseSensorTest, SensorInfoTest) {
    sensor_->setSensorName("TestName");
    EXPECT_EQ(sensor_->getSensorName(), "TestName");
    
    sensor_->setSensorId("TestID");
    EXPECT_EQ(sensor_->getSensorId(), "TestID");
    
    sensor_->setTopicName("/test/topic");
    EXPECT_EQ(sensor_->getTopicName(), "/test/topic");
    
    sensor_->setFrameId("test_frame");
    EXPECT_EQ(sensor_->getFrameId(), "test_frame");
}
