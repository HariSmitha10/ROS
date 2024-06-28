#include <ros/ros.h>
#include <mavros_msgs/State.h>

void heartbeatCallback(const mavros_msgs::State::ConstPtr& msg) {
    // Log the mode status
    if (msg->mode == "GUIDED") {
        ROS_INFO("Mode: GUIDED");
    } else if (msg->mode == "LOITER") {
        ROS_INFO("Mode: LOITER");
    } else if (msg->mode == "STABILIZE") {
        ROS_INFO("Mode: STABILIZE");
    } else {
        ROS_INFO("Mode: %s", msg->mode.c_str());
    }

    // Log the arm status
    if (msg->armed) {
        ROS_INFO("Status: ARMED");
    } else {
        ROS_INFO("Status: DISARMED");
    }
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "heartbeat_listener");
    ros::NodeHandle nh;

    ros::Subscriber sub = nh.subscribe("/mavros/state", 10, heartbeatCallback);

    ros::spin();

    return 0;
}