cmake_minimum_required(VERSION 3.0.2)
project(kira)

## Compile as C++11, supported in ROS Kinetic and newer
#add_compile_options(-std=c++11)

## Find catkin macros and libraries
## if COMPONENTS list like find_package(catkin REQUIRED COMPONENTS xyz)
## is used, also find other catkin packages
find_package(catkin REQUIRED COMPONENTS
  mavros_msgs
  std_msgs
  roscpp
  rospy
  sensor_msgs
  cv_bridge
  std_srvs
  image_transport
)

find_package(OpenCV REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem)

## System dependencies are found with CMake's conventions
# find_package(Boost REQUIRED COMPONENTS system)


## Uncomment this if the package has a setup.py. This macro ensures
## modules and global scripts declared therein get installed
## See http://ros.org/doc/api/catkin/html/user_guide/setup_dot_py.html
# catkin_python_setup()

################################################
## Declare ROS messages, services and actions ##
################################################

## To declare and build messages, services or actions from within this
## package, follow these steps:
## * Let MSG_DEP_SET be the set of packages whose message types you use in
##   your messages/services/actions (e.g. std_msgs, actionlib_msgs, ...).
## * In the file package.xml:
##   * add a build_depend tag for "message_generation"
##   * add a build_depend and a exec_depend tag for each package in MSG_DEP_SET
##   * If MSG_DEP_SET isn't empty the following dependency has been pulled in
##     but can be declared for certainty nonetheless:
##     * add a exec_depend tag for "message_runtime"
## * In this file (CMakeLists.txt):
##   * add "message_generation" and every package in MSG_DEP_SET to
##     find_package(catkin REQUIRED COMPONENTS ...)
##   * add "message_runtime" and every package in MSG_DEP_SET to
##     catkin_package(CATKIN_DEPENDS ...)
##   * uncomment the add_*_files sections below as needed
##     and list every .msg/.srv/.action file to be processed
##   * uncomment the generate_messages entry below
##   * add every package in MSG_DEP_SET to generate_messages(DEPENDENCIES ...)

## Generate messages in the 'msg' folder
# add_message_files(
#   FILES
#   Message1.msg
#   Message2.msg
# )

## Generate services in the 'srv' folder
# add_service_files(
#   FILES
#   Service1.srv
#   Service2.srv
# )

## Generate actions in the 'action' folder
# add_action_files(
#   FILES
#   Action1.action
#   Action2.action
# )

## Generate added messages and services with any dependencies listed here
# generate_messages(
#   DEPENDENCIES
#   mavros_msgs
# )

################################################
## Declare ROS dynamic reconfigure parameters ##
################################################

## To declare and build dynamic reconfigure parameters within this
## package, follow these steps:
## * In the file package.xml:
##   * add a build_depend and a exec_depend tag for "dynamic_reconfigure"
## * In this file (CMakeLists.txt):
##   * add "dynamic_reconfigure" to
##     find_package(catkin REQUIRED COMPONENTS ...)
##   * uncomment the "generate_dynamic_reconfigure_options" section below
##     and list every .cfg file to be processed

## Generate dynamic reconfigure parameters in the 'cfg' folder
# generate_dynamic_reconfigure_options(
#   cfg/DynReconf1.cfg
#   cfg/DynReconf2.cfg
# )

###################################
## catkin specific configuration ##
###################################
## The catkin_package macro generates cmake config files for your package
## Declare things to be passed to dependent projects
## INCLUDE_DIRS: uncomment this if your package contains header files
## LIBRARIES: libraries you create in this project that dependent projects also need
## CATKIN_DEPENDS: catkin_packages dependent projects also need
## DEPENDS: system dependencies of this project that dependent projects also need
catkin_package(
  INCLUDE_DIRS include
  LIBRARIES kira
  CATKIN_DEPENDS mavros_msgs roscpp std_msgs sensor_msgs cv_bridge std_srvs image_transport
  DEPENDS OpenCV Boost
#  DEPENDS system_lib
)

###########
## Build ##
###########

## Specify additional locations of header files
## Your package locations should be listed before other locations
include_directories(
include
  ${catkin_INCLUDE_DIRS}
  ${OpenCV_INCLUDE_DIRS}
  ${Boost_INCLUDE_DIRS}
)

## Declare a C++ library
# add_library(${PROJECT_NAME}
#   src/${PROJECT_NAME}/kira.cpp
# )

## Add cmake target dependencies of the library
## as an example, code may need to be generated before libraries
## either from message generation or dynamic reconfigure
# add_dependencies(${PROJECT_NAME} ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


## Declare a C++ executable
## With catkin_make all packages are built within a single CMake context
## The recommended prefix ensures that target names across packages don't collide
add_executable(heartbeat_node src/heartbeat.cpp)
add_executable(change_mode_node src/change_mode.cpp)
add_executable(changemode_node src/changemode.cpp)
add_executable(get_mode_node src/get_mode.cpp)
add_executable(upload_node src/upload.cpp)
add_executable(convertupload_node src/convertupload.cpp)
add_executable(basic_node src/basic.cpp)
add_executable(takeoff_node src/takeoff.cpp)
add_executable(waypoint_node src/waypoint.cpp)
add_executable(waypoints_node src/waypoints.cpp)
add_executable(camtrig_node src/camtrig.cpp)
add_executable(rtl_node src/rtl.cpp)
add_executable(simpletakeoff_node src/simpletakeoff.cpp)
add_executable(rosdemo_node src/rosdemo.cpp)
add_executable(rosdemo2_node src/rosdemo2.cpp)

