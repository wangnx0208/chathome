#!/usr/bin/env python3


import websocket
import json
import time
import base64
import random
import string
import threading

SERVER = "ws://localhost:2500"
USERNAME = "admin"
PASSWORD = "123456"

def generate_test_data(size):
    """生成指定大小的测试数据"""
    return ''.join(random.choices(string.ascii_letters + string.digits, k=size))

def test_file_transfer():
    """测试文件传输性能"""
    
    file_sizes = [
        ("1KB", 1024),
        ("5KB", 5120),
        ("10KB", 10240),
        ("20KB", 20480),
        ("30KB", 30720),
    ]
    test_rounds = 5
    
    results = []
    
    print("=" * 60)
    print("           文件传输性能测试")
    print("=" * 60)
    print(f"服务器: {SERVER}")
    print(f"测试轮次: {test_rounds}")
    print()
    
    print("连接服务器...")
    ws = websocket.create_connection(SERVER)
    
    ws.send(json.dumps({
        "type": "login",
        "username": USERNAME,
        "password": PASSWORD
    }))
    
    response = json.loads(ws.recv())
    if response.get("code") != 0:
        print(f"登录失败: {response.get('msg')}")
        return
    
    print("登录成功!")
    print("-" * 60)
    print(f"{'文件大小':<10} {'轮次':<6} {'耗时(ms)':<12} {'速度(KB/s)':<12} {'状态':<8}")
    print("-" * 60)
    
    success_count = 0
    fail_count = 0
    
    for size_name, size in file_sizes:
        for round_num in range(1, test_rounds + 1):
            test_data = generate_test_data(size)
            base64_data = base64.b64encode(test_data.encode()).decode()
            filename = f"test_{size_name}_{int(time.time()*1000)}.txt"
            
            start_time = time.time()
            
            ws.send(json.dumps({
                "type": "file",
                "receiver_type": 0,
                "receiver_id": 1,
                "filename": filename,
                "filedata": base64_data
            }))
            
            status = "成功"
            while True:
                try:
                    response = json.loads(ws.recv())
                    if response.get("type") == "file" and response.get("filename") == filename:
                        break
                    if response.get("type") == "error":
                        status = "失败"
                        break
                except Exception as e:
                    status = "错误"
                    break
            
            end_time = time.time()
            duration_ms = (end_time - start_time) * 1000
            speed = (size / 1024) / (duration_ms / 1000) if duration_ms > 0 else 0
            
            if status == "成功":
                success_count += 1
            else:
                fail_count += 1
            
            print(f"{size_name:<10} {round_num:<6} {duration_ms:<12.2f} {speed:<12.2f} {status:<8}")
            
            results.append({
                "size": size_name,
                "size_bytes": size,
                "round": round_num,
                "duration_ms": duration_ms,
                "speed_kbps": speed,
                "status": status
            })
            
            time.sleep(0.3)
    
    ws.close()
    
    # 统计结果
    print("-" * 60)
    print("\n【统计结果】")
    print("-" * 60)
    
    for size_name, size in file_sizes:
        size_results = [r for r in results if r["size"] == size_name and r["status"] == "成功"]
        if size_results:
            avg_duration = sum(r["duration_ms"] for r in size_results) / len(size_results)
            avg_speed = sum(r["speed_kbps"] for r in size_results) / len(size_results)
            min_duration = min(r["duration_ms"] for r in size_results)
            max_duration = max(r["duration_ms"] for r in size_results)
            print(f"{size_name}: 平均 {avg_duration:.2f}ms, 最小 {min_duration:.2f}ms, 最大 {max_duration:.2f}ms, 速度 {avg_speed:.2f} KB/s")
    
    print("-" * 60)
    total = success_count + fail_count
    print(f"总计: {total} 次测试, 成功 {success_count} 次, 失败 {fail_count} 次")
    print(f"成功率: {success_count/total*100:.2f}%")
    print("=" * 60)

if __name__ == "__main__":
    test_file_transfer()
