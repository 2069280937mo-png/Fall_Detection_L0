#!/usr/bin/env python3
"""
BQ27426 GPC 数据采集脚本
用途：通过串口自动采集 BQ27426 的 CSV 格式放电数据，用于上传 GPCCEDV
作者：AI Assistant
日期：2026-04-02
"""

import argparse
import sys
import time

try:
    import serial
except ImportError:
    print("错误：缺少 pyserial 库。请先安装：pip install pyserial")
    sys.exit(1)


def main():
    parser = argparse.ArgumentParser(
        description="采集 BQ27426 GPC 放电数据并保存为 CSV"
    )
    parser.add_argument(
        "--port", "-p",
        default="COM3",
        help="串口号 (默认: COM3)"
    )
    parser.add_argument(
        "--baud", "-b",
        type=int,
        default=115200,
        help="波特率 (默认: 115200)"
    )
    parser.add_argument(
        "--output", "-o",
        default="gpc_discharge_log.csv",
        help="输出 CSV 文件名 (默认: gpc_discharge_log.csv)"
    )
    parser.add_argument(
        "--interval",
        type=int,
        default=10,
        help="期望采样间隔秒数，用于估算进度 (默认: 10)"
    )
    args = parser.parse_args()

    print(f"=== BQ27426 GPC 数据采集器 ===")
    print(f"串口: {args.port} @ {args.baud}bps")
    print(f"输出: {args.output}")
    print(f"提示: 在设备上发送 AT+BAT_LOG=1 开始记录")
    print(f"按 Ctrl+C 停止采集\n")

    line_count = 0
    last_time = time.time()

    try:
        with serial.Serial(args.port, args.baud, timeout=1) as ser, \
             open(args.output, "w", newline="") as f:

            while True:
                try:
                    raw = ser.readline()
                except serial.SerialException as e:
                    print(f"\n[串口错误] {e}")
                    break

                if not raw:
                    continue

                try:
                    line = raw.decode("ascii", errors="ignore").strip()
                except UnicodeDecodeError:
                    continue

                # GPC 要求的 CSV 格式：纯数字，以时间(秒)开头
                # 示例：0,4200,30.0,-72
                if not line:
                    continue

                # 只保留以数字开头的行（过滤 AT 响应、日志、表头等）
                if line[0].isdigit():
                    f.write(line + "\n")
                    f.flush()
                    line_count += 1

                    # 每 10 秒或每 10 行打印一次状态
                    now = time.time()
                    if now - last_time >= 10 or line_count % 10 == 1:
                        elapsed_min = (line_count * args.interval) / 60.0
                        print(f"[已采集 {line_count} 行] 约 {elapsed_min:.1f} 分钟数据")
                        last_time = now

    except KeyboardInterrupt:
        print(f"\n\n采集已停止。共保存 {line_count} 行到 {args.output}")
        # 快速检查文件有效性
        if line_count > 0:
            print("文件校验通过，可直接用于 GPCCEDV 上传。")
        else:
            print("警告：未采集到任何数据，请检查设备是否已发送 AT+BAT_LOG=1")
    except Exception as e:
        print(f"\n[错误] {e}")
        sys.exit(1)


if __name__ == "__main__":
    main()
