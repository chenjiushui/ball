"""
AI 调参桥接脚本 - 支持 串口(USB) / 蓝牙 双模式

用法：
  # 蓝牙模式（HC-05）
  python serial_bridge.py bluetooth 00:25:10:50:72:38

  # 串口模式（CH340 USB线）
  python serial_bridge.py serial COM3 115200
"""

import sys
import socket
import serial
import threading
import time

# ===== 蓝牙连接 =====
class BluetoothBridge:
    def __init__(self, mac_addr, channel=1):
        self.addr = mac_addr
        self.channel = channel
        self.sock = None

    def connect(self):
        self.sock = socket.socket(socket.AF_BLUETOOTH, socket.SOCK_STREAM,
                                  socket.BTPROTO_RFCOMM)
        self.sock.settimeout(10)
        self.sock.connect((self.addr, self.channel))
        self.sock.settimeout(0.5)
        print(f"[蓝牙] 已连接到 {self.addr} (通道 {self.channel})", flush=True)
        return True

    def readline(self):
        buf = b''
        while True:
            try:
                c = self.sock.recv(1)
                if c == b'\n':
                    return buf + b'\n'
                buf += c
            except socket.timeout:
                if buf:
                    return buf
                return None
            except Exception as e:
                print(f"[蓝牙读取错误] {e}", flush=True)
                return None

    def write(self, data: bytes):
        try:
            self.sock.sendall(data)
        except Exception as e:
            print(f"[蓝牙发送错误] {e}", flush=True)

    def close(self):
        if self.sock:
            self.sock.close()


# ===== 串口连接 =====
class SerialBridge:
    def __init__(self, port, baudrate):
        self.port = port
        self.baudrate = baudrate
        self.ser = None

    def connect(self):
        self.ser = serial.Serial(self.port, self.baudrate, timeout=0.1)
        print(f"[串口] 已连接到 {self.port} @ {self.baudrate} baud", flush=True)
        return True

    def readline(self):
        try:
            if self.ser.in_waiting:
                data = self.ser.readline()
                return data if data else None
        except Exception as e:
            print(f"[串口读取错误] {e}", flush=True)
        return None

    def write(self, data: bytes):
        try:
            self.ser.write(data)
            self.ser.flush()
        except Exception as e:
            print(f"[串口发送错误] {e}", flush=True)

    def close(self):
        if self.ser:
            self.ser.close()


# ===== 帮助信息 =====
def print_help():
    print("用法:")
    print("  蓝牙模式: python serial_bridge.py bluetooth <MAC地址> [通道]")
    print("  串口模式: python serial_bridge.py serial <COM口> <波特率>")
    print()
    print("示例:")
    print("  python serial_bridge.py bluetooth 00:25:10:50:72:38")
    print("  python serial_bridge.py bluetooth 00:25:10:50:72:38 1")
    print("  python serial_bridge.py serial COM3 115200")
    print()
    print("输入命令格式 (支持):")
    print("  P=x  I=x  D=x   → PID 参数")
    print("  T=x              → 目标高度 (8-40 cm)")
    print("  V=x              → 速度阻尼系数")
    print("  B=x              → PWM_BASE")
    print("  S=x              → PWM_SLEW_RATE")
    print("  C=0/C=1          → 文本/曲线切换")
    sys.exit(0)


def main():
    if len(sys.argv) < 3:
        print_help()

    mode = sys.argv[1].lower()

    if mode == 'bluetooth':
        mac = sys.argv[2]
        channel = int(sys.argv[3]) if len(sys.argv) > 3 else 1
        bridge = BluetoothBridge(mac, channel)
    elif mode == 'serial':
        port = sys.argv[2]
        baudrate = int(sys.argv[3]) if len(sys.argv) > 3 else 115200
        bridge = SerialBridge(port, baudrate)
    else:
        print_help()
        return

    # 连接
    try:
        bridge.connect()
    except Exception as e:
        print(f"[错误] 连接失败: {e}", flush=True)
        sys.exit(1)

    print("=" * 50, flush=True)
    print("[桥接] 已就绪! 可直接输入命令发送给 STM32", flush=True)
    print("[桥接] 按 Ctrl+C 或输入 exit 退出", flush=True)
    print("=" * 50, flush=True)

    # 读取线程
    stop_event = threading.Event()

    def reader():
        while not stop_event.is_set():
            data = bridge.readline()
            if data:
                try:
                    line = data.decode('utf-8', errors='replace').rstrip()
                    if line:
                        print(line, flush=True)
                except:
                    pass
            else:
                time.sleep(0.01)

    t = threading.Thread(target=reader, daemon=True)
    t.start()

    # 主线程：发送命令
    try:
        for line in sys.stdin:
            line = line.strip()
            if not line:
                continue
            if line.lower() in ('exit', 'quit'):
                break
            cmd = line + '\r\n'
            bridge.write(cmd.encode('utf-8'))
            print(f"[发送] {line}", flush=True)
    except KeyboardInterrupt:
        print("\n[桥接] 退出", flush=True)
    finally:
        stop_event.set()
        bridge.close()


if __name__ == '__main__':
    main()
