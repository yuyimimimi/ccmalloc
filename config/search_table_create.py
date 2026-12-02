#!/usr/bin/env python3
"""
JSON数组转C语言Switch函数生成器
支持C表达式、自定义函数前缀、向上对齐查找
"""

import json
import sys
import os
import re
from typing import List, Any, Union

def generate_switch_functions(json_file: str, output_file: str, function_prefix: str = None) -> None:
    """
    从JSON文件生成C语言switch函数，支持C表达式
    
    Args:
        json_file: 输入的JSON文件路径
        output_file: 输出的C头文件路径
        function_prefix: 函数前缀，如果为None则使用文件名
    """
    
    # 读取JSON数据
    with open(json_file, 'r', encoding='utf-8') as f:
        data = json.load(f)
    
    if not isinstance(data, list):
        raise ValueError("JSON文件应该包含一个数组")
    
    # 确定函数前缀
    if function_prefix is None:
        # 使用输入文件名（不含扩展名）作为前缀
        function_prefix = os.path.splitext(os.path.basename(json_file))[0]
    
    # 确定数组名
    array_name = f"{function_prefix}_array"
    
    # 生成C代码
    c_code = generate_c_code(data, array_name, function_prefix, os.path.basename(json_file))
    
    # 写入输出文件
    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(c_code)
    
    print(f"成功生成C函数到: {output_file}")
    print(f"数组长度: {len(data)}")
    print(f"函数前缀: {function_prefix}")
    print(f"数组名: {array_name}")

def generate_c_code(data: List[Any], array_name: str, function_prefix: str, source_file: str) -> str:
    """生成C语言代码，支持C表达式和向上对齐查找"""
    
    array_length = len(data)
    
    # 检测数据类型并生成数组定义
    array_definition = generate_array_definition(data, array_name)
    
    # 生成头文件保护（使用大写前缀）
    header_guard = f"{function_prefix.upper()}_SWITCH_H"
    
    # 生成函数名
    get_value_func = f"{function_prefix}_get_value_by_index"
    get_index_func = f"{function_prefix}_get_index_by_value" 
    get_length_func = f"{function_prefix}_get_array_length"
    find_ceil_func = f"{function_prefix}_find_ceil_index"
    get_ceil_value_func = f"{function_prefix}_get_ceil_value"
    
    code = f"""// 自动生成的Switch函数
// 源数据: {source_file}
// 数组长度: {array_length}
// 函数前缀: {function_prefix}
// 生成时间: {__import__('datetime').datetime.now().strftime('%Y-%m-%d %H:%M:%S')}
// 注意: 支持C表达式计算，所有数字用括号包裹

#ifndef {header_guard}
#define {header_guard}

#include <stddef.h>

// 原始数组定义
{array_definition}

/**
 * @brief 通过下标获取数组值
 * @param index 下标 (0-{array_length-1})
 * @return 对应的值，下标越界返回默认值
 */
static inline size_t {get_value_func}(int index) {{
    switch(index) {{
"""
    
    # 生成下标转值的switch cases（用括号包裹）
    for i, value in enumerate(data):
        formatted_value = format_c_expression(value)
        code += f"        case ({i}): return ({formatted_value});\n"
    
    # 获取默认值（第一个元素）
    default_value = format_c_expression(data[0]) if data else "(0)"
    code += f"""        default: 
            return {default_value};
    }}
}}

/**
 * @brief 通过值获取下标
 * @param value 要查找的值
 * @return 对应的下标，找不到返回-1
 */
static inline int {get_index_func}(size_t value) {{
    switch(value) {{
"""
    
    # 生成值转下标的switch cases（用括号包裹）
    for i, value in enumerate(data):
        formatted_value = format_c_expression(value)
        code += f"        case ({formatted_value}): return ({i});\n"
    
    code += f"""        default: 
            return (-1);
    }}
}}

/**
 * @brief 获取数组长度
 * @return 数组长度
 */
static inline size_t {get_length_func}() {{
    return ({array_length});
}}

/**
 * @brief 向上对齐查找 - 找到第一个大于等于目标值的下标
 * @param target 目标值
 * @return 对应的下标，如果所有值都小于目标值返回-1
 */
static inline int {find_ceil_func}(size_t target) {{
    switch(target) {{
"""
    
    # 生成向上对齐查找的switch cases
    # 为每个区间生成case，找到第一个 >= target 的值
    for i in range(len(data)):
        current_value = format_c_expression(data[i])
        # 确定当前值的范围
        if i == 0:
            # 第一个元素：处理 0 到 data[0] 的范围
            code += f"        case (0) ... ({current_value}): return (0);\n"
        else:
            prev_value = format_c_expression(data[i-1])
            # 处理 (prev_value + 1) 到 current_value 的范围
            code += f"        case ({prev_value} + 1) ... ({current_value}): return ({i});\n"
    
    # 处理大于最大值的情况
    if data:
        max_value = format_c_expression(data[-1])
        code += f"        default: return (-1);  // 超过最大值\n"
    else:
        code += f"        default: return (-1);\n"
    
    code += f"""    }}
}}

/**
 * @brief 获取向上对齐的值
 * @param target 目标值
 * @return 第一个大于等于目标值的数组元素，找不到返回0
 */
static inline size_t {get_ceil_value_func}(size_t target) {{
    int index = {find_ceil_func}(target);
    if (index >= 0) {{
        return {get_value_func}(index);
    }}
    return (0);
}}

// 便捷宏定义
#define {function_prefix.upper()}_LENGTH ({array_length})
#define {function_prefix.upper()}_GET_VALUE(idx) {get_value_func}(idx)
#define {function_prefix.upper()}_GET_INDEX(val) {get_index_func}(val)
#define {function_prefix.upper()}_LENGTH() {get_length_func}()
#define {function_prefix.upper()}_FIND_CEIL(target) {find_ceil_func}(target)
#define {function_prefix.upper()}_GET_CEIL_VALUE(target) {get_ceil_value_func}(target)

#endif // {header_guard}
"""
    
    return code

