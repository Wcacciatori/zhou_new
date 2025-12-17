#!/usr/bin/env python3
"""
简单的上位机 TCP 监听脚本：
- 监听 0.0.0.0:9000，等待 ESP8266 主动连接
- 协议：AA 55 | type(1) | frame_id(2) | chunk_idx(2) | chunk_cnt(2) | payload_len(2) | payload | checksum(1)
  * checksum = 从 type 开始到 payload 末尾的逐字节求和 & 0xFF
- payload 为 RGB565 原始数据分片，QVGARGB565 总字节 320*240*2

依赖：pip install opencv-python numpy
运行：python pc_receiver.py --port 9000
"""
import argparse
import socket
import struct
import sys
from collections import defaultdict

import cv2
import numpy as np

MAGIC = b"\xAA\x55"
HEADER_SIZE = 11  # magic(2)+type(1)+frame_id(2)+chunk_idx(2)+chunk_cnt(2)+payload_len(2)
MAX_FRAME_BYTES = 320 * 240 * 2


def rgb565_to_bgr888(raw: bytes) -> np.ndarray:
    """将 RGB565 字节流转为 OpenCV BGR888 图像"""
    arr = np.frombuffer(raw, dtype=np.uint8)
    if arr.size != MAX_FRAME_BYTES:
        raise ValueError(f"unexpected frame size {arr.size}")
    pixels = (arr[0::2].astype(np.uint16) << 8) | arr[1::2].astype(np.uint16)
    r = ((pixels >> 11) & 0x1F) << 3
    g = ((pixels >> 5) & 0x3F) << 2
    b = (pixels & 0x1F) << 3
    img = np.stack([b, g, r], axis=-1).astype(np.uint8)
    return img.reshape((240, 320, 3))


def checksum_bytes(data: bytes) -> int:
    return sum(data) & 0xFF


def recv_frames(conn):
    buf = b""
    frames = defaultdict(dict)  # frame_id -> {idx: payload}
    chunk_counts = {}

    while True:
        more = conn.recv(4096)
        if not more:
            print("连接关闭")
            break
        buf += more

        while True:
            pos = buf.find(MAGIC)
            if pos < 0:
                buf = b""
                break
            if pos > 0:
                buf = buf[pos:]

            if len(buf) < HEADER_SIZE:
                break

            header = buf[:HEADER_SIZE]
            magic, ptype, frame_id, chunk_idx, chunk_cnt, payload_len = struct.unpack(
                ">H B H H H H", header
            )
            total_len = HEADER_SIZE + payload_len + 1
            if len(buf) < total_len:
                break

            payload = buf[HEADER_SIZE:HEADER_SIZE + payload_len]
            rx_checksum = buf[HEADER_SIZE + payload_len]
            calc_checksum = checksum_bytes(header[2:] + payload)

            buf = buf[total_len:]

            if magic != 0xAA55 or ptype != 0x01:
                continue
            if calc_checksum != rx_checksum:
                print(f"checksum error frame {frame_id} chunk {chunk_idx}")
                continue

            frames[frame_id][chunk_idx] = payload
            chunk_counts[frame_id] = chunk_cnt

            if len(frames[frame_id]) == chunk_cnt:
                # 完整帧
                ordered = [frames[frame_id][i] for i in range(chunk_cnt)]
                frame_bytes = b"".join(ordered)
                try:
                    img = rgb565_to_bgr888(frame_bytes)
                    cv2.imshow("wifi_cam", img)
                    cv2.waitKey(1)
                    print(f"frame {frame_id} ok, {chunk_cnt} chunks")
                except Exception as exc:
                    print(f"frame {frame_id} decode failed: {exc}")
                del frames[frame_id]
                del chunk_counts[frame_id]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=9000)
    args = parser.parse_args()

    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((args.host, args.port))
    srv.listen(1)
    print(f"Listening on {args.host}:{args.port}")

    conn, addr = srv.accept()
    print(f"Client connected from {addr}")
    try:
        recv_frames(conn)
    except KeyboardInterrupt:
        pass
    finally:
        conn.close()
        srv.close()
        cv2.destroyAllWindows()


if __name__ == "__main__":
    sys.exit(main())

