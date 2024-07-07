#include <ros/ros.h>
#include <std_srvs/Trigger.h>
#include <opencv2/opencv.hpp>

bool triggerCamera(std_srvs::Trigger::Request &req, std_srvs::Trigger::Response &res) {
    cv::VideoCapture cap(0); // Open the default camera
    if (!cap.isOpened()) {
        res.success = false;
        res.message = "Failed to open camera";
        return true;
    }

    cv::Mat frame;
    cap >> frame; // Capture a frame
    if (frame.empty()) {
        res.success = false;
        res.message = "Failed to capture image";
    } else {
        cv::imwrite("/path/to/save/image.jpg", frame); // Save the frame
        res.success = true;
        res.message = "Image captured successfully";
    }
    return true;
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "camera_node");
    ros::NodeHandle nh;
    ros::ServiceServer service = nh.advertiseService("camera_trigger", triggerCamera);
    ros::spin();
    return 0;
}
