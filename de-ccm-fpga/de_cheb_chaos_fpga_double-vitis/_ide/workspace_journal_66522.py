# 2026-03-27T12:25:55.266167
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_fpga_double-vitis")

vitis.dispose()

