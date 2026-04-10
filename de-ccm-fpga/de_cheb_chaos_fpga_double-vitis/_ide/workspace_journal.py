# 2026-03-30T05:27:02.889486
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_fpga_double-vitis")

vitis.dispose()

