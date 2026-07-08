#!/usr/bin/env python3
"""
UDP 文本发送测试工具 — 用于测试 UE 里的 UDPReceiver 组件。

用法:
  python udp_sender_test.py
  python udp_sender_test.py --host 127.0.0.1 --port 5005

说明:
  - host/port 是「发送目标」，即 UE 正在监听的地址和端口
  - UE 需处于 Play(PIE) 或已打包运行，且角色上已添加 UDPReceiver 组件
  - 在输入框输入文字后按 Enter 发送 UTF-8 字符串（如 Wave / Idle / ThumbUp / Clap）
"""

from __future__ import annotations

import argparse
import socket
import sys
import tkinter as tk
from tkinter import messagebox, scrolledtext, ttk


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="UDP 文本发送测试工具（测试 UE UDPReceiver）")
    parser.add_argument(
        "--host",
        default="127.0.0.1",
        help="发送目标地址（UE 的 Listen Address 为 0.0.0.0 时，本机请用 127.0.0.1）",
    )
    parser.add_argument(
        "--port",
        type=int,
        default=5005,
        help="发送目标端口（需与 UE UDPReceiver 的 Default Port 一致）",
    )
    return parser.parse_args()


class UdpSenderApp:
    def __init__(self, root: tk.Tk, default_host: str, default_port: int) -> None:
        self.root = root
        self.root.title("UE UDP 发送测试")
        self.root.geometry("520x420")
        self.root.minsize(480, 360)

        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

        self._build_ui(default_host, default_port)
        self._log(f"就绪。目标: {default_host}:{default_port}")
        self._log("提示: UE 需处于 Play(PIE) 状态，且 UDPReceiver 已开始监听。")
        self._log("示例手势: Wave / Idle / ThumbUp / Clap")
        self._log("-" * 40)

    def _build_ui(self, default_host: str, default_port: int) -> None:
        frame = ttk.Frame(self.root, padding=10)
        frame.pack(fill=tk.BOTH, expand=True)

        target_frame = ttk.LabelFrame(frame, text="发送目标（UE 监听地址）", padding=8)
        target_frame.pack(fill=tk.X, pady=(0, 8))

        ttk.Label(target_frame, text="Host:").grid(row=0, column=0, sticky=tk.W, padx=(0, 6))
        self.host_var = tk.StringVar(value=default_host)
        ttk.Entry(target_frame, textvariable=self.host_var, width=24).grid(row=0, column=1, sticky=tk.EW)

        ttk.Label(target_frame, text="Port:").grid(row=0, column=2, sticky=tk.W, padx=(12, 6))
        self.port_var = tk.StringVar(value=str(default_port))
        ttk.Entry(target_frame, textvariable=self.port_var, width=8).grid(row=0, column=3, sticky=tk.W)
        target_frame.columnconfigure(1, weight=1)

        input_frame = ttk.LabelFrame(frame, text="发送内容（Enter 发送）", padding=8)
        input_frame.pack(fill=tk.X, pady=(0, 8))

        self.input_var = tk.StringVar()
        entry = ttk.Entry(input_frame, textvariable=self.input_var)
        entry.pack(fill=tk.X)
        entry.bind("<Return>", self._on_send)
        entry.focus_set()

        btn_row = ttk.Frame(input_frame)
        btn_row.pack(fill=tk.X, pady=(8, 0))
        ttk.Button(btn_row, text="发送", command=self._on_send).pack(side=tk.LEFT)
        ttk.Button(btn_row, text="发送 Wave", command=lambda: self._send_text("Wave")).pack(side=tk.LEFT, padx=(8, 0))
        ttk.Button(btn_row, text="发送 Idle", command=lambda: self._send_text("Idle")).pack(side=tk.LEFT, padx=(8, 0))
        ttk.Button(btn_row, text="发送 ThumbUp", command=lambda: self._send_text("ThumbUp")).pack(side=tk.LEFT, padx=(8, 0))
        ttk.Button(btn_row, text="发送 Clap", command=lambda: self._send_text("Clap")).pack(side=tk.LEFT, padx=(8, 0))

        log_frame = ttk.LabelFrame(frame, text="日志", padding=8)
        log_frame.pack(fill=tk.BOTH, expand=True)

        self.log_box = scrolledtext.ScrolledText(log_frame, height=12, state=tk.DISABLED, wrap=tk.WORD)
        self.log_box.pack(fill=tk.BOTH, expand=True)

    def _log(self, text: str) -> None:
        self.log_box.configure(state=tk.NORMAL)
        self.log_box.insert(tk.END, text + "\n")
        self.log_box.see(tk.END)
        self.log_box.configure(state=tk.DISABLED)

    def _get_target(self) -> tuple[str, int]:
        host = self.host_var.get().strip()
        if not host:
            raise ValueError("Host 不能为空")

        try:
            port = int(self.port_var.get().strip())
        except ValueError as exc:
            raise ValueError("Port 必须是整数") from exc

        if not (1 <= port <= 65535):
            raise ValueError("Port 必须在 1-65535 之间")

        return host, port

    def _send_text(self, text: str) -> None:
        text = text.strip()
        if not text:
            return

        try:
            host, port = self._get_target()
            payload = text.encode("utf-8")
            self.sock.sendto(payload, (host, port))
            self._log(f"已发送 -> {host}:{port} | {text!r} ({len(payload)} bytes)")
        except Exception as exc:
            self._log(f"发送失败: {exc}")
            messagebox.showerror("发送失败", str(exc))

    def _on_send(self, _event=None) -> None:
        text = self.input_var.get()
        self._send_text(text)
        self.input_var.set("")

    def on_close(self) -> None:
        self.sock.close()
        self.root.destroy()


def main() -> int:
    args = parse_args()

    root = tk.Tk()
    app = UdpSenderApp(root, args.host, args.port)
    root.protocol("WM_DELETE_WINDOW", app.on_close)
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
