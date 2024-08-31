#include <ros/ros.h>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctime>

bool createDirectory(const std::string& directory) {
    struct stat info;
    if (stat(directory.c_str(), &info) != 0) {
        // Directory does not exist, attempt to create it
        if (mkdir(directory.c_str(), 0777) != 0) {
            std::cerr << "Error: Could not create directory " << directory << std::endl;
            return false;
        }
    } else if (!(info.st_mode & S_IFDIR)) {
        // Not a directory
        std::cerr << "Error: " << directory << " exists but is not a directory." << std::endl;
        return false;
    }
    return true;
}

std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d_%H-%M-%S");
    return ss.str();
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "image_capture_node");
    ros::NodeHandle nh;

    // Define the directory
    std::string directory = "/home/hari/edhitha_ws/src/kira/src/output_images";

    // Check if the directory exists, if not, create it
    if (!createDirectory(directory)) {
        return -1;
    }

    ROS_INFO("Node started, waiting for 5 seconds before capturing images...");
    ros::Duration(5.0).sleep();  // Wait for 5 seconds

    // Open the default camera
    cv::VideoCapture cap(0);
    if (!cap.isOpened()) {
        ROS_ERROR("Could not open the camera.");
        return -1;
    }

    ROS_INFO("Starting image capture at 1Hz.");

    ros::Rate loop_rate(1);  // 1Hz

    while (ros::ok()) {
        // Capture a frame
        cv::Mat frame;
        cap >> frame;  // Capture the image

        // Check if frame is empty
        if (frame.empty()) {
            ROS_ERROR("Could not capture an image.");
            break;
        }

        // Generate filename with timestamp
        std::string filename = directory + "/image_" + getCurrentTimestamp() + ".jpg";

        // Save the captured image
        if (!cv::imwrite(filename, frame)) {
            ROS_ERROR("Could not save the image to %s", filename.c_str());
            break;
        }

        ROS_INFO("Image captured and saved to %s", filename.c_str());

        loop_rate.sleep();  // Wait for the next iteration
    }

    // Release the camera
    cap.release();

    return 0;
}
