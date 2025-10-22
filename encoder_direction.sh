#!/bin/bash
while true; do
    # 读取GPIO19 (A相) 和 GPIO20 (B相) 的电平值
    i=$(gpioget gpiochip0 19)
    j=$(gpioget gpiochip0 20)
    
    # 转换为整数进行计算
    i_val=$((10#$i))  # 10#确保按十进制解析
    j_val=$((10#$j))
    
    # 判断方向
    if [ $((j_val - i_val)) -ge 0 ]; then
        echo "正转 (A相=$i, B相=$j)"
    else
        echo "反转 (A相=$i, B相=$j)"
    fi
    
    # 间隔0.1秒
    sleep 0.1
done
