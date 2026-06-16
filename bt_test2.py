"""
蓝牙发送测试 v2 - 发命令 + 抓回复
"""
import socket, time, sys

addr = '00:25:10:50:72:38'
s = socket.socket(socket.AF_BLUETOOTH, socket.SOCK_STREAM, socket.BTPROTO_RFCOMM)
s.settimeout(5)
s.connect((addr, 1))

# 先读一小段数据
s.settimeout(0.5)
time.sleep(0.3)
try:
    data = s.recv(4096)
    print(f'[收] {len(data)}B', flush=True)
    print(data.decode('utf-8','replace')[:200], flush=True)
except:
    print('[收] 超时', flush=True)

# 发送命令
cmd = b'D=0.050\r\n'
print(f'[发] {cmd!r}', flush=True)
s.sendall(cmd)
print('[发] 完成', flush=True)

# 集中读取接下来的数据，看里面有没有 "Kd = " 回复
time.sleep(0.5)
s.settimeout(1.0)
all_data = b''
t0 = time.time()
while time.time() - t0 < 3:
    try:
        chunk = s.recv(4096)
        if chunk:
            all_data += chunk
            print(f'[收] {len(chunk)}B', flush=True)
    except socket.timeout:
        print('[收] 超时(正常)', flush=True)
        break

text = all_data.decode('utf-8', errors='replace')
print(f'\n=== 收到共 {len(all_data)}B ===', flush=True)

# 搜索 Kd= / CMD: 
for keyword in ['Kd', 'CMD', '发送']:
    for line in text.split('\n'):
        if keyword in line:
            print(f'[匹配 {keyword}] {line.strip()}', flush=True)

# 看最后几行原始数据
lines = text.strip().split('\n')
print(f'\n=== 最后5行数据 ===')
for l in lines[-5:]:
    print(l.strip(), flush=True)

s.close()
