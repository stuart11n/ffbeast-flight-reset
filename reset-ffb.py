import hid
import time
import sys

if len(sys.argv) < 2:
    print("Usage: python reset-ffb flightstick|yoke|collective|rudders|wheel")
    sys.exit(1)

target = sys.argv[1]

VENDOR_ID = 0x045B
PRODUCT_ID = 0x0000

match target:
    case "flightstick" | "fs" | "js" | "joystick":
        PRODUCT_ID = 0x58F9
    case "yoke" | "y":
        PRODUCT_ID = 0x58F9
    case "collective" | "c":
        PRODUCT_ID = 0x55F1
    case "rudders" | "r":
        PRODUCT_ID = 0x5968
    case "wheel" | "w":
        PRODUCT_ID = 0x0000

print(F"resetting {target} {hex(PRODUCT_ID)}")

payload = [
    0xA3, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00
]

devices = hid.enumerate(VENDOR_ID, PRODUCT_ID)

if not devices:
    print("no FFBeast devices found. Check connection.")
    os.exit(-1)

for info in devices:

    path = info['path']
    interface_num = info.get('interface_number', 'N/A')

    if interface_num == 0:

        usage_page = hex(info.get('usage_page', 0))
        
        try:

            dev = hid.device()
            dev.open_path(path)
            
            bytes_written = dev.write(payload)
        
            dev.close()

            if bytes_written != -1:
                print(f"done.")
            else:
                print(f"failed: {dev.error()}")
            
        except Exception as e:

            print(f"exception opening/writing to interface: {e}")

            dev.close()
