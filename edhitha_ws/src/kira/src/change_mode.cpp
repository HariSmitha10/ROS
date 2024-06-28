#include <ros/ros.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/State.h>

mavros_msgs::State current_state;
void state_cb(const mavros_msgs::State::ConstPtr& msg){
    current_state = *msg;
}

int main(int argc, char **argv)
{
    ros::init(argc, argv, "control_drone");
    ros::NodeHandle nh;

    ros::Subscriber state_sub = nh.subscribe<mavros_msgs::State>("mavros/state", 10, state_cb);
    ros::ServiceClient arming_client = nh.serviceClient<mavros_msgs::CommandBool>("mavros/cmd/arming");
    ros::ServiceClient set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("mavros/set_mode");

    ros::Rate rate(20.0);

    // Wait for FCU connection
    while(ros::ok() && !current_state.connected){
        ros::spinOnce();
        rate.sleep();
    }

    ROS_INFO("Connected to FCU");

    // Change to GUIDED mode
    mavros_msgs::SetMode guided_set_mode;
    guided_set_mode.request.custom_mode = "GUIDED";

    ros::Time last_request = ros::Time::now();

    while(ros::ok() && current_state.mode != "GUIDED"){
        if(ros::Time::now() - last_request > ros::Duration(5.0)){
            if(set_mode_client.call(guided_set_mode) && guided_set_mode.response.mode_sent){
                ROS_INFO("GUIDED mode enabled");
            } else {
                ROS_WARN("Failed to set GUIDED mode");
            }
            last_request = ros::Time::now();
        }
        ros::spinOnce();
        rate.sleep();
    }

    // Arm the copter
    mavros_msgs::CommandBool arm_cmd;
    arm_cmd.request.value = true;

    last_request = ros::Time::now();

    while(ros::ok() && !current_state.armed){
        if(ros::Time::now() - last_request > ros::Duration(5.0)){
            if(arming_client.call(arm_cmd) && arm_cmd.response.success){
                ROS_INFO("Vehicle armed");
            } else {
                ROS_WARN("Failed to arm vehicle");
            }
            last_request = ros::Time::now();
        }
        ros::spinOnce();
        rate.sleep();
    }

    ROS_INFO("Copter is armed and in GUIDED mode");

    ros::spin();

    return 0;
}
