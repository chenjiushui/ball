"""测试 COM7 蓝牙双向通信"""
import serial, time

ser = serial.Serial('COM7', 115200, timeout=0.5)
print('COM7 OK!', flush=True)

t0 = time.time()
while time.time() - t0 < 2:
    data = ser.readline()
    if data:
        print(f'RX: {data.decode("utf-8","replace").rstrip()}', flush=True)

print('--- SEND D=0.050 ---', flush=True)
ser.write(b'D=0.050\r\n')
ser.flush()
print('SENT!', flush=True)

time.sleep(0.5)
while ser.in_waiting:
    data = ser.readline()
    print(f'RX: {data.decode("utf-8","replace").rstrip()}', flush=True)

ser.close()
print('DONE', flush=True)
