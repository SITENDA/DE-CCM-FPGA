# 2025-12-23T13:17:39.086445
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_fpga_double-vitis")

vitis.dispose()

