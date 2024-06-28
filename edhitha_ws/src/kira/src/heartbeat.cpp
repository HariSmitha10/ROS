#include <ros/ros.h>
#include <mavros_msgs/State.h>

void stateCallback(const mavros_msgs::State::ConstPtr& msg) {
    ROS_INFO("Heartbeat received: [connected: %s, armed: %s, guided: %s, mode: %s]",
             msg->connected ? "true" : "false",
             msg->armed ? "true" : "false",
             msg->guided ? "true" : "false",
             msg->mode.c_str());
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "heartbeat_listener");
    ros::NodeHandle nh;

    ros::Subscriber state_sub = nh.subscribe<mavros_msgs::State>("mavros/state", 10, stateCallback);

    ros::spin();

    return 0;
}
