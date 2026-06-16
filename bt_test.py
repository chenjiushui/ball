"""
蓝牙双向通信测试脚本
连接 HC-05 → 显示实时数据 → 发送命令 → 检查回复
"""
import socket, time, sys

addr = '00:25:10:50:72:38'
outfile = 'c:/Users/Cxy07/Desktop/vscode2026/ball/bt_test_log.txt'

def log(msg):
    with open(outfile, 'a') as f:
        f.write(f'[{time.time():.1f}] {msg}\n')
    print(msg, flush=True)

try:
    s = socket.socket(socket.AF_BLUETOOTH, socket.SOCK_STREAM, socket.BTPROTO_RFCOMM)
    s.settimeout(3)
    s.connect((addr, 1))
    log(f'[OK] 连接到 {addr}')

    # 先读一些数据，确认收到
    s.settimeout(1.0)
    buf = b''
    t0 = time.time()
    while time.time() - t0 < 2:
        try:
            chunk = s.recv(1024)
            if chunk:
                buf += chunk
                log(f'[读] 收到 {len(chunk)} 字节')
        except socket.timeout:
            break
    
    lines = buf.decode('utf-8', errors='replace')
    log(f'[数据预览] 最后5行:\n' + '\n'.join(lines.strip().split('\n')[-5:]))

    # 发送命令
    log('[发] >>> D=0.050')
    s.sendall(b'D=0.050\r\n')
    
    # 等回复
    time.sleep(0.5)
    s.settimeout(2)
    reply = b''
    try:
        while True:
            chunk = s.recv(4096)
            if not chunk:
                break
            reply += chunk
    except socket.timeout:
        pass
    
    if reply:
        reply_text = reply.decode('utf-8', errors='replace')
        log(f'[回复] 收到 {len(reply)} 字节')
        # 找 Kd= 或 CMD: 
        for line in reply_text.split('\n'):
            if 'Kd' in line or 'CMD' in line or '发送' in line:
                log(f'[匹配] {line.strip()}')
        log(f'[回复预览] 最后3行:\n' + '\n'.join(reply_text.strip().split('\n')[-3:]))
    else:
        log('[回复] 无数据')

    s.close()
    log('[完成]')

except Exception as e:
    log(f'[错误] {e}')
