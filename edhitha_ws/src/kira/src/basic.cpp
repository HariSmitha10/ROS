#include <ros/ros.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/CommandTOL.h>

int main(int argc, char **argv)
{
    ros::init(argc, argv, "arm_and_takeoff");
    ros::NodeHandle nh;

    // ROS Service Clients
    ros::ServiceClient set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
    ros::ServiceClient arming_client = nh.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
    ros::ServiceClient takeoff_client = nh.serviceClient<mavros_msgs::CommandTOL>("/mavros/cmd/takeoff");

    // Change mode to LOITER
    mavros_msgs::SetMode loiter_mode;
    loiter_mode.request.custom_mode = "LOITER";
    if (set_mode_client.call(loiter_mode) && loiter_mode.response.mode_sent)
    {
        ROS_INFO("Changed mode to LOITER");
    }
    else
    {
        ROS_ERROR("Failed to change mode to LOITER");
        return 1;
    }

    // Arm the drone
    mavros_msgs::CommandBool arm_cmd;
    arm_cmd.request.value = true;
    if (arming_client.call(arm_cmd) && arm_cmd.response.success)
    {
        ROS_INFO("Drone armed");
    }
    else
    {
        ROS_ERROR("Failed to arm the drone");
        return 1;
    }

    // Change mode to GUIDED
    mavros_msgs::SetMode guided_mode;
    guided_mode.request.custom_mode = "GUIDED";
    if (set_mode_client.call(guided_mode) && guided_mode.response.mode_sent)
    {
        ROS_INFO("Changed mode to GUIDED");
    }
    else
    {
        ROS_ERROR("Failed to change mode to GUIDED");
        return 1;
    }

    // Take off
    mavros_msgs::CommandTOL takeoff_cmd;
    takeoff_cmd.request.latitude = 13.0309905;  // Replace with desired takeoff location
    takeoff_cmd.request.longitude = 77.5654974; // Replace with desired takeoff location
    takeoff_cmd.request.altitude = 10.0;        // Replace with desired takeoff altitude
    takeoff_cmd.request.min_pitch = 0;
    takeoff_cmd.request.yaw = 0;
    takeoff_cmd.request.latitude = 0;
    if (takeoff_client.call(takeoff_cmd) && takeoff_cmd.response.success)
    {
        ROS_INFO("Drone took off");
    }
    else
    {
        ROS_ERROR("Failed to take off");
        return 1;
    }

    ros::spinOnce();

    return 0;
}
