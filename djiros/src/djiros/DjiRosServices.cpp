//
// Created by ltb on 6/8/17.
//

#include <djiros/DjiRos.h>
#include <boost/bind.hpp>  // 确保头文件已包含（若未包含则添加）
#include <boost/function.hpp>  // 用于显式包装函数对象


// DjiRosServices.cpp 中修改后的 initServices 函数
bool 
DjiRos::initServices(ros::NodeHandle &nh) {
    // 2.1 注册【电机解锁服务】（不变）
    drone_arm_server = nh.advertiseService(
        "dji_sdk/drone_arm_control", 
        &DjiRos::droneArmCallback, 
        this
    );

    // 2.2 注册【SDK控制权服务】（不变）
    sdk_ctrlAuthority_server = nh.advertiseService(
        "dji_sdk/sdk_control_authority", 
        &DjiRos::sdkCtrlAuthorityCallback, 
        this
    );

    // 2.3 注册【起飞服务】（核心修正：用boost::function显式包装）
    // 定义函数对象类型：参数为djiros::DroneTaskControl的Request和Response
    boost::function<bool(djiros::DroneTaskControl::Request&, 
                        djiros::DroneTaskControl::Response&)> task_callback;
    // 将bind结果赋值给函数对象（自动类型转换）
    task_callback = boost::bind(&DJISDKNode::droneTaskCallback, this, _1, _2);
    
    // 用函数对象注册服务（编译器可正确匹配）
    drone_task_server = nh.advertiseService(
        "dji_sdk/drone_task_control",
        task_callback  // 传递显式的function对象
    );
    
    // 2.4 检查服务注册结果（不变）
    bool all_services_ok = true;
    if (!drone_arm_server) {
        ROS_ERROR("[DjiRos] Motor disarm failed!!!");
        all_services_ok = false;
    }
    if (!sdk_ctrlAuthority_server) {
        ROS_ERROR("[DjiRos] SDK control service failed!!!");
        all_services_ok = false;
    }
    if (!drone_task_server) {
        ROS_ERROR("[DjiRos] Take off service failed!!!");
        all_services_ok = false;
    }

    if (all_services_ok) {
        ROS_INFO("[DjiRos] All services complete!!!");
    }

    return all_services_ok;
};




bool
DjiRos::droneArmCallback(dji_sdk::DroneArmControl::Request&  request,
                             dji_sdk::DroneArmControl::Response& response)
{
  ROS_DEBUG("called droneArmCallback");

  ACK::ErrorCode ack;

  if (request.arm)
  {
    ack = vehicle->control->armMotors(WAIT_TIMEOUT);
    ROS_DEBUG("called vehicle->control->armMotors()");
  }
  else
  {
    ack = vehicle->control->disArmMotors(WAIT_TIMEOUT);
    ROS_DEBUG("called vehicle->control->disArmMotors()");
  }

  ROS_DEBUG("ack.info: set=%i id=%i", ack.info.cmd_set, ack.info.cmd_id);
  ROS_DEBUG("ack.data: %i", ack.data);

  response.cmd_set  = (int)ack.info.cmd_set;
  response.cmd_id   = (int)ack.info.cmd_id;
  response.ack_data = (unsigned int)ack.data;

  if (ACK::getError(ack))
  {
    response.result = false;
    ACK::getErrorCodeMessage(ack, __func__);
  }
  else
  {
    response.result = true;
  }

  return true;
}

bool
DjiRos::sdkCtrlAuthorityCallback(
  dji_sdk::SDKControlAuthority::Request&  request,
  dji_sdk::SDKControlAuthority::Response& response)
{

  ROS_DEBUG("called sdkCtrlAuthorityCallback");

  ACK::ErrorCode ack;
  if (request.control_enable)
  {
    ack = vehicle->obtainCtrlAuthority(WAIT_TIMEOUT);
    ROS_DEBUG("called vehicle->obtainCtrlAuthority");
  }
  else
  {
    ack = vehicle->releaseCtrlAuthority(WAIT_TIMEOUT);
    ROS_DEBUG("called vehicle->releaseCtrlAuthority");
  }

  ROS_DEBUG("ack.info: set=%i id=%i", ack.info.cmd_set, ack.info.cmd_id);
  ROS_DEBUG("ack.data: %i", ack.data);

  response.cmd_set  = (int)ack.info.cmd_set;
  response.cmd_id   = (int)ack.info.cmd_id;
  response.ack_data = (unsigned int)ack.data;

  if (ACK::getError(ack))
  {
    response.result = false;
    ACK::getErrorCodeMessage(ack, __func__);
  }
  else
  {
    response.result = true;
  }

  return true;
}
