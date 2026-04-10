# 2026-03-30T02:35:01.559912
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_fpga_double-vitis")

vitis.dispose()

