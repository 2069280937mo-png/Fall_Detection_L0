import ctypes
import os

dll_path = r"G:\Wode\Evaluation\gate.dll"
print("Exists:", os.path.exists(dll_path))

lib = ctypes.CDLL(dll_path)
print("Loaded successfully")
