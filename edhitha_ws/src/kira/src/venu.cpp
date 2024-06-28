#include <iostream>
#include <ros/ros.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/SetMode.h>
#include <std_msgs/Bool.h>
#include <std_msgs/String.h>
#include <boost/asio.hpp>

class ArmingDisarmingNode {
public:
    ArmingDisarmingNode() : udp_socket_(io_service_), arm_status_(false),  mode_status_("UNKNOWN") {
        arming_sub_ = nh_.subscribe("/arm", 10, &ArmingDisarmingNode::armingCallback, this);
        disarming_sub_ = nh_.subscribe("/disarm", 10, &ArmingDisarmingNode::disarmingCallback, this);
        mode_sub_ = nh_.subscribe("/set_mode", 10, &ArmingDisarmingNode::modeCallback, this);

        arming_client_ = nh_.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
        set_mode_client_ = nh_.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
        arm_status_pub_ = nh_.advertise<std_msgs::Bool>("/arm_status", 10);
        mode_status_pub_ = nh_.advertise<std_msgs::String>("/mode_status", 10);

        // Initialize UDP socket
        udp_socket_.open(boost::asio::ip::udp::v4());
        udp_endpoint_ = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string("127.0.0.1"), UDP_PORT);

        // Publish initial statuses
        publishArmStatus();
        publishModeStatus();

        // Start a timer to periodically publish status if SITL is not connected
        status_timer_ = nh_.createTimer(ros::Duration(1.0), &ArmingDisarmingNode::publishStatus, this);

        ROS_INFO("ArmingDisarmingNode initialized");
    }

    void armingCallback(const std_msgs::Bool::ConstPtr& msg) {
        ROS_INFO("Received arming command: %s", msg->data ? "True" : "False");
        if (msg->data) {
            arm();
        } else {
            disarm();
        }
    }

    void disarmingCallback(const std_msgs::Bool::ConstPtr& msg) {
        ROS_INFO("Received disarming command: %s", msg->data ? "True" : "False");
        if (msg->data) {
            disarm();
        }
    }

    void modeCallback(const std_msgs::String::ConstPtr& msg) {
        ROS_INFO("Received mode change request: %s", msg->data.c_str());
        setMode(msg->data);
    }

    void arm() {
        mavros_msgs::CommandBool arm_cmd;
        arm_cmd.request.value = true;
        if (arming_client_.call(arm_cmd) && arm_cmd.response.success) {
            ROS_INFO("Vehicle armed");
            arm_status_ = true;
            publishArmStatus();
            sendUDPMessage("ARM");
        } else {
            ROS_ERROR("Failed to arm the vehicle");
        }
    }

    void disarm() {
        mavros_msgs::CommandBool disarm_cmd;
        disarm_cmd.request.value = false;
        if (arming_client_.call(disarm_cmd) && disarm_cmd.response.success) {
            ROS_INFO("Vehicle disarmed");
            arm_status_ = false;
            publishArmStatus();
            sendUDPMessage("DISARM");
        } else {
            ROS_ERROR("Failed to disarm the vehicle");
        }
    }

    void setMode(const std::string& mode) {
        mavros_msgs::SetMode mode_cmd;
        mode_cmd.request.custom_mode = mode;
        if (set_mode_client_.call(mode_cmd) && mode_cmd.response.mode_sent) {
            ROS_INFO_STREAM("Mode changed to: " << mode);
            mode_status_ = mode;
            publishModeStatus();
            sendUDPMessage("MODE: " + mode);
        } else {
            ROS_ERROR_STREAM("Failed to change mode to: " << mode);
        }
    }

    void publishArmStatus() {
        std_msgs::Bool arm_status_msg;
        arm_status_msg.data = arm_status_;
        arm_status_pub_.publish(arm_status_msg);
    }

    void publishModeStatus() {
        std_msgs::String mode_status_msg;
        mode_status_msg.data = mode_status_;
        mode_status_pub_.publish(mode_status_msg);
    }

    void publishStatus(const ros::TimerEvent&) {
        publishArmStatus();
        publishModeStatus();
    }

    void sendUDPMessage(const std::string& message) {
        try {
            udp_socket_.send_to(boost::asio::buffer(message), udp_endpoint_);
            ROS_INFO_STREAM("Sent UDP message: " << message);
        } catch (const std::exception& e) {
            ROS_ERROR_STREAM("Failed to send UDP message: " << e.what());
        }
    }

private:
    ros::NodeHandle nh_;
    ros::Subscriber arming_sub_;
    ros::Subscriber disarming_sub_;
    ros::Subscriber mode_sub_;
    ros::ServiceClient arming_client_;
    ros::ServiceClient set_mode_client_;
    ros::Publisher arm_status_pub_;
    ros::Publisher mode_status_pub_;
    boost::asio::io_service io_service_;
    boost::asio::ip::udp::socket udp_socket_;
    boost::asio::ip::udp::endpoint udp_endpoint_;
    ros::Timer status_timer_;

    bool arm_status_;
    std::string mode_status_;

    static constexpr int UDP_PORT = 14550; // Specify the UDP port here
};

int main(int argc, char** argv) {
    ros::init(argc, argv, "arming_disarming_node");
    ArmingDisarmingNode node;
    ros::spin();
    return 0;
}