def generate_array_definition(data: List[Any], array_name: str) -> str:
    """生成数组定义，支持C表达式，所有值用括号包裹"""
    
    formatted_values = []
    for value in data:
        formatted_value = format_c_expression(value)
        formatted_values.append(f"({formatted_value})")
    
    # 每8个元素换一行
    lines = []
    for i in range(0, len(formatted_values), 8):
        line_values = formatted_values[i:i+8]
        lines.append("    " + ", ".join(line_values))
    
    array_def = f"static size_t {array_name}[{len(data)}] = {{\n"
    array_def += ",\n".join(lines)
    array_def += "\n};"
    
    return array_def

def format_c_expression(value: Any) -> str:
    """格式化值为C表达式或字面量，确保表达式安全"""
    
    if isinstance(value, (int, float)):
        return str(value)
    elif isinstance(value, str):
        # 检查是否是C表达式（包含运算符）
        if any(op in value for op in ['+', '-', '*', '/', '<<', '>>', '&', '|', '(', ')']):
            # 如果已经是括号包裹的表达式，直接返回
            if value.startswith('(') and value.endswith(')'):
                return value
            else:
                return value  # 返回原始表达式，在调用处加括号
        else:
            # 尝试转换为数字
            try:
                return str(int(value))
            except ValueError:
                try:
                    return str(float(value))
                except ValueError:
                    return f'"{value}"'
    elif isinstance(value, bool):
        return "1" if value else "0"
    else:
        return str(value)

def create_example_json():
    """创建示例JSON文件"""
    example_data = [
        "1024*4", "1024*8", "1024*12", "1024*16", 
        4096, 8192, 16384, 32768,
        "1024*64", "1024*128", "1<<16", "1<<17"
    ]
    
    with open('example_sizes.json', 'w') as f:
        json.dump(example_data, f, indent=2)
    
    print("已创建示例文件: example_sizes.json")

def main():
    """主函数"""
    if len(sys.argv) < 3:
        print("用法: python json_to_switch.py <input.json> <output.h> [function_prefix]")
        print("示例: python json_to_switch.py config.json config.h")
        print("       python json_to_switch.py sizes.json sizes.h memory")
        print("       python json_to_switch.py --example  # 创建示例文件")
        sys.exit(1)
    
    if sys.argv[1] == "--example":
        create_example_json()
        return
    
    input_file = sys.argv[1]
    output_file = sys.argv[2]
    function_prefix = sys.argv[3] if len(sys.argv) > 3 else None
    
    if not os.path.exists(input_file):
        print(f"错误: 输入文件不存在: {input_file}")
        sys.exit(1)
    
    try:
        generate_switch_functions(input_file, output_file, function_prefix)
    except Exception as e:
        print(f"生成失败: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()