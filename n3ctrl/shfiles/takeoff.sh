#!/bin/bash

# 配置参数（请根据你的N3ctrl实际情况修改）
CTRL_MODE_TOPIC="/n3ctrl/ctrl_mode"  # 模式控制话题
TAKEOFF_TOPIC="/n3ctrl/takeoff"      # 起飞指令话题
AUTO_MODE_VALUE=3                     # 自主轨迹模式的枚举值（需与N3ctrl代码匹配）
TAKEOFF_HEIGHT=1.0                    # 起飞目标高度（单位：米）
WAIT_MODE_SWITCH=2                    # 模式切换等待时间（单位：秒）
WAIT_TAKEOFF_COMPLETE=10              # 等待起飞完成的超时时间（单位：秒）

# 检查ROS环境是否就绪
if [ -z "$ROS_MASTER_URI" ]; then
    echo "ERROR: 未检测到ROS环境，请先运行 'source /opt/ros/<你的ROS版本>/setup.bash' 和工作空间的setup.bash"
    exit 1
fi

# 检查n3ctrl节点是否运行
if ! rosnode list | grep -q "n3ctrl"; then
    echo "ERROR: n3ctrl节点未运行，请先启动控制器"
    exit 1
fi

# 1. 切换到自主轨迹模式
echo "步骤1/3：发送模式切换指令（自主轨迹模式，值=$AUTO_MODE_VALUE）..."
rostopic pub -1 $CTRL_MODE_TOPIC std_msgs/UInt8 "data: $AUTO_MODE_VALUE"

# 等待模式切换完成
echo "等待$WAIT_MODE_SWITCH秒，确认模式切换..."
sleep $WAIT_MODE_SWITCH

# 检查是否已切换到目标模式（可选，需N3ctrl发布当前模式话题）
# 若你的N3ctrl有状态话题（如/n3ctrl/current_mode），可取消以下注释并修改
# CURRENT_MODE=$(rostopic echo -n1 $CTRL_MODE_TOPIC | grep "data" | awk '{print $2}')
# if [ "$CURRENT_MODE" -ne "$AUTO_MODE_VALUE" ]; then
#     echo "ERROR: 模式切换失败，当前模式为$CURRENT_MODE"
#     exit 1
# fi

# 2. 发送起飞指令
echo "步骤2/3：发送起飞指令（目标高度=$TAKEOFF_HEIGHT米）..."
# 起飞指令的消息类型可能为std_msgs/Float32或自定义类型，根据实际情况修改
rostopic pub -1 $TAKEOFF_TOPIC std_msgs/Float32 "data: $TAKEOFF_HEIGHT"

# 3. 等待起飞完成（通过检查高度是否达到目标）
echo "步骤3/3：等待起飞完成（超时时间$WAIT_TAKEOFF_COMPLETE秒）..."
start_time=$(date +%s)
while true; do
    # 获取当前高度（假设从VINS里程计话题获取，根据实际话题修改）
    CURRENT_Z=$(rostopic echo -n1 /vins_estimator/odometry | grep "position.z" | awk '{print $2}')
    # 允许±0.1米的误差
    if (( $(echo "$CURRENT_Z >= $TAKEOFF_HEIGHT - 0.1 && $CURRENT_Z <= $TAKEOFF_HEIGHT + 0.1" | bc -l) )); then
        echo "起飞成功！当前高度：$CURRENT_Z 米"
        exit 0
    fi

    # 检查是否超时
    current_time=$(date +%s)
    elapsed=$((current_time - start_time))
    if [ $elapsed -ge $WAIT_TAKEOFF_COMPLETE ]; then
        echo "ERROR: 起飞超时，当前高度：$CURRENT_Z 米（目标：$TAKEOFF_HEIGHT 米）"
        exit 1
    fi

    sleep 1
done

