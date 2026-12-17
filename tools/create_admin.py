"""仅本机终端创建账号, 密码不进入命令行参数或 shell 历史."""
import getpass
import subprocess
import sys

name = input("管理员用户名: ").strip()
password = getpass.getpass("密码 (4 至 256 字节): ")
if password != getpass.getpass("再次输入密码: "):
    sys.exit("两次输入的密码不同")
result = subprocess.run(["./build/main", "--create-admin", name], input=password + "\n", text=True)
sys.exit(result.returncode)