## Rename C++ executable without prefix
## The above recommended prefix causes long target names, the following renames the
## target back to the shorter version for ease of user use
## e.g. "rosrun someones_pkg node" instead of "rosrun someones_pkg someones_pkg_node"
# set_target_properties(${PROJECT_NAME}_node PROPERTIES OUTPUT_NAME node PREFIX "")

## Add cmake target dependencies of the executable
## same as for the library above
add_dependencies(heartbeat_node ${heartbeat_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(change_mode_node ${change_mode_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(changemode_node ${changemode_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(get_mode_node ${get_mode_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(upload_node ${upload_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(convertupload_node ${convertupload_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(basic_node ${basic_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(takeoff_node ${takeoff_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(waypoint_node ${waypoint_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(waypoints_node ${waypoints_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(camtrig_node ${camtrig_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(rtl_node ${rtl_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(simpletakeoff_node ${simpletakeoff_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(rosdemo_node ${rosdemo_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
add_dependencies(rosdemo2_node ${rosdemo2_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

## Specify libraries to link a library or executable target against
target_link_libraries(heartbeat_node
  ${catkin_LIBRARIES}
)
target_link_libraries(change_mode_node
  ${catkin_LIBRARIES}
)
target_link_libraries(changemode_node
  ${catkin_LIBRARIES}
)
target_link_libraries(get_mode_node
  ${catkin_LIBRARIES}
)
target_link_libraries(upload_node
  ${catkin_LIBRARIES}
)
target_link_libraries(convertupload_node
  ${catkin_LIBRARIES}
)
target_link_libraries(basic_node
  ${catkin_LIBRARIES}
)
target_link_libraries(takeoff_node
  ${catkin_LIBRARIES}
)
target_link_libraries(waypoint_node
  ${catkin_LIBRARIES}
  ${OpenCV_LIBRARIES}
)
target_link_libraries(waypoints_node
  ${catkin_LIBRARIES}
  ${OpenCV_LIBRARIES}
)
target_link_libraries(camtrig_node
  ${catkin_LIBRARIES}
  ${OpenCV_LIBRARIES}
)
target_link_libraries(rtl_node
  ${catkin_LIBRARIES}
)
target_link_libraries(simpletakeoff_node
  ${catkin_LIBRARIES}
)
target_link_libraries(rosdemo_node
  ${catkin_LIBRARIES}
)
target_link_libraries(rosdemo2_node
  ${catkin_LIBRARIES}
)

#############
## Install ##
#############

# all install targets should use catkin DESTINATION variables
# See http://ros.org/doc/api/catkin/html/adv_user_guide/variables.html

## Mark executable scripts (Python etc.) for installation
## in contrast to setup.py, you can choose the destination
# catkin_install_python(PROGRAMS
#   scripts/my_python_script
#   DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
# )

## Mark executables for installation
## See http://docs.ros.org/melodic/api/catkin/html/howto/format1/building_executables.html
install(TARGETS heartbeat_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS change_mode_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS changemode_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS get_mode_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS upload_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS convertupload_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS basic_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS takeoff_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS waypoint_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS waypoints_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS camtrig_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS rtl_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS simpletakeoff_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS rosdemo_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
install(TARGETS rosdemo2_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

## Mark libraries for installation
## See http://docs.ros.org/melodic/api/catkin/html/howto/format1/building_libraries.html
# install(TARGETS ${PROJECT_NAME}
#   ARCHIVE DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
#   LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
#   RUNTIME DESTINATION ${CATKIN_GLOBAL_BIN_DESTINATION}
# )

## Mark cpp header files for installation
# install(DIRECTORY include/${PROJECT_NAME}/
#   DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION}
#   FILES_MATCHING PATTERN "*.h"
#   PATTERN ".svn" EXCLUDE
# )

## Mark other files for installation (e.g. launch and bag files, etc.)
# install(FILES
#   # myfile1
#   # myfile2
#   DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
# )

#############
## Testing ##
#############

## Add gtest based cpp test target and link libraries
# catkin_add_gtest(${PROJECT_NAME}-test test/test_kira.cpp)
# if(TARGET ${PROJECT_NAME}-test)
#   target_link_libraries(${PROJECT_NAME}-test ${PROJECT_NAME})
# endif()

## Add folders to be run by python nosetests
# catkin_add_nosetests(test)

#add_executable(arm_drone_node src/arm_drone.cpp)
#add_dependencies(arm_drone node ${arm_drone_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
#target_link_libraries(arm_drone_node ${catkin_LIBRARIES})
## as an example, code may need to be generated before librariesS