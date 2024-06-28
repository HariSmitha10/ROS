#include <ros/ros.h>
#include <mavros_msgs/State.h>

// Variable to store the current state of the drone
mavros_msgs::State current_state;

// Callback function that gets called whenever a new message is received on the "mavros/state" topic
void state_cb(const mavros_msgs::State::ConstPtr& msg){
    // Update the current state with the received message
    current_state = *msg;

    // Print the current mode of the drone
    ROS_INFO("Current Mode: %s", current_state.mode.c_str());
}

int main(int argc, char **argv)
{
    // Initialize the ROS node with the name "current_mode"
    ros::init(argc, argv, "current_mode");

    // Create a node handle to communicate with the ROS system
    ros::NodeHandle nh;

    // Subscribe to the "mavros/state" topic to receive the state of the drone
    // The state_cb function will be called whenever a new message is received
    ros::Subscriber state_sub = nh.subscribe<mavros_msgs::State>("mavros/state", 10, state_cb);

    // Enter a loop and wait for callbacks
    // ros::spin() will keep the node running and processing incoming messages
    ros::spin();

    // Return 0 to indicate successful execution
    return 0;
}
