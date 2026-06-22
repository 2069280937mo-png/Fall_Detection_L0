import ctypes
import logging
from ctypes import c_float, c_int, c_double, c_void_p

logging.basicConfig(level=logging.INFO)

DLL_PATH = ".\\Sensorbeat\\BellpalLibraryDynamic_64.dll"     # or your 64-bit version
dll = ctypes.WinDLL(DLL_PATH)

# List of known exports (from your earlier output)
EXPORTS = [
    "SB_Dispose",
    "SB_GetGlobalDT",
    "SB_GetPattern",
    "SB_GetRawAcc",
    "SB_GetTickCount",
    "SB_Process",
    "SB_Sleep",
    "SB_updateModel",
    "sensor_update_acc"
]

# Storage for function handles
fx = {}

# Try to load all functions
for name in EXPORTS:
    try:
        f = getattr(dll, name)
        fx[name] = f
        logging.info(f"Loaded: {name}")
    except Exception as e:
        logging.error(f"Failed to load {name}: {e}")

# Helper: try calling with different signatures
def try_call(func, argtypes, args, restype=c_int):
    func.argtypes = argtypes
    func.restype = restype
    try:
        result = func(*args)
        logging.info(f"Call OK: {func.__name__} | args={args} | result={result}")
        return True, result
    except Exception as e:
        logging.warning(f"Call FAILED: {func.__name__} | args={args} | error={e}")
        return False, None

# Now attempt to infer signatures
def probe_functions():
    for name, func in fx.items():
        logging.info(f"\n--- Probing {name} ---")

        # 1) Try no-arg call (often safe)
        try_call(func, [], [])

        # 2) Try single int argument
        try_call(func, [c_int], [0])

        # 3) Try single float argument
        try_call(func, [c_float], [0.0])

        # 4) Try triple float (likely for accelerometer)
        try_call(func, [c_float, c_float, c_float], [0.0, 0.0, 0.0])

        # 5) Try pointer (common for getters)
        try:
            temp = c_float()
            try_call(func, [ctypes.POINTER(c_float)], [ctypes.byref(temp)])
        except Exception:
            pass

probe_functions()
